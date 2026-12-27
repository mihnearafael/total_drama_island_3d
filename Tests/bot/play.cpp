#include "play.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <map>
#include <queue>
#include <set>
#include "Enemies/barrels.hpp"
#include "Items/inventory.hpp"
#include "Items/pickups.hpp"
#include "Physics/physics.hpp"
#include "Player/player.hpp"
#include "Tasks/tasks.hpp"
#include "world.hpp"

double frameTime = 1.0 / 60.0;
bool taskWasChanged = false;

// ---------- the rules

static bool isNumber(float x) { return std::isfinite(x); }
static bool isNumber(glm::vec3 v) { return isNumber(v.x) && isNumber(v.y) && isNumber(v.z); }

static void checkNodes(const Node& node)
{
	if (!isNumber(node.position) || !isNumber(node.rotation) || !isNumber(node.scale)) check(false, "NaN in " + node.name);
	for (auto& child : node.children)
	{
		if (child->parent != &node) check(false, "wrong parent of " + child->name);
		checkNodes(*child);
	}
}

// Where the feet were: exactly on the surface below, held by the tip of a foot, or between things that hold the body
long onSurface = 0, onFoot = 0, wedged = 0;
bool playerWasMoved = false;

static void checkBody(glm::vec3 p)
{
	static glm::vec3 old(0);
	std::string where = " at " + std::to_string(p.x) + " " + std::to_string(p.y) + " " + std::to_string(p.z);

	// Not inside of anything, and no way through a wall. Long frames are left out: there the way is not a straight line
	static bool wasFree = true;
	float overlap = overlapAt(p);
	if (wasFree && !playerWasMoved) check(overlap < 0.021f, "the player is " + std::to_string(overlap) + " inside an obstacle" + where);
	wasFree = overlap < 0.021f;
	if (!playerWasMoved && glm::distance(old, p) < 0.5f)
		for (float height : { 0.7f, 1.05f, 1.4f })
			if (goesThrough(old + glm::vec3(0, height, 0), p + glm::vec3(0, height, 0))) check(false, "the player went through something" + where);
	old = p;
	playerWasMoved = false;

	// Nobody floats: whoever stands has the feet exactly on a surface
	if (player.onGround && gameState == PLAYING)
	{
		float below = surfaceAt(p, 0.02f);
		if (std::abs(p.y - below) < 0.01f) onSurface++;
		else
		{
			bool held = false;
			for (int i = 0; i < 16; i++)
			{
				glm::vec3 foot = p + 0.151f * glm::vec3(std::cos(i * 0.3927f), 0, std::sin(i * 0.3927f));
				if (std::abs(p.y - surfaceAt(foot, 0.02f)) < 0.02f) held = true;
			}
			if (held) onFoot++;
			else
			{
				// Then something must touch the body
				float space = 1;
				for (float height : { 0.7f, 1.05f, 1.4f }) space = std::min(space, spaceAround(p + glm::vec3(0, height, 0), 1));
				wedged++;
				if (space > 0.45f) check(false, "the player floats " + std::to_string(p.y - below) + " above the surface" + where);
			}
		}
	}

	// The camera must see the player from outside of everything
	check(camera.position.y > getGroundHeight(camera.position.x, camera.position.z), "the camera is under the ground");
	float space = spaceAround(camera.position, 0.3f);
	if (space < 0.18f) check(false, "the camera is only " + std::to_string(space) + " away from something, player" + where);
}

