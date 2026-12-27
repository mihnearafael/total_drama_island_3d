#include "pilot.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <map>
#include <random>
#include "Enemies/barrels.hpp"
#include "Enemies/chef.hpp"
#include "Enemies/traps.hpp"
#include "Physics/physics.hpp"
#include "Player/followCamera.hpp"
#include "Player/player.hpp"
#include "Scene/platforms.hpp"
#include "Scene/trails.hpp"
#include "Tasks/tasks.hpp"
#include "play.hpp"

int plansForEachStep = 40;
int mistakes = 0;
std::mt19937 pilotRandom;
long plansTried = 0, simulatedSteps = 0;

// ---------- the keyboard of the plans: while a plan is tried, the game reads these keys

static bool isTrying = false;
static bool plannedKeys[GLFW_KEY_LAST + 1];

bool __real_isPressed(const Window* w, int key) __asm__("__real__ZNK6Window9isPressedEi");
bool __wrap_isPressed(const Window* w, int key) __asm__("__wrap__ZNK6Window9isPressedEi");
bool __wrap_isPressed(const Window* w, int key) { return isTrying ? plannedKeys[key] : __real_isPressed(w, key); }

// ---------- everything that a plan changes, to put it back

struct SavedNode
{
	Node* node;
	glm::vec3 position, rotation, scale;
	bool visible;
};

struct Saved
{
	std::vector<SavedNode> nodes;
	Player player;
	Camera camera;
	double gameTime;
	float barrelTimer, messageTime, chefWaitTime;
	std::string messageSpeaker, messageText;
	std::mt19937 randomNumbers;
	glm::vec3 spotPosition, spotDirection, spotColor;
};

static void saveNodes(Node* node, std::vector<SavedNode>& nodes)
{
	nodes.push_back({ node, node->position, node->rotation, node->scale, node->visible });
	for (auto& child : node->children) saveNodes(child.get(), nodes);
}

static void save(Saved& s)
{
	s.nodes.clear();
	saveNodes(player.node, s.nodes);
	saveNodes(enemies, s.nodes);
	if (currentScene == CAMP) saveNodes(environment->find("Platforms"), s.nodes);
	s.chefWaitTime = chefWaitTime;
	s.player = player; s.camera = camera; s.gameTime = gameTime; s.barrelTimer = barrelTimer;
	s.messageTime = messageTime; s.messageSpeaker = messageSpeaker; s.messageText = messageText; s.randomNumbers = randomNumbers;
	s.spotPosition = spotPosition; s.spotDirection = spotDirection; s.spotColor = spotColor;
}

static void restore(const Saved& s)
{
	for (const SavedNode& n : s.nodes) { n.node->position = n.position; n.node->rotation = n.rotation; n.node->scale = n.scale; n.node->visible = n.visible; }
	chefWaitTime = s.chefWaitTime;
	player = s.player; camera = s.camera; gameTime = s.gameTime; barrelTimer = s.barrelTimer;
	messageTime = s.messageTime; messageSpeaker = s.messageSpeaker; messageText = s.messageText; randomNumbers = s.randomNumbers;
	spotPosition = s.spotPosition; spotDirection = s.spotDirection; spotColor = s.spotColor;
}

// ---------- plans

static const int PARTS = 12;
static const double PART = 0.15;			// seconds
static const double TRY_STEP = 0.025;		// the plans are tried with longer steps than the game, to save time
static const int STAND = 8;

struct Action { int direction; bool sprint, jump; };		// direction: how many times 45 degrees to the right of the camera, or STAND
typedef std::array<Action, PARTS> Plan;

static const int DIRECTION_KEYS[] = { GLFW_KEY_W, GLFW_KEY_D, GLFW_KEY_S, GLFW_KEY_A };

static bool usesKey(const Action& a, int number)		// number of the key in DIRECTION_KEYS
{
	if (a.direction == STAND) return false;
	int difference = (a.direction - 2 * number + 8) % 8;
	return difference <= 1 || difference == 7;
}

static glm::vec2 flat(glm::vec3 v) { return glm::vec2(v.x, v.z); }

