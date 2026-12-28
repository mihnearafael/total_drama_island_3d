#include "play.hpp"
#include <algorithm>
#include <cmath>
#include <deque>
#include <sstream>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <map>
#include <queue>
#include <set>
#include "Enemies/traps.hpp"
#include "Items/inventory.hpp"
#include "Items/pickups.hpp"
#include "Player/player.hpp"
#include "Scene/trails.hpp"
#include "Tasks/tasks.hpp"
#include "pilot.hpp"
#include "world.hpp"

double frameTime = 1.0 / 60.0;
bool taskWasChanged = false;
int hits = 0;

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

static std::string nearThings(glm::vec3 p)
{
	std::string text = ", near:";
	for (auto& e : enemies->children) if (glm::distance(e->position, p) < 4.5f) text += " " + e->name + " " + std::to_string(glm::distance(e->position, p));
	return text + ", speed " + std::to_string(player.velocity.y);
}

// The last frames before a failure
static std::deque<std::string> lastFrames;

static void checkBody(glm::vec3 p)
{
	static glm::vec3 old(0);
	std::ostringstream line;
	line << "at " << p.x << " " << p.y << " " << p.z << ", speed " << player.velocity.x << " " << player.velocity.y << " " << player.velocity.z << ", ground " << player.onGround << ", state " << gameState << nearThings(p);
	lastFrames.push_back(line.str());
	if (lastFrames.size() > 8) lastFrames.pop_front();
	std::string where = " at " + std::to_string(p.x) + " " + std::to_string(p.y) + " " + std::to_string(p.z);

	// Not inside of anything, and no way through a wall. Long frames are left out: there the way is not a straight line
	static bool wasFree = true;
	float overlap = overlapAt(p);
	if (wasFree && !playerWasMoved) check(overlap < 0.021f, "the player is " + std::to_string(overlap) + " inside an obstacle" + where + ", before at " + std::to_string(old.x) + " " + std::to_string(old.y) + " " + std::to_string(old.z));
	wasFree = overlap < 0.021f;
	if (!playerWasMoved && glm::distance(old, p) < 0.5f)
		for (float height : { 0.7f, 1.05f, 1.4f })
			if (goesThrough(old + glm::vec3(0, height, 0), p + glm::vec3(0, height, 0))) check(false, "the player went through something" + where);
	old = p;
	playerWasMoved = false;

	// While the window is minimised the game stands still. Then this is the same moment again, there is nothing new to check
	static double lastTime = -1;
	bool standsStill = gameTime == lastTime;
	lastTime = gameTime;

	// Nobody floats: whoever stands has the feet exactly on a surface
	if (!standsStill && player.onGround && player.velocity.y <= 0 && gameState == PLAYING)		// after a hit the player starts with a small hop
	{
		// The traps move after the player. One step of a stomper is at most 4 cm up or 20 cm down
		const float ABOVE = 0.045f;
		bool onTrap = false;
		for (auto& e : enemies->children) if (e->name == "Stomper" && glm::distance(glm::vec2(e->position.x, e->position.z), glm::vec2(p.x, p.z)) < 2.2f) onTrap = true;
		float below = surfaceAt(p, ABOVE);
		if (std::abs(p.y - below) < ABOVE || (onTrap && p.y - below < 0.21f)) onSurface++;
		else
		{
			bool held = false;
			for (int i = 0; i < 16; i++)
			{
				glm::vec3 foot = p + 0.151f * glm::vec3(std::cos(i * 0.3927f), 0, std::sin(i * 0.3927f));
				float under = surfaceAt(foot, ABOVE);
				if (std::abs(p.y - under) < ABOVE || (onTrap && p.y - under < 0.21f)) held = true;
			}
			if (held) onFoot++;
			else
			{
				// Then something must touch the body
				float space = 1;
				for (float height : { 0.7f, 1.05f, 1.4f }) space = std::min(space, spaceAround(p + glm::vec3(0, height, 0), 1));
				wedged++;
				// Things that move do it after the player. When one of them leaves from under the feet, it takes one more step to fall
				static int inARow = 0; static double lastTime = 0;
				if (simulatedTime - lastTime > 0.25) inARow = 0;
				inARow++; lastTime = simulatedTime;
				bool onMovingThing = isMovingThingNear(p);
				for (auto& e : enemies->children) if (glm::distance(e->position, p) < 4.0f) onMovingThing = true;		// a rock can already be back at the top
				// (or it carries the player down, then the feet follow it up to 10 cm behind)
				if (space > 0.45f && !(onMovingThing && (inARow < 3 || p.y - below < 0.1f)))
				{
					for (const std::string& line : lastFrames) std::cout << "    " << line << std::endl;
					check(false, "the player floats " + std::to_string(p.y - below) + " above the surface" + where + nearThings(p));
				}
			}
		}
	}

	// The camera must see the player from outside of everything
	check(camera.position.y > getGroundHeight(camera.position.x, camera.position.z), "the camera is under the ground");
	float space = spaceAround(camera.position, 0.3f);
	if (space < 0.18f && overlap < 0.021f) check(false, "the camera is only " + std::to_string(space) + " away from something, player" + where);
}