void checkWorld()
{
	static bool worldIsOld = true;
	if (gameState == LOADING) worldIsOld = playerWasMoved = true;
	else if (worldIsOld && scene != nullptr && player.node != nullptr && gameState != MENU) { readWorld(); worldIsOld = false; }

	static int lastTask = 0, lastScene = 0;
	static GameState lastState = MENU;
	bool inGame = gameState != MENU && gameState != LOADING;

	if (inGame && player.node != nullptr && scene != nullptr)
	{
		glm::vec3 p = player.node->position;
		check(isNumber(p) && isNumber(player.velocity), "the position of the player is not a number");
		check(isNumber(camera.position) && isNumber(camera.viewDirection), "the camera is not a number");
		check(glm::length(glm::vec2(p.x, p.z)) < 68.1f, "the player left the island");
		check(p.y > getGroundHeight(p.x, p.z) - 0.01f, "the player is under the ground");
		check(p.y < 40.0f, "the player flies away");
		check(player.hearts <= 3.0f && player.hearts > -1.01f, "wrong number of hearts");
		check(player.hearts > 0.0f || gameState != PLAYING, "plays without hearts");

		checkBody(p);

		check(std::set<int>(inventory.begin(), inventory.end()).size() == inventory.size(), "an item is twice in the inventory");
		check(heldItem == NO_ITEM || hasItem(heldItem), "holds an item that is not in the inventory");
		check(marshmallows <= allMarshmallows, "too many marshmallows");

		if (frameCount % 200 == 0)
			checkNodes(*scene);

		// Tasks come one after another, in the same scene and never backwards
		if (lastState != MENU && lastState != LOADING && lastScene == currentScene && !taskWasChanged)
			check(currentTask == lastTask || currentTask == lastTask + 1, "a task was skipped");
	}
	taskWasChanged = false;
	lastTask = currentTask;
	lastScene = currentScene;
	lastState = gameState;
}

void step(double seconds)
{
	float hearts = player.hearts;
	glm::vec3 p = player.node != nullptr && gameState == PLAYING ? player.node->position : glm::vec3(0);
	glm::vec3 v = player.velocity;
	frame(seconds);
	checkWorld();
	if (getenv("TRACE") && frameCount % 30 == 0)
		std::cout << "    " << simulatedTime << " s, state " << gameState << ", at " << p.x << " " << p.y << " " << p.z << ", speed " << v.x << " " << v.y << " " << v.z << std::endl;
	if (getenv("VERBOSE") && player.hearts < hearts)
		std::cout << "    hit: " << hearts << " -> " << player.hearts << " at " << p.x << " " << p.y << " " << p.z << ", speed " << v.x << " " << v.y << " " << v.z << ", task " << currentTask + 1 << std::endl;
}

// ---------- finding the way: a grid of half a unit over the scene

static const int SIZE = 280;
static const float CELL = 0.5f;
enum { UNKNOWN, FREE, BLOCKED };
static std::vector<char> cellsOfScene[3];		// the same in every game, so each cell is looked at only once
static int mapOfScene = 0;

static glm::ivec2 cellOf(glm::vec3 p) { return glm::ivec2((int)std::floor(p.x / CELL) + SIZE / 2, (int)std::floor(p.z / CELL) + SIZE / 2); }
static glm::vec3 centerOf(glm::ivec2 c) { return glm::vec3((c.x - SIZE / 2 + 0.5f) * CELL, 0, (c.y - SIZE / 2 + 0.5f) * CELL); }
static glm::vec3 chefPlace(1000);		// the bot walks around Chef

// Is there room for a body, and a little more on every side?
static bool lookAtCell(glm::vec3 p)
{
	float limit = currentScene == CAMP ? 66.0f : 14.0f;
	if (std::abs(p.x) > limit || std::abs(p.z) > limit) return false;
	bool dock = currentScene == CAMP && std::abs(p.x) < 1.2f && p.z > 39;
	p.y = dock ? 0.2f : getGroundHeight(p.x, p.z);
	if (currentScene == CAMP && p.y < -0.4f) return false;
	for (glm::vec2 side : { glm::vec2(0, 0), glm::vec2(1, 1), glm::vec2(1, -1), glm::vec2(-1, 1), glm::vec2(-1, -1) })
		if (!isFreePlace(p + 0.15f * glm::vec3(side.x, 0, side.y))) return false;
	return true;
}

static bool isFreeCell(int x, int z)
{
	if (x < 0 || z < 0 || x >= SIZE || z >= SIZE) return false;
	char& cell = cellsOfScene[currentScene][x * SIZE + z];
	if (cell == UNKNOWN) cell = lookAtCell(centerOf(glm::ivec2(x, z))) ? FREE : BLOCKED;
	return cell == FREE && (chefPlace.x > 900 || glm::distance(centerOf(glm::ivec2(x, z)), chefPlace) > 1.9f);
}

static void makeMap()
{
	mapOfScene = currentScene;
	if (cellsOfScene[currentScene].empty()) cellsOfScene[currentScene].assign(SIZE * SIZE, UNKNOWN);
}

// Breadth-first search from the goal: every cell knows the next one on the way
static std::vector<glm::ivec2> nextCell;
static glm::ivec2 plannedGoal(-1, -1);