// Meters from here to the end of the way. Who is beside the way has a little more to go
static float getWayLeft(glm::vec3 p, const std::vector<glm::vec3>& points, glm::vec3* ahead = nullptr)
{
	float best = 1e9f, after = 0;
	for (int i = (int)points.size() - 2; i >= 0; i--)
	{
		glm::vec2 a = flat(points[i]), b = flat(points[i + 1]);
		float length = glm::distance(a, b);
		float t = length < 0.01f ? 0 : glm::clamp(glm::dot(flat(p) - a, b - a) / (length * length), 0.0f, 1.0f);
		float beside = glm::distance(flat(p), glm::mix(a, b, t));
		float left = after + (1 - t) * length + 0.4f * beside + 2.0f * std::max(0.0f, beside - 9);
		if (left < best)
		{
			best = left;
			// Where to look: 7 m further along the way
			if (ahead != nullptr)
			{
				float more = 7;
				int k = i;
				glm::vec3 from = glm::mix(points[i], points[i + 1], t);
				while (k + 2 < (int)points.size() && glm::distance(flat(from), flat(points[k + 1])) < more) { more -= glm::distance(flat(from), flat(points[k + 1])); from = points[k + 1]; k++; }
				float rest = glm::distance(flat(from), flat(points[k + 1]));
				*ahead = rest < 0.01f ? points[k + 1] : glm::mix(from, points[k + 1], std::min(1.0f, more / rest));
			}
		}
		after += length;
	}
	return best;
}

static Guide alongPoints(const std::vector<glm::vec3>& points)
{
	return { [points](glm::vec3 from, glm::vec3* ahead) { return getWayLeft(from, points, ahead); }, points.back() };
}

// Which arrow key turns the camera along the way? -1 = left, 1 = right
static int getTurn(const Guide& guide)
{
	glm::vec3 ahead;
	guide.look(player.node->position, &ahead);
	glm::vec3 way = ahead - player.node->position; way.y = 0;
	if (glm::length(way) < 1) return 0;
	way = glm::normalize(way);
	float side = glm::dot(way, camera.right);
	if (glm::dot(way, camera.viewDirection) < 0) return side > 0 ? 1 : -1;
	return side > 0.16f ? 1 : side < -0.16f ? -1 : 0;
}

static void tryOneStep(int turn)
{
	simulatedSteps++;
	gameTime += TRY_STEP;
	updatePlayer((float)TRY_STEP);
	if (currentScene == CAMP) { updatePlatforms((float)TRY_STEP); updateBarrels((float)TRY_STEP); }
	else updateChef((float)TRY_STEP);
	updateTraps((float)TRY_STEP);
	camera.rotateOy(-turn * 110.0f * (float)TRY_STEP);
}

// Plays a plan without drawing. The result is better the further it gets, and every lost heart costs as much as 40 m
static float tryPlan(const Plan& plan, const Guide& guide, float tooBad)
{
	plansTried++;
	float hearts = player.hearts + player.hasIdol, before = guide.look(player.node->position, nullptr);
	int steps = (int)std::round(PART / TRY_STEP);
	float points_ = 0;
	for (int i = 0; i < PARTS + 8; i++)
	{
		const Action& a = plan[std::min(i, PARTS - 1)];
		if (i >= PARTS && player.onGround) break;			// a jump at the end of the plan must still land somewhere
		for (int k = 0; k < 4; k++) plannedKeys[DIRECTION_KEYS[k]] = usesKey(a, k);
		plannedKeys[GLFW_KEY_LEFT_SHIFT] = a.sprint;
		if (a.jump && i < PARTS) jumpPlayer();
		int turn = getTurn(guide);
		for (int k = 0; k < steps; k++)
		{
			tryOneStep(turn);
			float lost = hearts - player.hearts - player.hasIdol;
			if (lost > 0)
			{
				points_ -= 40 * lost - 0.5f * (i + 1);		// a later hit can still be avoided
				hearts -= lost;
				if (points_ < tooBad) return points_;
			}
		}
	}
	if (!player.onGround) points_ -= 5;
	return points_ + before - guide.look(player.node->position, nullptr);
}

static Action randomAction(std::mt19937& random)
{
	static const int DIRECTIONS[] = { 0, 0, 0, 0, 0, 1, 1, 7, 7, 2, 2, 6, 6, 4, 3, 5, STAND, STAND, STAND };
	return { DIRECTIONS[random() % (sizeof(DIRECTIONS) / sizeof(int))], random() % 5 != 0, false };
}

static Plan changePlan(Plan plan, std::mt19937& random)
{
	// One to three pieces with the same keys, from anywhere in the plan
	for (int n = 1 + random() % 3; n > 0; n--)
	{
		int first = random() % PARTS, last = first + 1 + random() % PARTS;
		if (random() % 2) first = 0;
		Action a = randomAction(random);
		for (int i = first; i < std::min(last, PARTS); i++) { bool jump = plan[i].jump; plan[i] = a; plan[i].jump = jump; }
	}
	for (int n = random() % 3; n > 0; n--) { int i = random() % PARTS; plan[i].jump = !plan[i].jump; }
	if (random() % 4 == 0) for (Action& a : plan) a.jump = false;
	return plan;
}