void checkWorld()
{
	static bool worldIsOld = true;
	static bool wasFlying = false;
	if (gameState == LOADING) { worldIsOld = playerWasMoved = true; wasFlying = false; }
	else if (worldIsOld && scene != nullptr && player.node != nullptr && gameState != MENU) { readWorld(); worldIsOld = false; }

	static int lastTask = 0, lastScene = 0;
	static GameState lastState = MENU;
	bool inGame = gameState != MENU && gameState != LOADING;

	if (inGame && player.node != nullptr && scene != nullptr)
	{
		glm::vec3 p = player.node->position;
		check(isNumber(p) && isNumber(player.velocity), "the position of the player is not a number");
		check(isNumber(camera.position) && isNumber(camera.viewDirection), "the camera is not a number");
		bool isFlying = player.flightTime > 0;
		check(std::max(std::abs(p.x), std::abs(p.z)) < 290.0f, "the player left the island");
		check(p.y > getGroundHeight(p.x, p.z) - 0.01f, "the player is under the ground");
		check(p.y > -1.21f, "the player is under the water");
		// Two jumps reach 3.4 m. In a long frame the player can land and jump again, so twice as much is the limit. Only the catapult throws higher
		static float lastFloor = 0, lastHeight = 0;
		static long lastFrame = 0;		// some tests play frames without this check, then it starts again
		bool isNew = frameCount > lastFrame + 1;
		lastFrame = frameCount;
		bool wasPutBack = p.y > lastHeight + 1.1f && glm::distance(p, player.safePosition) < 1.0f;		// out of the water, to the last dry place
		lastHeight = p.y;
		if (isNew || isFlying || wasFlying || playerWasMoved || wasPutBack || player.onGround) lastFloor = p.y;
		check(p.y < lastFloor + 7.0f, "the player flies away at " + std::to_string(p.x) + " " + std::to_string(p.y) + " " + std::to_string(p.z) + ", last on the ground at " + std::to_string(lastFloor));
		check(!isFlying || player.flightTime <= 5.0f, "the flight is too long");
		check(player.hearts <= 3.0f && player.hearts > -1.01f, "wrong number of hearts");
		check(player.hearts > 0.0f || gameState != PLAYING, "plays without hearts");

		// In the air over the island nothing can be in the way. After it the player stands in the camp
		if (isFlying) playerWasMoved = true;
		else if (wasFlying) { playerWasMoved = true; check(glm::distance(p, CAMP_CENTER) < 0.5f + 7 * std::min(deltaTime, 0.25), "the flight does not end in the camp but at " + std::to_string(p.x) + " " + std::to_string(p.y) + " " + std::to_string(p.z) + ", state " + std::to_string(gameState)); check(player.node->rotation.x == 0, "the player does not stand after the flight"); }
		if (!isFlying) checkBody(p);
		wasFlying = isFlying;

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

// What has probably hurt the player at this place
static std::string getClosestEnemy(glm::vec3 p)
{
	std::string name = "water";
	float closest = p.y < 0.1f && currentScene == CAMP ? 0.5f : 12.0f;
	std::function<void(const Node&)> look = [&](const Node& n)
	{
		float distance = glm::distance(n.getWorldPosition(), p);
		if (n.visible && n.model != nullptr && distance < closest) { closest = distance; name = n.name == "Part" ? n.parent->name : n.name; }
		for (auto& c : n.children) if (n.visible) look(*c);
	};
	look(*enemies);
	return name;
}

// To look at one frame in detail: SLOW=<number of the frame> prints every small step in it
static void showSteps(double seconds)
{
	int steps = (int)std::ceil(std::min(seconds, 0.25) * 120);
	std::cout << "frame " << frameCount + 1 << ", " << steps << " steps" << std::endl;
	for (int i = 0; i < steps; i++)
	{
		float dt = (float)(std::min(seconds, 0.25) / steps);
		gameTime += dt;
		updatePlayer(dt);
		glm::vec3 p = player.node->position;
		std::cout << "  " << i << ": " << p.x << " " << p.y << " " << p.z << ", speed " << player.velocity.x << " " << player.velocity.y << " " << player.velocity.z << ", ground " << player.onGround << ", inside " << overlapAt(p) << std::endl;
		updateTraps(dt);
		for (auto& e : enemies->children) if (e->children.size() == 1 && glm::distance(e->position, p) < 4) std::cout << "      " << e->name << " at " << e->position.x << " " << e->position.y << " " << e->position.z << ", part at " << e->children[0]->position.x << " " << e->children[0]->position.y << std::endl;
	}
}

void step(double seconds)
{
	float hearts = player.hearts;
	glm::vec3 p = player.node != nullptr && gameState == PLAYING ? player.node->position : glm::vec3(0);
	glm::vec3 v = player.velocity;
	if (getenv("SLOW") && frameCount + 1 == atol(getenv("SLOW"))) showSteps(seconds);
	frame(seconds);
	checkWorld();
	if (getenv("TRACE") && frameCount % 30 == 0)
		std::cout << "    " << simulatedTime << " s, state " << gameState << ", at " << p.x << " " << p.y << " " << p.z << ", speed " << v.x << " " << v.y << " " << v.z << ", hearts " << player.hearts << ", plans " << plansTried << ", steps " << simulatedSteps << std::endl;
	hits += player.hearts < hearts;
	if (getenv("VERBOSE") && player.hearts < hearts)
		std::cout << "    hit: " << hearts << " -> " << player.hearts << " by " << getClosestEnemy(p) << " at " << p.x << " " << p.y << " " << p.z << ", speed " << v.x << " " << v.y << " " << v.z << ", task " << currentTask + 1 << std::endl;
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
	float limit = currentScene == CAMP ? 66.0f : 38.6f;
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

static glm::vec3 findNextPoint(glm::vec3 from, glm::vec3 goal)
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
	// Already in the middle of this cell: go to the next one, also if the straight line to it passes a corner. Otherwise the bot runs back and forth here
	if (glm::distance(start, target) < 0.1f && nextCell[c.x * SIZE + c.y].x != -1) target = centerOf(nextCell[c.x * SIZE + c.y]);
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

// Crossing the corner of a blocked cell the bot keeps its last goal, otherwise it turns around at every such corner.
// isBlocked = it does not get on for some time, so something is really in the way
static glm::vec3 nextPoint(glm::vec3 from, glm::vec3 goal, bool isBlocked)
{
	static glm::vec3 last(1000);
	glm::ivec2 c = cellOf(from);
	float distance = glm::distance(glm::vec3(from.x, 0, from.z), last);
	if (!isFreeCell(c.x, c.y) && !isBlocked && distance > 0.1f && distance < 1.5f) return last;
	last = findNextPoint(from, goal); last.y = 0;
	return last;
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

// CHAOS=1: while the bot plays, somebody pauses, saves and loads, turns the window into another size, opens the inventory or lets the
// computer freeze, about every 3 seconds. The game must still be won
long disturbances[7] = {};
void disturb()
{
	static std::mt19937 random(pilotRandom());
	static double next = 0;
	if (next > simulatedTime + 10) next = 0;
	if (gameState != PLAYING || simulatedTime < next) return;
	next = simulatedTime + 1 + random() % 4;
	int what = random() % 7;
	disturbances[what]++;
	int task = currentTask; size_t items = inventory.size(); glm::vec3 place = player.node->position;
	switch (what)
	{
	case 0: tap(GLFW_KEY_ESCAPE); frames(1 + random() % 20); if (random() % 2) tap(GLFW_KEY_ESCAPE); else check(click("Continue"), "no Continue button"); step(); break;
	case 1:
		if (player.flightTime > 0) break;
		tap(GLFW_KEY_F5); step(); if (gameState != PLAYING) break;
		tap(GLFW_KEY_F9); for (int i = 0; i < 400 && gameState == LOADING; i++) step();
		if (gameState == STORY) tap(GLFW_KEY_ENTER);
		mapOfScene = 0; playerWasMoved = true; step();
		check(gameState == PLAYING || gameState == LOST, "not playing after loading, state " + std::to_string(gameState));
		if (gameState == PLAYING) check(currentTask >= task && inventory.size() >= items && glm::distance(player.node->position, place) < 6, "another place or task after saving and loading: " + std::to_string(glm::distance(player.node->position, place)) + " m away, task " + std::to_string(currentTask) + " instead of " + std::to_string(task));
		break;
	case 2: resizeWindow(640 + random() % 1300, 360 + random() % 800); frames(3); if (random() % 2) resizeWindow(1280, 720); step(); break;
	case 3: { const double FREEZE[] = { 0.3, 1.0, 5.0, 60.0 }; playerWasMoved = true; step(FREEZE[random() % 4]); playerWasMoved = true; } break;
	case 4: tap(GLFW_KEY_I); frames(1 + random() % 20); if (gameState == INVENTORY) tap(GLFW_KEY_I); step(); break;
	case 5: { const double RATES[] = { 20, 30, 37, 60, 120, 144, 240 }; frameTime = 1 / RATES[random() % 7]; } break;
	case 6: mouse(100 + random() % 800, 100 + random() % 500); mouseButton(1, true); frames(2); mouse(100 + random() % 800, 100 + random() % 500); frames(3); mouseButton(1, false); step(); break;
	}
	playerWasMoved = true;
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
		static const bool isChaos = getenv("CHAOS") != nullptr;
		if (isChaos) { disturb(); if (gameState != PLAYING || currentTask != startTask) break; if (mapOfScene != currentScene) { makeMap(); plannedGoal = glm::ivec2(-1, -1); } }
		glm::vec3 p = player.node->position;
		glm::vec3 way = goal - p; way.y = 0;
		if (glm::length(way) < closeEnough) { stopWalking(); return true; }

		Node* chefNode = currentScene == KITCHEN && currentTask == TASK_INGREDIENTS ? enemies->find("Chef") : nullptr;
		glm::vec3 newPlace = chefNode != nullptr ? chefNode->position : glm::vec3(1000);
		if (glm::distance(newPlace, chefPlace) > 0.4f) { chefPlace = newPlace; plannedGoal = glm::ivec2(-1, -1); }

		if (glm::distance(p, lastPlace) > 0.5f) { lastPlace = p; lastMove = simulatedTime; }
		steer(nextPoint(p, goal, simulatedTime - lastMove > 0.5) - p);
		if (player.onGround && simulatedTime - lastMove > 1.0) { jump(); lastMove = simulatedTime; }
		step(frameTime);
	}
	stopWalking();
	return currentTask != startTask;
}

// ---------- the tasks

static void useFromInventory(int item)
{
	if (gameState == PLAYING) { tap(GLFW_KEY_I); checkWorld(); }
	check(gameState == INVENTORY, "the inventory does not open");
	step(); step();
	check(click(std::string("##") + ITEMS[item].name), std::string("no item in the inventory: ") + ITEMS[item].name);
	step();
	check(click("Use"), "no Use button");
	step();
	if (gameState == INVENTORY) { tap(GLFW_KEY_I); checkWorld(); }		// at the big table it stays open
}

static glm::vec3 placeOf(const std::string& name) { return scene->find(name)->getWorldPosition(); }

// After a flag: to its catapult and back to the camp
static void flyHome()
{
	Node* catapult = scene->find("Catapult " + std::to_string(currentTask));
	glm::vec3 place = catapult->position;
	double end = simulatedTime + 20;
	while (simulatedTime < end && gameState == PLAYING && glm::distance(player.node->position, place) > 2.3f) { steer(place - player.node->position); step(frameTime); }
	stopWalking();
	if (gameState != PLAYING) return;
	tap(GLFW_KEY_E); checkWorld();
	check(player.flightTime > 0, "the catapult does not work");
	while (player.flightTime > 0 && gameState == PLAYING) step(frameTime);
}

static void playCamp()
{
	glm::vec3 p = player.node->position;
	if (currentTask > TASK_RED_FLAG && glm::distance(p, scene->find("Catapult " + std::to_string(currentTask))->position) < 12) { flyHome(); return; }
	switch (currentTask)
	{
	case TASK_RED_FLAG:
		if (p.x < -17 || walkTo(glm::vec3(-20, 0, 10), 1, 100)) followWay(getAlleyWay(), 0.5f, 600);
		break;
	case TASK_BLUE_FLAG:
		if (p.x > 17 || walkTo(glm::vec3(20, 0, 10), 1, 100)) followWay(getLagoonWay(), 0.5f, 600);
		break;
	case TASK_GOLDEN_FLAG:
		if (p.z < -13 || walkTo(glm::vec3(0, 0, -16), 1, 100)) followWay(getMountainWay(), 0.5f, 600);
		break;
	case TASK_CABIN:
		if (doorOpen) step(frameTime);
		else if (!hasItem(KEY)) { if (walkTo(placeOf("Key") + glm::vec3(0, 0, 1.2f), 0.5f, 120)) { tap(GLFW_KEY_E); checkWorld(); } }
		else if (walkTo(placeOf("Door") + glm::vec3(0.6f, 0, 1.6f), 0.5f, 60)) { tap(GLFW_KEY_E); checkWorld(); }
		break;
	}
}

// Meters from every cell of the house to a goal (Dijkstra). Close to the walls the way is a little longer, so the bot runs in the middle of the lanes
struct WayField
{
	std::vector<float> left;
	std::vector<glm::ivec2> next;
};

static const WayField& getWayField(glm::ivec2 goal)
{
	static std::map<int, WayField> fields;		// the house is the same in every game
	WayField& f = fields[goal.x * SIZE + goal.y];
	if (!f.left.empty()) return f;
	f.left.assign(SIZE * SIZE, 1e6f); f.next.assign(SIZE * SIZE, goal);
	typedef std::pair<float, int> Entry;
	std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> wave;
	f.left[goal.x * SIZE + goal.y] = 0; wave.push({ 0.0f, goal.x * SIZE + goal.y });
	while (!wave.empty())
	{
		Entry e = wave.top(); wave.pop();
		if (e.first > f.left[e.second]) continue;
		glm::ivec2 c(e.second / SIZE, e.second % SIZE);
		for (int dx = -1; dx <= 1; dx++) for (int dz = -1; dz <= 1; dz++)
		{
			glm::ivec2 n(c.x + dx, c.y + dz);
			if (!isFreeCell(n.x, n.y) || (dx != 0 && dz != 0 && (!isFreeCell(n.x, c.y) || !isFreeCell(c.x, n.y)))) continue;
			bool besideWall = false;
			for (int k = 0; k < 4; k++) if (!isFreeCell(n.x + (k == 0) - (k == 1), n.y + (k == 2) - (k == 3))) besideWall = true;
			float length = e.first + CELL * (dx != 0 && dz != 0 ? 1.414f : 1.0f) * (besideWall ? 1.5f : 1.0f);
			if (length < f.left[n.x * SIZE + n.y]) { f.left[n.x * SIZE + n.y] = length; f.next[n.x * SIZE + n.y] = c; wave.push({ length, n.x * SIZE + n.y }); }
		}
	}
	return f;
}

static float lookFrom(const WayField& f, glm::ivec2 goal, glm::vec3 from, glm::vec3* ahead)
{
	from.y = 0;
	glm::ivec2 c = cellOf(from), best = c;
	float left = 1e6f;
	for (int size = 1; size < 6 && left > 1e5f; size += 2)
		for (int dx = -size; dx <= size; dx++) for (int dz = -size; dz <= size; dz++)
		{
			glm::ivec2 n(c.x + dx, c.y + dz);
			float there = f.left[n.x * SIZE + n.y] + glm::distance(from, centerOf(n));
			if (there < left) { left = there; best = n; }
		}
	if (ahead != nullptr)
	{
		for (int i = 0; i < 9 && best != goal; i++) best = f.next[best.x * SIZE + best.y];
		*ahead = centerOf(best);
	}
	return left;
}

// Where to stand to take something: a free cell that is close enough, and as far as possible from the traps
static glm::ivec2 getStandingCell(glm::vec3 thing, float reach)
{
	glm::ivec2 best(-1, -1); float mostSpace = -1;
	for (int x = 0; x < SIZE; x++) for (int z = 0; z < SIZE; z++)
	{
		glm::vec3 p = centerOf(glm::ivec2(x, z)), t = thing; t.y = 0;
		if (glm::distance(p, t) > reach || !isFreeCell(x, z)) continue;
		float space = 4;
		for (auto& e : enemies->children) if (e->name != "Chef" && e->name != "Chef_NextPlace") space = std::min(space, glm::distance(p, e->position));
		if (space > mostSpace) { mostSpace = space; best = glm::ivec2(x, z); }
	}
	return best;
}

static bool runThroughHouse(glm::vec3 thing, float reach, double timeLimit)
{
	if (mapOfScene != currentScene) makeMap();
	chefPlace = glm::vec3(1000);
	glm::ivec2 goal = getStandingCell(thing, reach);
	check(goal.x >= 0, "no free place near " + std::to_string(thing.x) + " " + std::to_string(thing.z));
	if (goal.x < 0) return false;
	const WayField& field = getWayField(goal);
	return followWay([&field, goal] { return Guide{ [&field, goal](glm::vec3 from, glm::vec3* ahead) { return lookFrom(field, goal, from, ahead); }, centerOf(goal) }; }, 0.6f, timeLimit);
}

static void playKitchen(unsigned seed)
{
	if (currentTask == TASK_INGREDIENTS)
	{
		// The closest ingredient first, or one after another in the order of the list
		int best = NO_ITEM; float shortest = 1e9f;
		if (mapOfScene != currentScene) makeMap();
		chefPlace = glm::vec3(1000);
		for (int i = 0; i < INGREDIENT_COUNT; i++)
		{
			int item = FIRST_INGREDIENT + (i + seed) % INGREDIENT_COUNT;
			if (hasItem(item)) continue;
			glm::ivec2 goal = getStandingCell(placeOf(ITEMS[item].name), 1.6f);
			float way = seed % 3 == 0 ? (float)i : lookFrom(getWayField(goal), goal, player.node->position, nullptr);
			if (way < shortest) { shortest = way; best = item; }
		}
		if (best != NO_ITEM && runThroughHouse(placeOf(ITEMS[best].name), 1.6f, 120)) { tap(GLFW_KEY_E); checkWorld(); }
	}
	else if (currentTask == TASK_RECIPE)
	{
		if (glm::distance(player.node->position, glm::vec3(0, 0, 0.6f)) > 2.2f) { runThroughHouse(glm::vec3(0, 0, 0.9f), 0.7f, 120); return; }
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

Result playTrial(int camper, int task, unsigned seed)
{
	Result result;
	randomNumbers.seed(seed);
	pilotRandom.seed(seed);
	step();
	check(click(camper == GWEN ? "Gwen (normal)" : "Duncan (hard)") && click("Scene 1: Camp Wawanakwa"), "no scene button");
	waitForLoading();
	tap(GLFW_KEY_ENTER);
	currentTask = task;
	taskWasChanged = playerWasMoved = true;
	player.node->position = CAMP_CENTER;
	gameTime = seed % 60;		// the traps are somewhere else each time
	step();

	double start = simulatedTime;
	while (result.problem.empty())
	{
		if (gameState == PLAYING) { step(frameTime); if (gameState == PLAYING) playCamp(); }
		else if (gameState == LOST) { result.deaths++; stopWalking(); step(); check(click("Try again from the last checkpoint"), "no Try again button"); waitForLoading(); mapOfScene = 0; }
		else result.problem = "unexpected state " + std::to_string(gameState);
		if (currentTask == task + 1 && player.flightTime <= 0 && glm::distance(player.node->position, CAMP_CENTER) < 5) break;
		if (simulatedTime - start > 900) result.problem = "no end after 900 s";
		if (result.deaths > 60) result.problem = "too many deaths";
	}
	stopWalking();
	releaseKeys();
	result.won = result.problem.empty();
	result.seconds = simulatedTime - start;
	return result;
}

Result playGame(int camper, int firstScene, unsigned seed)
{
	Result result;
	randomNumbers.seed(seed);
	pilotRandom.seed(seed);
	double start = simulatedTime;
	step();
	check(gameState == MENU, "the bot must start in the menu");
	check(click(camper == GWEN ? "Gwen (normal)" : "Duncan (hard)"), "no camper button");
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
		case LOST: result.deaths++; stopWalking(); step(); check(click("Try again from the last checkpoint"), "no Try again button"); lastProgress = simulatedTime; break;
		default: result.problem = "unexpected state " + std::to_string(gameState); break;
		}
		if (currentTask != lastTask)
		{
			lastTask = currentTask;
			lastProgress = simulatedTime;
			if (getenv("VERBOSE")) std::cout << "  " << (int)(simulatedTime - start) << " s: scene " << currentScene << ", " << getTaskTitle() << ", hearts " << player.hearts << std::endl;
		}
		static size_t lastItems = 0;
		if (inventory.size() != lastItems)
		{
			lastItems = inventory.size(); lastProgress = simulatedTime;
			if (getenv("VERBOSE")) std::cout << "  " << (int)(simulatedTime - start) << " s: " << lastItems << " items" << std::endl;
		}
		if (simulatedTime - lastProgress > 600) result.problem = "no progress in task " + std::to_string(currentTask + 1);
		if (result.deaths > 60) result.problem = "too many deaths";
	}
	stopWalking();
	releaseKeys();
	result.won = gameState == WON;
	result.seconds = simulatedTime - start;
	if (getenv("CHAOS")) { std::cout << "disturbed:"; for (long d : disturbances) std::cout << " " << d; std::cout << std::endl; }
	return result;
}

Result playRecipe(int camper, int lastIngredient, unsigned seed)
{
	Result result;
	randomNumbers.seed(seed);
	pilotRandom.seed(seed);
	step();
	check(click(camper == GWEN ? "Gwen (normal)" : "Duncan (hard)") && click("Scene 2: Chef's kitchen"), "no scene button");
	waitForLoading();
	tap(GLFW_KEY_ENTER);
	mapOfScene = 0;
	glm::vec3 place = placeOf(ITEMS[lastIngredient].name);
	step(); step();
	makeMap();
	glm::ivec2 cell = getStandingCell(place, 1.6f);
	player.node->position = centerOf(cell);
	// Chef has run after the player, so he is somewhere in the house
	Node* chef = enemies->find("Chef");
	for (int i = 0; i < 200; i++) { glm::vec3 c = centerOf(getStandingCell(placeOf(ITEMS[FIRST_INGREDIENT + pilotRandom() % 10].name), 1.6f)); if (glm::distance(c, player.node->position) > 4) { chef->position = c; enemies->find("Chef_NextPlace")->position = c; break; } }
	gameTime = seed % 60;
	for (int item = FIRST_INGREDIENT; item <= LAST_INGREDIENT; item++) if (item != lastIngredient) { scene->find(ITEMS[item].name)->visible = false; addItem(item); }
	taskWasChanged = playerWasMoved = true;
	step(); tap(GLFW_KEY_E);
	check(currentTask == TASK_RECIPE, std::string("the last ingredient was not taken: ") + ITEMS[lastIngredient].name);

	double start = simulatedTime;
	while (gameState != WON && result.problem.empty())
	{
		if (gameState == PLAYING) { step(frameTime); if (gameState == PLAYING) playKitchen(seed); }
		else if (gameState == LOST) { result.deaths++; stopWalking(); step(); check(click("Try again from the last checkpoint"), "no Try again button"); waitForLoading(); mapOfScene = 0; }
		else result.problem = "unexpected state " + std::to_string(gameState);
		if (simulatedTime - start > 200)
		{
			glm::vec3 p = player.node->position, c = enemies->find("Chef")->position;
			result.problem = "no end after 200 s, player " + std::to_string(p.x) + " " + std::to_string(p.y) + " " + std::to_string(p.z) + ", Chef " + std::to_string(c.x) + " " + std::to_string(c.z) + ", placed " + std::to_string(placedIngredients) + ", held " + std::to_string(heldItem) + ", message " + messageText;
		}
	}
	stopWalking();
	releaseKeys();
	result.won = gameState == WON;
	result.seconds = simulatedTime - start;
	return result;
}