static void plan(glm::ivec2 goal)
{
	if (goal == plannedGoal && mapOfScene == currentScene) return;
	plannedGoal = goal;
	nextCell.assign(SIZE * SIZE, glm::ivec2(-1, -1));
	std::queue<glm::ivec2> wave;
	wave.push(goal);
	nextCell[goal.x * SIZE + goal.y] = goal;
	while (!wave.empty())
	{
		glm::ivec2 c = wave.front(); wave.pop();
		for (int dx = -1; dx <= 1; dx++) for (int dz = -1; dz <= 1; dz++)
		{
			glm::ivec2 n(c.x + dx, c.y + dz);
			if (!isFreeCell(n.x, n.y) || nextCell[n.x * SIZE + n.y].x != -1) continue;
			if (dx != 0 && dz != 0 && (!isFreeCell(c.x + dx, c.y) || !isFreeCell(c.x, c.y + dz))) continue;
			nextCell[n.x * SIZE + n.y] = c;
			wave.push(n);
		}
	}
}

static glm::vec3 nextPoint(glm::vec3 from, glm::vec3 goal)
{
	plan(cellOf(goal));
	glm::ivec2 c = cellOf(from);
	if (!isFreeCell(c.x, c.y))		// pushed out of the free area: the nearest free cell that knows the way
	{
		float best = 1e9f; glm::ivec2 bestCell = c;
		for (int dx = -5; dx <= 5; dx++) for (int dz = -5; dz <= 5; dz++)
			if (isFreeCell(c.x + dx, c.y + dz) && nextCell[(c.x + dx) * SIZE + c.y + dz].x != -1)
			{
				float d = glm::distance(centerOf(glm::ivec2(c.x + dx, c.y + dz)), glm::vec3(from.x, 0, from.z));
				if (d < best) { best = d; bestCell = glm::ivec2(c.x + dx, c.y + dz); }
			}
		return centerOf(bestCell);
	}
	// Look some cells ahead, but only along a straight free line
	glm::vec3 start(from.x, 0, from.z), target = centerOf(c);
	for (int i = 0; i < 16 && c != plannedGoal; i++)
	{
		c = nextCell[c.x * SIZE + c.y];
		if (c.x == -1) return goal;
		glm::vec3 candidate = c == plannedGoal ? goal : centerOf(c);
		candidate.y = 0;
		for (float t = 0; t <= 1; t += 0.2f / std::max(0.2f, glm::distance(start, candidate)))
		{
			glm::ivec2 between = cellOf(glm::mix(start, candidate, t));
			if (!isFreeCell(between.x, between.y) && between != cellOf(from) && between != plannedGoal) return target;
		}
		target = candidate;
	}
	return target;
}

// ---------- the keys

static void setKey(int k, bool down)
{
	static std::set<int> pressed;
	if (down && pressed.insert(k).second) key(k, true);
	if (!down && pressed.erase(k)) key(k, false);
}

static void stopWalking() { for (int k : { GLFW_KEY_W, GLFW_KEY_A, GLFW_KEY_S, GLFW_KEY_D, GLFW_KEY_LEFT, GLFW_KEY_RIGHT, GLFW_KEY_LEFT_SHIFT }) setKey(k, false); }

// Presses the keys that move the player closest to this direction, and turns the camera there
static void steer(glm::vec3 direction)
{
	direction.y = 0;
	if (glm::length(direction) < 0.01f) { stopWalking(); return; }
	direction = glm::normalize(direction);
	glm::vec3 front = glm::normalize(glm::vec3(camera.viewDirection.x, 0, camera.viewDirection.z));
	float along = glm::dot(direction, front), side = glm::dot(direction, camera.right);
	setKey(GLFW_KEY_W, along > 0.38f);
	setKey(GLFW_KEY_S, along < -0.38f);
	setKey(GLFW_KEY_D, side > 0.38f);
	setKey(GLFW_KEY_A, side < -0.38f);
	setKey(GLFW_KEY_RIGHT, side > 0.12f);
	setKey(GLFW_KEY_LEFT, side < -0.12f);
}

static void jump() { key(GLFW_KEY_SPACE, true); step(frameTime); key(GLFW_KEY_SPACE, false); }