static Plan findPlan(const Plan& old, const Guide& guide, std::mt19937& random)
{
	static Saved saved;
	save(saved);
	isTrying = true;

	Plan straight, best = old;
	straight.fill({ 0, true, false });
	float bestResult = tryPlan(old, guide, -1e9f);
	restore(saved);
	float result = tryPlan(straight, guide, bestResult);
	restore(saved);
	if (result > bestResult) { best = straight; bestResult = result; }

	// If the simplest plan works, there is no need to look further
	float good = 0.85f * 6.75f * (float)PART * PARTS;
	for (int i = 0; i < plansForEachStep && bestResult < good; i++)
	{
		Plan plan = changePlan(random() % 4 == 0 ? straight : best, random);
		result = tryPlan(plan, guide, bestResult);
		restore(saved);
		if (result > bestResult) { best = plan; bestResult = result; }
	}
	isTrying = false;
	return best;
}

// ---------- the real keys

static void press(int k, bool down) { if (__real_isPressed(&window, k) != down) key(k, down); }

static void stopRunning()
{
	for (int k : DIRECTION_KEYS) press(k, false);
	for (int k : { GLFW_KEY_LEFT_SHIFT, GLFW_KEY_LEFT, GLFW_KEY_RIGHT, GLFW_KEY_SPACE }) press(k, false);
}

bool followWay(const Way& way, float closeEnough, double timeLimit)
{
	std::mt19937& random = pilotRandom;
	double end = simulatedTime + timeLimit;
	int startTask = currentTask;
	Plan plan;
	plan.fill({ 0, true, false });
	Action last = { STAND, false, false };
	glm::vec3 lastPlace = player.node->position; int blockedParts = 0;
	while (simulatedTime < end && gameState == PLAYING && currentTask == startTask)
	{
		static const bool isChaos = getenv("CHAOS") != nullptr;
		if (isChaos) { disturb(); if (gameState != PLAYING || currentTask != startTask) break; }
		Guide guide = way();
		if (glm::distance(flat(player.node->position), flat(guide.end)) < closeEnough && player.onGround) { stopRunning(); return true; }

		plan = findPlan(plan, guide, random);
		Action now = plan[0];
		if ((int)(random() % 100) < mistakes) now = random() % 3 == 0 ? randomAction(random) : last;		// too late: the keys stay as they were
		// Running against the edge of a door does not help: after 2 s try something else for a moment, like a person
		if (glm::distance(player.node->position, lastPlace) > 0.3f || now.direction == STAND) { lastPlace = player.node->position; blockedParts = 0; }
		else if (++blockedParts * PART > 2) { now = randomAction(random); if (blockedParts * PART > 3) blockedParts = 0; }
		last = now;
		for (int k = 0; k < 4; k++) press(DIRECTION_KEYS[k], usesKey(now, k));
		press(GLFW_KEY_LEFT_SHIFT, now.sprint);
		int turn = getTurn(guide);
		press(GLFW_KEY_RIGHT, turn > 0);
		press(GLFW_KEY_LEFT, turn < 0);
		press(GLFW_KEY_SPACE, now.jump);
		double partEnd = simulatedTime + PART - 0.0001;
		while (simulatedTime < partEnd && gameState == PLAYING && currentTask == startTask) { step(frameTime); press(GLFW_KEY_SPACE, false); }

		// Between the high walls the way is at most 6.6 m to each side, and 9.4 m in the corners
		glm::vec3 p = player.node->position;
		if (currentScene == CAMP && currentTask != TASK_BLUE_FLAG && gameState == PLAYING && currentTask == startTask) check(getTrailDistance(flat(p)) < 9.4f, "the player jumped over a wall at " + std::to_string(p.x) + " " + std::to_string(p.z));

		for (int i = 0; i + 1 < PARTS; i++) plan[i] = plan[i + 1];
		plan[PARTS - 1].jump = false;
	}
	stopRunning();
	return currentTask != startTask;
}

// ---------- the three ways

static std::vector<glm::vec3> getTrailPoints(std::initializer_list<int> trails, const char* flag)
{
	std::vector<glm::vec3> points;
	for (int t : trails) points.push_back(glm::vec3(TRAILS[t].startX, 0, TRAILS[t].startZ));
	points.push_back(scene->find(flag)->getWorldPosition());
	return points;
}

Way getAlleyWay() { return [] { return alongPoints(getTrailPoints({ ALLEY_1, ALLEY_2, ALLEY_3 }, "Red flag")); }; }
Way getMountainWay() { return [] { return alongPoints(getTrailPoints({ MOUNTAIN_1, MOUNTAIN_2, MOUNTAIN_3 }, "Golden flag")); }; }

Way getLagoonWay()
{
	return []
	{
		std::vector<glm::vec3> points = { glm::vec3(18, 0, 10), glm::vec3(36, 0, 10) };
		for (auto& p : environment->find("Platforms")->children)
		{
			bool isForCannon = false;
			for (auto& e : enemies->children) isForCannon |= e->name == "Cannon" && glm::distance(flat(e->position), flat(p->position)) < 1.5f;
			if (!isForCannon) points.push_back(p->position);
		}
		points.push_back(scene->find("Blue flag")->getWorldPosition());
		return alongPoints(points);
	};
}

// ---------- the blind runner

enum Style { WALK, SPRINT, ONE_JUMP, DOUBLE_JUMP, HOPPING, STYLES };
static const char* STYLE_NAMES[] = { "walk", "sprint", "1 jump", "2 jumps", "hopping" };

// One run over a row. Returns true if nothing hurt the player
static bool runBlind(int trail, float along, Style style, std::mt19937& random)
{
	std::uniform_real_distribution<float> part(0, 1);
	glm::vec3 p; int attempts = 0;
	do { p = getTrailPlace(trail, along - 7, part(random) * 8 - 4); p.y = getGroundHeight(p.x, p.z) + 0.01f; } while (getOverlap(p) > 0 && ++attempts < 20);
	player.node->position = p; player.safePosition = p; player.velocity = glm::vec3(0); player.onGround = true; player.canJumpAgain = true;
	player.hearts = 3; player.invulnerableTime = 0; player.hasIdol = false;
	gameTime = 100 + part(random) * 60;
	barrelTimer = 1e6f;
	resetCamera(getTrailTurn(trail) + 180);
	for (bool& k : plannedKeys) k = false;
	plannedKeys[GLFW_KEY_W] = true;
	plannedKeys[GLFW_KEY_LEFT_SHIFT] = style != WALK;
	float jumpAt = along - 1.5f - part(random) * 3.5f;		// a jump that lands behind the row
	bool jumped = false;
	glm::vec3 start = getTrailPlace(trail, 0, 0), way = getTrailPlace(trail, 10, 0) - start; way.y = 0; way = glm::normalize(way);
	for (int i = 0; i < 60 * 5; i++)
	{
		float now = glm::dot(player.node->position - start, way);
		if (now > along + 2.6f) return true;
		if ((style == ONE_JUMP || style == DOUBLE_JUMP) && !jumped && now > jumpAt) { jumpPlayer(); jumped = true; }
		if (style == DOUBLE_JUMP && jumped && !player.onGround && player.canJumpAgain && player.velocity.y < 0.5f) jumpPlayer();
		if (style == HOPPING && (player.onGround || (player.canJumpAgain && player.velocity.y < -6))) jumpPlayer();
		gameTime += 1 / 60.0;
		updatePlayer(1 / 60.0f); updateTraps(1 / 60.0f);
		if (player.hearts < 3) return false;
	}
	return false;		// something is in the way
}

void testBlindRunner(int tries)
{
	std::mt19937 random(7);
	std::map<std::pair<int, int>, std::string> rows;		// trail and decimeters from its start -> what is there
	for (auto& e : enemies->children)
		for (int t = ALLEY_1; t <= MOUNTAIN_3; t++)
		{
			if (e->name == "Barrels") continue;
			glm::vec3 start = getTrailPlace(t, 0, 0), way = getTrailPlace(t, 10, 0) - start; way.y = 0; way = glm::normalize(way);
			glm::vec3 d = e->position - start; d.y = 0;
			float along = glm::dot(d, way);
			if (along > 5 && along < 90 && glm::length(d - way * along) < 5.5f) { std::string& names = rows[{ t, (int)std::round(along * 10) }]; if (names.find(e->name) == std::string::npos) names += e->name + " "; }
		}
	Saved saved; save(saved);
	isTrying = true;
	std::vector<double> all(STYLES);
	static const char* TRAILS_[] = { "ALLEY_1", "ALLEY_2", "ALLEY_3", "MOUNTAIN_1", "MOUNTAIN_2", "MOUNTAIN_3" };
	std::map<int, std::vector<double>> together;
	for (auto& r : rows)
	{
		std::cout << std::left << std::setw(11) << TRAILS_[r.first.first] << std::setw(6) << r.first.second / 10.0f << std::setw(24) << r.second;
		auto& product = together[r.first.first]; if (product.empty()) product.assign(STYLES, 1);
		for (int style = 0; style < STYLES; style++)
		{
			int passed = 0;
			for (int i = 0; i < tries; i++) passed += runBlind(r.first.first, r.first.second / 10.0f, (Style)style, random);
			std::cout << STYLE_NAMES[style] << " " << std::setw(4) << 100 * passed / tries << "  ";
			product[style] *= (double)passed / tries;
		}
		std::cout << std::endl;
	}
	for (auto& t : together) { std::cout << TRAILS_[t.first] << " without any hit:"; for (int i = 0; i < STYLES; i++) std::cout << "  " << STYLE_NAMES[i] << " " << 100 * t.second[i] << "%"; std::cout << std::endl; }
	restore(saved);
	isTrying = false;
}