// Turns the camera to a place while standing still. Returns true when it looks there
static bool lookAt(glm::vec3 goal)
{
	glm::vec3 way = goal - player.node->position; way.y = 0;
	if (glm::length(way) < 0.1f) return true;
	way = glm::normalize(way);
	glm::vec3 front = glm::normalize(glm::vec3(camera.viewDirection.x, 0, camera.viewDirection.z));
	float side = glm::dot(way, camera.right);
	bool behind = glm::dot(way, front) < 0;
	for (int k : { GLFW_KEY_W, GLFW_KEY_A, GLFW_KEY_S, GLFW_KEY_D }) setKey(k, false);
	setKey(GLFW_KEY_RIGHT, side > 0.06f || (behind && side >= 0));
	setKey(GLFW_KEY_LEFT, side < -0.06f || (behind && side < 0));
	return !behind && std::abs(side) <= 0.06f;
}

// A barrel that will be here in less than 0.45 s
static bool barrelComes()
{
	glm::vec3 p = player.node->position;
	static std::map<const Node*, glm::vec3> old;
	bool comes = false;
	for (auto& e : enemies->children)
	{
		if (e->name.compare(0, 6, "Barrel") != 0 || !e->visible) { old.erase(e.get()); continue; }
		if (old.count(e.get()))
		{
			glm::vec3 v = (e->position - old[e.get()]) / (float)frameTime - player.velocity;
			glm::vec3 d = e->position - p;
			v.y = d.y = 0;
			float speed = glm::length(v);
			if (speed > 0.5f && speed < 40)
			{
				float time = -glm::dot(d, v) / (speed * speed);		// when it is closest
				float distance = glm::length(d + v * time);
				if (time > 0 && time < 0.42f && distance < 1.15f && std::abs(e->position.y - p.y) < 1.5f) comes = true;
			}
		}
		old[e.get()] = e->position;
	}
	return comes;
}

// Something swings or spins right in front of the player
static bool mustWait()
{
	glm::vec3 p = player.node->position;
	for (auto& e : enemies->children)
		if (e->name == "WreckingBall")
		{
			glm::vec3 ball = glm::vec3(e->getWorldMatrix() * glm::vec4(0, -3.6f, 0, 1));
			float before = std::abs(p.z - ball.z);
			if (before < 2.4f && before > 1.0f && std::abs(ball.x - p.x) < 2.6f) return true;
		}
	return false;
}

bool walkTo(glm::vec3 goal, float closeEnough, double timeLimit)
{
	if (mapOfScene != currentScene) { makeMap(); plannedGoal = glm::ivec2(-1, -1); }
	double end = simulatedTime + timeLimit;
	int startTask = currentTask;
	glm::vec3 lastPlace = player.node->position;
	double lastMove = simulatedTime;

	while (simulatedTime < end && gameState == PLAYING && currentTask == startTask)
	{
		glm::vec3 p = player.node->position;
		glm::vec3 way = goal - p; way.y = 0;
		if (glm::length(way) < closeEnough) { stopWalking(); return true; }

		Node* chefNode = currentScene == KITCHEN && currentTask == TASK_INGREDIENTS ? enemies->find("Chef") : nullptr;
		glm::vec3 newPlace = chefNode != nullptr ? chefNode->position : glm::vec3(1000);
		if (glm::distance(newPlace, chefPlace) > 0.4f) { chefPlace = newPlace; plannedGoal = glm::ivec2(-1, -1); }

		if (glm::distance(p, lastPlace) > 0.5f) { lastPlace = p; lastMove = simulatedTime; }
		bool wait = mustWait();
		if (wait && simulatedTime - lastMove < 6) steer(glm::vec3(0));
		else steer(nextPoint(p, goal) - p);

		if (player.onGround && barrelComes()) jump();
		else if (player.onGround && !wait && simulatedTime - lastMove > 1.0) { jump(); lastMove = simulatedTime; }
		step(frameTime);
	}
	stopWalking();
	return currentTask != startTask;
}

// ---------- the lagoon: from platform to platform

static float armAngle(const Node& spinner, glm::vec3 p)		// how far the arm is from the player, in degrees
{
	glm::vec3 d = p - spinner.position;
	float place = glm::degrees(std::atan2(-d.z, d.x));
	float a = std::remainder(place - spinner.rotation.y, 180.0f);
	return a;
}

// Runs from one platform to the next one and jumps at the edge
static bool hop(glm::vec3 goal, double timeLimit)
{
	double end = simulatedTime + timeLimit;
	int startTask = currentTask;
	bool jumped = false, ready = false, sprints = false;
	while (simulatedTime < end && gameState == PLAYING && currentTask == startTask)
	{
		glm::vec3 p = player.node->position;
		glm::vec3 way = goal - p; way.y = 0;
		float distance = glm::length(way);
		if (distance < 0.25f && player.onGround) { stopWalking(); return true; }
		if (p.x < 31 && goal.x > 36) return false;			// back on the shore
		glm::vec3 ahead = p + glm::normalize(way) * 0.55f;
		ahead.y = p.y - 0.4f;
		bool groundAhead = getGroundHeight(ahead.x, ahead.z) > -0.55f;
		groundAhead |= surfaceAt(glm::vec3(ahead.x, p.y, ahead.z), 0.1f) > p.y - 0.5f;

		Node* spinner = enemies->find("Spinner");
		float arm = armAngle(*spinner, p);
		bool nearArm = glm::distance(p, spinner->position) < 3.1f && player.onGround && arm > 0 && arm < 25;

		// Over the platform with the spinning arm: wait until it has just passed, then sprint
		bool crossing = std::abs(p.x - 49.5f) < 3 && std::abs(goal.x - 49.5f) < 3 && (sprints || distance > 2);
		glm::vec3 a = p - spinner->position, b = goal - spinner->position;
		bool withTheArm = std::remainder(std::atan2(-b.z, b.x) - std::atan2(-a.z, a.x), 6.2832f) > 0;
		if (!ready) { ready = lookAt(goal); if (ready && crossing) ready = withTheArm ? arm < -50 || arm > 25 : arm < -4 && arm > -30; }
		else if (distance > 0.2f) { steer(way); setKey(GLFW_KEY_LEFT_SHIFT, crossing || (sprints && distance > 1)); sprints |= crossing; }
		else steer(glm::vec3(0));
		if (player.onGround && nearArm) jump();
		else if (player.onGround && ready && !groundAhead) { jump(); jumped = true; }
		else if (!player.onGround && jumped && player.canJumpAgain && player.velocity.y < -3 && distance > 1.5f) jump();
		step(frameTime);
	}
	stopWalking();
	return currentTask != startTask;
}

static const glm::vec3 STONES[] = { glm::vec3(33.3f, 0, 10), glm::vec3(38.5f, 0, 10), glm::vec3(43, 0, 7), glm::vec3(46.9f, 0, 6.4f), glm::vec3(52.1f, 0, 6.4f), glm::vec3(52.1f, 0, 11.6f), glm::vec3(55.5f, 0, 12.5f), glm::vec3(59.7f, 0, 10.3f) };

static void crossLagoon(bool forward)
{
	int count = 8;
	double end = simulatedTime + 120;
	int startTask = currentTask;
	while (simulatedTime < end && gameState == PLAYING && currentTask == startTask)
	{
		step(frameTime);
		// start with the stone closest to the player
		int best = 0;
		for (int i = 1; i < count; i++)
			if (glm::distance(glm::vec2(player.node->position.x, player.node->position.z), glm::vec2(STONES[i].x, STONES[i].z))
				< glm::distance(glm::vec2(player.node->position.x, player.node->position.z), glm::vec2(STONES[best].x, STONES[best].z))) best = i;
		if (!forward && best == 0) return;
		int next = glm::clamp(best + (forward ? 1 : -1), 0, count - 1);
		if (best == count - 1 && forward) next = best;
		if (!hop(STONES[next], 12)) if (player.node->position.x < 35.0f) { if (!forward) return; walkTo(STONES[0], 0.5f, 40); }
	}
}

// ---------- the tasks

static void useFromInventory(int item)
{
	tap(GLFW_KEY_I); checkWorld();
	check(gameState == INVENTORY, "the inventory does not open");
	step(); step();
	check(click(std::string("##") + ITEMS[item].name), std::string("no item in the inventory: ") + ITEMS[item].name);
	step();
	check(click("Use"), "no Use button");
	step();
}

static glm::vec3 placeOf(const std::string& name) { return scene->find(name)->getWorldPosition(); }

static void playCamp()
{
	switch (currentTask)
	{
	case TASK_RED_FLAG: walkTo(placeOf("Red flag") + glm::vec3(0.9f, 0, 0), 0.2f, 120); break;
	case TASK_BLUE_FLAG:
		if (player.node->position.x < 33) walkTo(STONES[0], 0.5f, 150);
		if (gameState == PLAYING && currentTask == TASK_BLUE_FLAG) crossLagoon(true);
		break;
	case TASK_GOLDEN_FLAG:
		if (player.node->position.x > 35.0f) crossLagoon(false);
		if (gameState == PLAYING) walkTo(placeOf("Golden flag") + glm::vec3(0, 0, 0.9f), 0.2f, 150);
		break;
	case TASK_CABIN:
		if (doorOpen) step(frameTime);
		else if (!hasItem(KEY)) { if (walkTo(placeOf("Key") + glm::vec3(0, 0, 1.2f), 0.5f, 120)) { tap(GLFW_KEY_E); checkWorld(); } }
		else if (walkTo(placeOf("Door") + glm::vec3(0.6f, 0, 1.6f), 0.5f, 60)) { tap(GLFW_KEY_E); checkWorld(); }
		break;
	}
}

static void playKitchen(unsigned seed)
{
	static const glm::vec3 STAND[] = { glm::vec3(-10.1f, 0, 7.1f), glm::vec3(5.4f, 0, 2.1f), glm::vec3(-9.4f, 0, -7.1f), glm::vec3(9.6f, 0, -7.2f), glm::vec3(-5.4f, 0, -3.1f) };
	if (currentTask == TASK_INGREDIENTS)
	{
		for (int i = 0; i < 5; i++)
		{
			int item = TOMATO + (i + seed) % 5;
			if (hasItem(item)) continue;
			if (walkTo(STAND[item - TOMATO], 0.4f, 40)) { tap(GLFW_KEY_E); checkWorld(); }
			return;
		}
	}
	else if (currentTask == TASK_RECIPE)
	{
		if (!walkTo(glm::vec3(0, 0, 0.6f), 0.5f, 40)) return;
		int item = recipe[placedIngredients];
		if (heldItem == item) { tap(GLFW_KEY_E); checkWorld(); }
		else useFromInventory(item);
	}
}

static void waitForLoading()
{
	for (int i = 0; i < 300 && gameState == LOADING; i++) step();
	check(gameState != LOADING, "the loading never ends");
}

Result playGame(int camper, int firstScene, unsigned seed)
{
	Result result;
	randomNumbers.seed(seed);
	double start = simulatedTime;
	step();
	check(gameState == MENU, "the bot must start in the menu");
	check(click(camper == GWEN ? "Gwen (normal)" : "Duncan (hard, everything is 20% faster)"), "no camper button");
	check(click(firstScene == CAMP ? "Scene 1: Camp Wawanakwa" : "Scene 2: Chef's kitchen"), "no scene button");
	check(gameState == LOADING && currentScene == firstScene && character == camper, "the wrong scene or camper was started");
	mapOfScene = 0;

	int lastTask = -1;
	double lastProgress = simulatedTime;
	while (gameState != WON && result.problem.empty())
	{
		switch (gameState)
		{
		case LOADING: waitForLoading(); mapOfScene = 0; break;
		case STORY: step(); tap(GLFW_KEY_ENTER); break;
		case PLAYING: step(frameTime); if (gameState != PLAYING) break; if (currentScene == CAMP) playCamp(); else playKitchen(seed); break;
		case LOST: result.deaths++; stopWalking(); step(); check(click("Try again"), "no Try again button"); lastProgress = simulatedTime; break;
		default: result.problem = "unexpected state " + std::to_string(gameState); break;
		}
		if (currentTask != lastTask)
		{
			lastTask = currentTask;
			lastProgress = simulatedTime;
			if (getenv("VERBOSE")) std::cout << "  " << (int)(simulatedTime - start) << " s: scene " << currentScene << ", " << getTaskTitle() << ", hearts " << player.hearts << std::endl;
		}
		if (simulatedTime - lastProgress > 600) result.problem = "no progress in task " + std::to_string(currentTask + 1);
		if (result.deaths > 60) result.problem = "too many deaths";
	}
	stopWalking();
	releaseKeys();
	result.won = gameState == WON;
	result.seconds = simulatedTime - start;
	return result;
}
