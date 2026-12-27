// One test for each rule of the assignment that can be measured. usage: bot rules <name> [seed]
#include "play.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include "Enemies/barrels.hpp"
#include "Enemies/chef.hpp"
#include "Items/inventory.hpp"
#include "Items/pickups.hpp"
#include "Physics/physics.hpp"
#include "Player/followCamera.hpp"
#include "Player/player.hpp"
#include "Tasks/tasks.hpp"
#include "Physics/octree.hpp"
#include "world.hpp"

// ---------- helpers

static const char* CAMPERS[] = { "Gwen (normal)", "Duncan (hard, everything is 20% faster)" };
static const char* SCENES[] = { "", "Scene 1: Camp Wawanakwa", "Scene 2: Chef's kitchen" };

static void toMenu()
{
	releaseKeys();
	for (int b = 0; b < 3; b++) mouseButton(b, false);
	step();
	for (int i = 0; i < 400 && gameState == LOADING; i++) step();
	if (gameState == STORY) tap(GLFW_KEY_ENTER);
	if (gameState == INVENTORY) tap(GLFW_KEY_ESCAPE);
	if (gameState == PLAYING) tap(GLFW_KEY_ESCAPE);
	if (gameState == PAUSED) { step(); click("Main menu"); }
	if (gameState == LOST || gameState == WON) { step(); click("Main menu (Enter)"); }
	step(); step();
	check(gameState == MENU, "no way to the menu from state " + std::to_string(gameState));
}

static void waitForScene() { for (int i = 0; i < 400 && gameState == LOADING; i++) step(); }

static void startScene(int sceneNumber, int camper = GWEN)
{
	toMenu();
	check(click(CAMPERS[camper]), "no camper button");
	check(click(SCENES[sceneNumber]), "no scene button");
	check(gameState == LOADING, "no loading screen after the button");
	waitForScene();
	check(gameState == STORY && currentScene == sceneNumber && character == camper, "the wrong scene was loaded");
	tap(GLFW_KEY_ENTER);
	check(gameState == PLAYING, "the game does not start after the story");
}

static glm::vec3 onGround(float x, float z) { return glm::vec3(x, getGroundHeight(x, z) + 0.001f, z); }

static void place(glm::vec3 p, float turn = 180)
{
	playerWasMoved = true;
	player.node->position = p;
	player.velocity = glm::vec3(0);
	player.onGround = true;
	player.canJumpAgain = true;
	player.invulnerableTime = 0;
	player.node->rotation = glm::vec3(0, turn, 0);
	resetCamera(turn);
}

static void placeLookingAt(glm::vec3 p, glm::vec3 goal) { place(p, glm::degrees(std::atan2(goal.x - p.x, goal.z - p.z))); }

static void near(float value, float expected, float tolerance, const std::string& what)
{
	if (std::abs(value - expected) > tolerance) check(false, what + ": " + std::to_string(value) + " instead of " + std::to_string(expected));
}

static void hideEnemies() { for (auto& e : enemies->children) if (e->name.compare(0, 6, "Barrel") == 0) e->visible = false; barrelTimer = 1e6f; }
static float ground(glm::vec3 p) { return p.y - getGroundHeight(p.x, p.z); }

static long getMemory()		// in KB
{
	std::ifstream file("/proc/self/statm");
	long all = 0, used = 0;
	file >> all >> used;
	return used * 4;
}

// Everything that must be the same after saving and loading
static void describeNode(std::ostream& out, const Node& node)
{
	out << node.name << " " << node.visible;
	for (const glm::vec3& v : { node.position, node.rotation, node.scale }) out << " " << v.x << " " << v.y << " " << v.z;
	out << "\n";
	for (auto& child : node.children) describeNode(out, *child);
}

std::string snapshot()
{
	std::ostringstream out;
	out << std::setprecision(9);
	out << currentScene << " " << character << " " << currentTask << " " << doorOpen << " " << placedIngredients << " time " << (float)gameTime << " " << barrelTimer << " " << chefWaitTime
		<< "\nmarshmallows " << marshmallows << " " << allMarshmallows << " hearts " << player.hearts << " " << player.invulnerableTime << " " << player.hasIdol << " " << player.onGround << " " << player.canJumpAgain << "\nrecipe";
	for (int r : recipe) out << " " << r;
	out << "\ninventory";
	for (int i : inventory) out << " " << i;
	out << " held " << heldItem << "\n";
	for (const glm::vec3& v : { player.velocity, player.safePosition, camera.position, camera.viewDirection, camera.up, camera.right }) out << v.x << " " << v.y << " " << v.z << "\n";
	describeNode(out, *scene);
	return out.str();
}

std::string firstDifference(const std::string& a, const std::string& b)
{
	std::istringstream x(a), y(b);
	std::string lineA, lineB;
	while (true)
	{
		bool moreA = (bool)std::getline(x, lineA), moreB = (bool)std::getline(y, lineB);
		if (!moreA && !moreB) return "";
		if (moreA != moreB || lineA != lineB) return "\"" + lineA + "\" / \"" + lineB + "\"";
	}
}

// ---------- R25, R26, R45, R46: modern OpenGL only

static void testContext()
{
	check(contextProfile & GL_CONTEXT_CORE_PROFILE_BIT, "not a core profile");
	check(contextFlags & GL_CONTEXT_FLAG_FORWARD_COMPATIBLE_BIT, "not forward compatible");
}

// ---------- R56: no high poly models

static void testModels()
{
	for (int s : { CAMP, KITCHEN })
	{
		startScene(s);
		std::map<std::string, std::pair<int, int>> models;		// file -> triangles, how often
		std::function<void(const Node&)> count = [&](const Node& n)
		{
			if (n.model != nullptr && n.model->mesh != nullptr) { auto& m = models[n.model->file]; m.first = n.model->mesh->indices.size() / 3; m.second++; }
			if (n.model != nullptr) check(n.model->mesh != nullptr, "no mesh: " + n.model->file);
			for (auto& c : n.children) count(*c);
		};
		count(*scene);
		long all = 0; int largest = 0; std::string name;
		for (auto& m : models)
		{
			all += (long)m.second.first * m.second.second;
			if (m.second.first > largest) { largest = m.second.first; name = m.first; }
		}
		std::cout << "scene " << s << ": " << models.size() << " models, " << all << " triangles in the whole scene, largest model " << name << " with " << largest << std::endl;
		check(all < 200000, "too many triangles");
	}
}

// ---------- R62, R63, R64, R96: walking, turning, jumping, gravity

static void testMovement()
{
	startScene(CAMP);
	for (int camper : { GWEN, DUNCAN })
	{
		if (camper == DUNCAN) startScene(CAMP, DUNCAN);
		for (double fps : { 10.0, 20.0, 30.0, 60.0, 144.0, 240.0, 1000.0 })
		{
			int n = (int)fps;
			struct { std::vector<int> keys; glm::vec3 way; float speed; } cases[] = {
				{ { GLFW_KEY_W }, glm::vec3(0, 0, -1), 4.5f }, { { GLFW_KEY_S }, glm::vec3(0, 0, 1), 4.5f }, { { GLFW_KEY_A }, glm::vec3(-1, 0, 0), 4.5f }, { { GLFW_KEY_D }, glm::vec3(1, 0, 0), 4.5f },
				{ { GLFW_KEY_W, GLFW_KEY_D }, glm::vec3(0.7071f, 0, -0.7071f), 4.5f }, { { GLFW_KEY_W, GLFW_KEY_LEFT_SHIFT }, glm::vec3(0, 0, -1), 6.75f }, { { GLFW_KEY_S, GLFW_KEY_A, GLFW_KEY_LEFT_SHIFT }, glm::vec3(-0.7071f, 0, 0.7071f), 6.75f },
				{ { GLFW_KEY_W, GLFW_KEY_S }, glm::vec3(0), 0 }, { { GLFW_KEY_A, GLFW_KEY_D }, glm::vec3(0), 0 }, { { GLFW_KEY_W, GLFW_KEY_A, GLFW_KEY_S, GLFW_KEY_D }, glm::vec3(0), 0 },
				{ { GLFW_KEY_W, GLFW_KEY_A, GLFW_KEY_D }, glm::vec3(0, 0, -1), 4.5f }, { { GLFW_KEY_LEFT_SHIFT }, glm::vec3(0), 0 } };
			for (auto& c : cases)
			{
				hideEnemies();
				place(onGround(0, 28));
				glm::vec3 start = player.node->position;
				for (int k : c.keys) key(k, true);
				for (int i = 0; i < n; i++) { step(1 / fps); check(ground(player.node->position) < 0.05f, "walks above the ground"); }
				glm::vec3 moved = player.node->position - start;
				near(moved.x, c.way.x * c.speed, 0.1f, "way on Ox at " + std::to_string(n) + " FPS");
				near(moved.z, c.way.z * c.speed, 0.1f, "way on Oz at " + std::to_string(n) + " FPS");
				check(player.node->rotation.x == 0 && player.node->rotation.z == 0, "the player turns around a wrong axis");
				if (c.speed > 0) near(std::remainder(player.node->rotation.y - glm::degrees(std::atan2(c.way.x, c.way.z)), 360.0f), 0, 1, "the player looks in the direction of the walk");
				releaseKeys();
				step(1 / fps);
			}

			// One jump, then a double jump, then Space again and again: always back on the ground
			for (int jumps : { 1, 2, 30 })
			{
				place(onGround(0, 22));
				float start = player.node->position.y, highest = 0;
				double time = 0;
				int pressed = 0;
				for (int i = 0; i < 4 * n; i++)
				{
					bool press = pressed < jumps && (pressed == 0 || (jumps == 2 ? player.velocity.y < 0.5f && pressed == 1 : i % 2 == 0));
					if (press) { key(GLFW_KEY_SPACE, true); pressed++; }
					step(1 / fps);
					if (press) key(GLFW_KEY_SPACE, false);
					time += 1 / fps;
					highest = std::max(highest, player.node->position.y - start);
					if (player.onGround && i > 2 && jumps < 30) break;
				}
				if (jumps == 1) { near(highest, 2.5f, 0.12f, "height of a jump at " + std::to_string(n) + " FPS"); near(time, 1.0f, 0.06f + 1.5f / n, "time of a jump at " + std::to_string(n) + " FPS"); }
				if (jumps == 2) near(highest, 4.1f, n < 25 ? 0.6f : 0.25f, "height of a double jump at " + std::to_string(n) + " FPS");
				check(highest < 4.3f, "the player flies: " + std::to_string(highest));
				for (int i = 0; i < 2 * n && !player.onGround; i++) step(1 / fps);
				check(player.onGround, "the player does not come down");
			}
		}
	}
}

// ---------- R65: rotation of the camera

static float yaw() { return glm::degrees(std::atan2(camera.viewDirection.x, camera.viewDirection.z)); }
static float pitch() { return glm::degrees(std::asin(glm::clamp(camera.viewDirection.y, -1.0f, 1.0f))); }

static void testCamera()
{
	startScene(CAMP);
	for (double fps : { 20.0, 60.0, 240.0 })
	{
		hideEnemies();
		place(onGround(0, 22));
		step(1 / fps);
		float before = yaw();
		key(GLFW_KEY_LEFT, true); for (int i = 0; i < fps; i++) step(1 / fps); key(GLFW_KEY_LEFT, false);
		near(std::remainder(yaw() - before, 360.0f), 110, 2, "left arrow, one second");
		key(GLFW_KEY_RIGHT, true); for (int i = 0; i < fps; i++) step(1 / fps); key(GLFW_KEY_RIGHT, false);
		near(std::remainder(yaw() - before, 360.0f), 0, 2, "right arrow, one second");
		key(GLFW_KEY_UP, true); for (int i = 0; i < 3 * fps; i++) step(1 / fps); key(GLFW_KEY_UP, false);
		near(pitch(), 25, 1, "highest angle");
		key(GLFW_KEY_DOWN, true); for (int i = 0; i < 3 * fps; i++) step(1 / fps); key(GLFW_KEY_DOWN, false);
		near(pitch(), -60, 1, "lowest angle");
		near(glm::length(camera.viewDirection), 1, 0.001f, "length of the view direction");
		near(glm::dot(camera.viewDirection, camera.up), 0, 0.001f, "up is perpendicular");
		near(camera.right.y, 0, 0.001f, "the horizon is straight");
	}
	// The mouse turns the camera only while its right button is pressed
	place(onGround(0, 22)); mouse(600, 400); step(); step();
	float before = yaw();
	mouse(700, 400); step();
	near(yaw(), before, 0.001f, "mouse without its button");
	mouseButton(GLFW_MOUSE_BUTTON_RIGHT, true); step(); mouse(800, 400); step();
	near(std::abs(std::remainder(yaw() - before, 360.0f)), 25, 0.5f, "mouse with its button, 100 pixels");
	mouse(-100000, 50000); step(); mouse(1e9, -1e9); step(); mouse(0, 0); step();
	mouseButton(GLFW_MOUSE_BUTTON_RIGHT, false); step();
	near(glm::length(camera.viewDirection), 1, 0.001f, "length of the view direction after wild moves");

	// A long time of turning must not bend the camera
	key(GLFW_KEY_LEFT, true); key(GLFW_KEY_UP, true);
	for (int i = 0; i < 20000; i++) { if (i % 200 == 0) { key(GLFW_KEY_UP, i % 400 == 0); key(GLFW_KEY_DOWN, i % 400 != 0); } step(0.05); hideEnemies(); player.hearts = 3; }
	releaseKeys(); step();
	near(glm::length(camera.viewDirection), 1, 0.01f, "length of the view direction after a long time");
	near(camera.right.y, 0, 0.01f, "the horizon is straight after a long time");
	near(glm::length(camera.up), 1, 0.01f, "length of up after a long time");
}

// ---------- R66, R99: the item in the hand

static void testHand()
{
	for (int s : { CAMP, KITCHEN })
	{
		startScene(s);
		for (int item = RED_FLAG; item <= CARROT; item++)
		{
			addItem(item);
			for (int i = 0; i < 40 && gameState != PLAYING; i++) step();
			place(s == CAMP ? onGround(0, 22) : glm::vec3(0, 0, 5));
			Node* hand = player.node->find("HeldItem");
			check(heldItem == item && hand->visible && hand->model->file == ITEMS[item].file, std::string("not in the hand: ") + ITEMS[item].name);
			step();
			glm::mat4 inPlayer = glm::inverse(player.node->getWorldMatrix());
			glm::vec3 held = glm::vec3(inPlayer * hand->getWorldMatrix()[3]);
			int keys[] = { GLFW_KEY_W, GLFW_KEY_D, GLFW_KEY_S, GLFW_KEY_A };
			glm::vec3 start = hand->getWorldPosition();
			float farthest = 0;
			for (int i = 0; i < 160; i++)
			{
				if (i % 40 == 0) { releaseKeys(); key(keys[i / 40], true); }
				if (i % 70 == 10) key(GLFW_KEY_SPACE, true);
				if (i % 70 == 12) key(GLFW_KEY_SPACE, false);
				hideEnemies(); player.hearts = 3;
				step();
				glm::vec3 now = glm::vec3(glm::inverse(player.node->getWorldMatrix()) * hand->getWorldMatrix()[3]);
				if (glm::distance(now, held) > 0.02f) check(false, std::string("the item leaves the hand: ") + ITEMS[item].name);
				farthest = std::max(farthest, glm::distance(hand->getWorldPosition(), start));
			}
			check(farthest > 1.5f, "the item does not move with the player");
			releaseKeys();
			removeItem(item);
			step();
			check(!hand->visible && heldItem == NO_ITEM, "the hand is not empty");
		}
	}
}

// ---------- R69: the numbers of the info window

static void testInfo()
{
	for (int s : { CAMP, KITCHEN })
	{
		startScene(s);
		for (int i = 0; i < 5; i++)
		{
			resetCamera(72.0f * i);
			drawing = true; step(); step(); drawing = false;
			check(renderedObjects == sceneDraws, "rendered objects: " + std::to_string(renderedObjects) + ", drawn: " + std::to_string(sceneDraws));
			check(renderedObjects > 40, "too few objects");
		}
		std::cout << "scene " << s << ": " << renderedObjects << " rendered objects" << std::endl;
	}
}

// ---------- R76 to R82, R93, R95, R103 to R106: tasks one by one, only from near

static int wrongItem() { for (int i = TOMATO; i <= CARROT; i++) if (hasItem(i) && i != recipe[placedIngredients]) return i; return NO_ITEM; }

static void useWithMouse(int item)
{
	step();
	check(click("Inventory (I)"), "no inventory button");
	check(gameState == INVENTORY, "the button does not open the inventory");
	step(); step();
	check(click(std::string("##") + ITEMS[item].name), "the item is not in the inventory window");
	step();
	check(click("Use"), "no Use button");
	step();
}

static void tryFlag(int task, const char* name)
{
	glm::vec3 flag = scene->find(name)->getWorldPosition();
	for (float angle = 0; angle < 360; angle += 45)
		for (float distance : { 12.0f, 5.0f, 2.0f, 1.3f })
		{
			glm::vec3 p = flag + glm::vec3(std::cos(glm::radians(angle)), 0, std::sin(glm::radians(angle))) * distance;
			p.y = std::max(getGroundHeight(p.x, p.z), 0.0f) + 3.0f * (task == TASK_BLUE_FLAG);
			if (!isFreePlace(p) || glm::length(glm::vec2(p.x, p.z)) > 67) continue;
			hideEnemies(); player.hearts = 3; heldItem = NO_ITEM;
			place(p); step(0.001);
			key(GLFW_KEY_E, true); step(0.001); key(GLFW_KEY_E, false); step(0.001);
			check(currentTask == task && scene->find(name)->visible && !hasItem(task), std::string(name) + " was taken from too far away: " + std::to_string(distance));
		}
	glm::vec3 p = flag + glm::vec3(1.0f, 0, 0.6f); p.y = std::max(getGroundHeight(p.x, p.z), 0.2f) + 0.001f;
	std::string oldText = getTaskText(), oldTitle = getTaskTitle();
	messageTime = 0;
	place(p); step(0.001);
	check(currentTask == task + 1 && hasItem(task) && heldItem == task && !scene->find(name)->visible, std::string(name) + " was not taken");
	check(getTaskText() != oldText && getTaskTitle() != oldTitle && messageTime > 1, "the next task is not shown");
}

static void testTasks()
{
	for (int camper : { GWEN, DUNCAN })
	{
		startScene(CAMP, camper);
		check(currentTask == TASK_RED_FLAG && inventory.empty() && player.hearts == 3, "wrong start");
		check(!scene->find("Key")->visible, "the key is visible too early");

		// The flags of the later tasks do nothing now
		for (const char* later : { "Golden flag", "Blue flag" })
		{
			glm::vec3 p = scene->find(later)->getWorldPosition() + glm::vec3(0.9f, 0, 0.4f); p.y = std::max(getGroundHeight(p.x, p.z), 0.2f) + 0.001f;
			place(p); hideEnemies();
			for (int i = 0; i < 30; i++) { step(); if (i == 10) key(GLFW_KEY_E, true); } key(GLFW_KEY_E, false);
			check(currentTask == TASK_RED_FLAG && scene->find(later)->visible && inventory.empty(), std::string("taken in the wrong task: ") + later);
		}
		tryFlag(TASK_RED_FLAG, "Red flag");
		tryFlag(TASK_BLUE_FLAG, "Blue flag");
		tryFlag(TASK_GOLDEN_FLAG, "Golden flag");

		// The key
		check(scene->find("Key")->visible, "the key does not appear");
		glm::vec3 keyPlace = scene->find("Key")->getWorldPosition(), doorPlace = scene->find("Door")->getWorldPosition();
		place(onGround(doorPlace.x + 0.6f, doorPlace.z + 1.6f)); step(); tap(GLFW_KEY_E);
		check(!doorOpen && currentTask == TASK_CABIN, "the door opens without the key");
		for (float angle = 0; angle < 360; angle += 30)
			for (float distance : { 15.0f, 4.0f, 1.95f })
			{
				glm::vec3 p = onGround(keyPlace.x + distance * std::cos(glm::radians(angle)), keyPlace.z + distance * std::sin(glm::radians(angle)));
				if (!isFreePlace(p)) continue;
				place(p); step(0.001); tap(GLFW_KEY_E);
				check(!hasItem(KEY), "the key was taken from too far away");
			}
		place(onGround(keyPlace.x + 1.2f, keyPlace.z)); step(0.001); check(!getHint().empty(), "no hint at the key"); tap(GLFW_KEY_E);
		check(hasItem(KEY) && heldItem == KEY && !scene->find("Key")->visible, "the key was not taken");
		tap(GLFW_KEY_E);
		check(std::count(inventory.begin(), inventory.end(), (int)KEY) == 1, "the key was taken twice");

		// The key works only at the door
		for (float distance : { 20.0f, 6.0f, 2.8f })
		{
			place(onGround(doorPlace.x, doorPlace.z + distance)); step(0.001); tap(GLFW_KEY_E);
			check(!doorOpen, "the door opens from too far away");
			useWithMouse(KEY);
			check(!doorOpen && hasItem(KEY) && gameState == PLAYING && messageTime > 0, "the key works from too far away");
		}
		// A flag does not open the door
		place(onGround(doorPlace.x + 0.6f, doorPlace.z + 1.6f)); step(0.001);
		useWithMouse(RED_FLAG); check(!doorOpen && hasItem(RED_FLAG), "a flag opens the door");
		float closed = scene->find("Door")->rotation.y;
		if (camper == GWEN) useWithMouse(KEY); else { holdItem(KEY); step(0.001); tap(GLFW_KEY_E); }
		check(doorOpen && !hasItem(KEY), "the key does not open the door");
		step(0.2);
		check(std::abs(scene->find("Door")->rotation.y - closed) > 5, "the door does not move");

		// The end of the first scene starts to load the second one
		player.hearts = 1.5f; int before = marshmallows;
		int frame = 0, loading = 0; float progress = 0;
		while (gameState != STORY && frame++ < 2000) { step(); if (gameState == LOADING) { loading++; check(getLoadingProgress() >= progress || loading < 3, "the progress goes back"); progress = loading < 3 ? 0 : getLoadingProgress(); } }
		check(loading > 20 && currentScene == KITCHEN && gameState == STORY, "the second scene was not loaded: " + std::to_string(loading));
		check(player.hearts == 2 && marshmallows == before && inventory.size() == 3, "hearts or items were lost between the scenes");
		tap(GLFW_KEY_ENTER);
		check(currentTask == TASK_INGREDIENTS, "wrong task in the kitchen");

		// The ingredients, each one only from near
		for (int item = TOMATO; item <= CARROT; item++)
		{
			glm::vec3 there = scene->find(ITEMS[item].name)->getWorldPosition();
			glm::vec3 nearPlace(1000);
			for (float x = -11.4f; x <= 11.4f; x += 0.3f) for (float z = -8.4f; z <= 8.4f; z += 0.3f)
			{
				glm::vec3 p(x, 0.001f, z);
				if (!isFreePlace(p)) continue;
				float distance = glm::length(glm::vec2(x - there.x, z - there.z));
				if (distance < 1.85f) nearPlace = p;
				if (distance > 1.95f && distance < 2.6f)
				{
					place(p); player.hearts = 3; step(0.001); key(GLFW_KEY_E, true); step(0.001); key(GLFW_KEY_E, false); step(0.001);
					check(!hasItem(item), std::string("taken from too far away: ") + ITEMS[item].name);
				}
			}
			check(nearPlace.x < 900, std::string("cannot be reached: ") + ITEMS[item].name);
			check(currentTask == TASK_INGREDIENTS && getTaskText().find("Found: " + std::to_string(item - TOMATO) + " of 5") != std::string::npos, "wrong count: " + getTaskText());
			place(nearPlace); player.hearts = 3; step(0.001); tap(GLFW_KEY_E);
			check(hasItem(item) && !scene->find(ITEMS[item].name)->visible, std::string("not taken: ") + ITEMS[item].name);
		}
		check(currentTask == TASK_RECIPE && inventory.size() == 8, "the recipe is not the next task");

		// The recipe: from too far away, in the wrong order, then in the right one
		place(glm::vec3(0, 0.001f, 4)); player.hearts = 3; holdItem(recipe[0]); step(0.001); tap(GLFW_KEY_E);
		check(placedIngredients == 0 && hasItem(recipe[0]), "the table works from too far away");
		useWithMouse(recipe[0]); check(placedIngredients == 0 && hasItem(recipe[0]), "the inventory works from too far away");
		place(glm::vec3(0, 0.001f, 0.6f)); step(0.001);
		useWithMouse(GOLDEN_FLAG); check(placedIngredients == 0 && hasItem(GOLDEN_FLAG), "a flag is an ingredient");
		for (int right = 0; right < 5; right++)
		{
			// put some right ones, then a wrong one: all of them come back
			for (int i = 0; i < right; i++) { holdItem(recipe[placedIngredients]); tap(GLFW_KEY_E); }
			check(placedIngredients == right, "a right ingredient was refused");
			int wrong = wrongItem();
			if (wrong == NO_ITEM) break;
			for (int i = 0; i < right; i++) check(scene->find(ITEMS[recipe[i]].name)->visible && !hasItem(recipe[i]), "not on the table");
			useWithMouse(wrong);
			check(placedIngredients == 0 && inventory.size() == 8, "a wrong ingredient does not send all back");
		}
		check(currentTask == TASK_RECIPE && gameState == PLAYING, "the recipe ended too early");
		tap(GLFW_KEY_E); if (placedIngredients == 4) { holdItem(recipe[4]); tap(GLFW_KEY_E); }
		check(gameState == WON && currentTask == TASKS_DONE, "the game is not won: placed " + std::to_string(placedIngredients));
		for (int k : { GLFW_KEY_E, GLFW_KEY_I, GLFW_KEY_ESCAPE, GLFW_KEY_F5, GLFW_KEY_F9, GLFW_KEY_SPACE, GLFW_KEY_W }) { tap(k); check(gameState == WON, "a key leaves the winning screen"); }
		tap(GLFW_KEY_ENTER);
		check(gameState == MENU, "Enter does not go back to the menu");
	}
}

// ---------- R88: Chef finds the player everywhere

static void testChef(unsigned seed)
{
	std::mt19937 random(seed);
	std::uniform_real_distribution<float> part(0, 1);
	startScene(KITCHEN, seed % 2);
	std::vector<glm::vec3> places;
	for (float x = -11.5f; x <= 11.5f; x += 0.5f) for (float z = -8.5f; z <= 8.5f; z += 0.5f) if (isFreePlace(glm::vec3(x, 0.01f, z))) places.push_back(glm::vec3(x, 0.01f, z));
	for (int i = 0; i < 150; i++) { glm::vec3 p(part(random) * 22.8f - 11.4f, 0.01f, part(random) * 16.8f - 8.4f); if (isFreePlace(p)) places.push_back(p); }
	std::shuffle(places.begin(), places.end(), random);
	Node* chef = enemies->find("Chef");
	double longest = 0; int reached = 0;
	for (glm::vec3 p : places)
	{
		// Not into Chef himself
		if (glm::distance(p, chef->position) < 1.5f) continue;
		place(p); player.hearts = 3; chefWaitTime = 0;
		double time = 0;
		while (time < 40 && player.hearts == 3)
		{
			player.node->position = p; player.velocity = glm::vec3(0); playerWasMoved = true;
			step(1 / 30.0); time += 1 / 30.0;
			check(std::abs(chef->position.x) < 11.7f && std::abs(chef->position.z) < 8.7f && chef->position.y == 0, "Chef left the kitchen");
			if (overlapAt(chef->position) > 0.12f) check(false, "Chef walks through furniture at " + std::to_string(chef->position.x) + " " + std::to_string(chef->position.z));
		}
		if (player.hearts == 3) check(false, "Chef does not reach " + std::to_string(p.x) + " " + std::to_string(p.z) + ", he is at " + std::to_string(chef->position.x) + " " + std::to_string(chef->position.z));
		else { reached++; near(player.hearts, 2.5f, 0.001f, "damage of the ladle"); }
		longest = std::max(longest, time);
	}
	std::cout << "Chef reached " << reached << " of " << places.size() << " places, longest way " << longest << " s" << std::endl;
}

// ---------- R97: every obstacle from every side

static void testWalls(int sceneNumber, unsigned seed)
{
	std::mt19937 random(seed);
	startScene(sceneNumber);
	std::vector<Box> all;
	std::function<void(const Node&)> visit = [&](const Node& n)
	{
		std::vector<Triangle> triangles;
		if (n.visible && n.solid != WALK_THROUGH && n.name != "Ceiling") addTriangles(n, { glm::vec3(-10000), glm::vec3(10000) }, triangles);
		if (!triangles.empty())
		{
			Box box = triangles[0].box;
			for (const Triangle& t : triangles) { box.min = glm::min(box.min, t.box.min); box.max = glm::max(box.max, t.box.max); }
			all.push_back(box);
		}
		for (auto& c : n.children) visit(*c);
	};
	for (Node* group : { environment, enemies }) visit(*group);

	int pushes = 0;
	for (const Box& o : all)
	{
		glm::vec3 center = (o.min + o.max) * 0.5f, half = (o.max - o.min) * 0.5f;
		for (int side = 0; side < 12; side++)
		{
			float angle = glm::radians(30.0f * side + random() % 20);
			glm::vec3 way(std::cos(angle), 0, std::sin(angle));
			float edge = std::min(std::abs(way.x) > 0.01f ? (half.x + 0.42f) / std::abs(way.x) : 1e9f, std::abs(way.z) > 0.01f ? (half.z + 0.42f) / std::abs(way.z) : 1e9f);
			glm::vec3 p = center + way * (edge + 0.3f);
			p = onGround(p.x, p.z);
			if (sceneNumber == CAMP && p.y < -0.55f) p.y = surfaceAt(glm::vec3(p.x, 0.5f, p.z), 0) + 0.001f;		// from the dock and the platforms
			if (p.y < -0.55f || glm::length(glm::vec2(p.x, p.z)) > 67.5f || !isFreePlace(p) || (sceneNumber == KITCHEN && (std::abs(p.x) > 11.5f || std::abs(p.z) > 8.5f))) continue;
			hideEnemies(); player.hearts = 3; player.hasIdol = false;
			placeLookingAt(p, center);
			double fps = side % 3 == 0 ? 12 : side % 3 == 1 ? 60 : 200;
			key(GLFW_KEY_W, true);
			if (side % 2 == 0) key(GLFW_KEY_LEFT_SHIFT, true);
			for (int i = 0; i < fps * 0.8 && gameState == PLAYING; i++)
			{
				if (side % 4 == 3 && i % 5 == 0) key(GLFW_KEY_SPACE, true);
				step(1 / fps);
				key(GLFW_KEY_SPACE, false);
				player.hearts = 3;
			}
			releaseKeys();
			pushes++;
		}
	}
	std::cout << "scene " << sceneNumber << ": " << all.size() << " solid objects, pushed " << pushes << " times; feet on a surface " << onSurface << ", at an edge " << onFoot << ", held " << wedged << std::endl;
	check(pushes > (sceneNumber == CAMP ? 2000 : 150), "too few pushes");
}

// ---------- R97, R111: the octree and the exact triangles, compared with a second method

static bool isSame(const Triangle& a, const Triangle& b) { return a.a == b.a && a.b == b.b && a.c == b.c; }

// The octree must find exactly the triangles that a look at all of them finds
static void testOctree(unsigned seed, int boxes)
{
	std::mt19937 random(seed);
	std::uniform_real_distribution<float> part(0, 1);
	startScene(seed % 4 == 0 ? KITCHEN : CAMP);
	const std::vector<Triangle>& all = allTriangles();
	Octree octree({ glm::vec3(-256), glm::vec3(256) }, all);
	long found = 0;
	for (int i = 0; i < boxes; i++)
	{
		// Mostly around an object, sometimes anywhere, small and large
		const Triangle& t = all[random() % all.size()];
		glm::vec3 center = i % 5 == 0 ? glm::vec3(part(random) - 0.5f, part(random) * 0.1f, part(random) - 0.5f) * 280.0f : t.a + (glm::vec3(part(random), part(random), part(random)) - 0.5f) * 3.0f;
		glm::vec3 half = glm::vec3(part(random), part(random), part(random)) * (i % 50 == 0 ? 20.0f : 1.5f);
		Box box = { center - half, center + half };
		std::vector<Triangle> result;
		octree.find(box, result);
		std::vector<const Triangle*> expected;
		for (const Triangle& other : all) if (overlaps(other.box, box)) expected.push_back(&other);
		for (const Triangle* e : expected) if (std::none_of(result.begin(), result.end(), [&](const Triangle& r) { return isSame(r, *e); })) check(false, "the octree misses a triangle");
		for (const Triangle& r : result) if (!overlaps(r.box, box)) check(false, "the octree finds a triangle from somewhere else");
		found += expected.size();
	}
	// The octree of the game itself, through the function that uses it
	for (int i = 0; i < boxes; i++)
	{
		const Triangle& t = all[random() % all.size()];
		glm::vec3 p = t.a + (glm::vec3(part(random), part(random), part(random)) - 0.5f) * 3.0f - glm::vec3(0, 1, 0);
		near(getOverlap(p), overlapAt(p), 0.0005f, "how deep a body is inside an obstacle");
		glm::vec3 point = t.a + (glm::vec3(part(random), part(random), part(random)) - 0.5f) * 3.0f;
		near(glm::distance(point, getClosestPoint(t, point)), distanceTo(t, point), 0.0005f, "distance to a triangle");
	}
	std::cout << boxes << " boxes in scene " << currentScene << " with " << all.size() << " triangles, " << found << " found" << std::endl;
}

// Random walks and jumps from the top of every object and from everywhere on the ground: the feet must always be on a surface, checkWorld looks at that
static void testFeet(unsigned seed, int walks)
{
	std::mt19937 random(seed);
	std::uniform_real_distribution<float> part(0, 1);
	int sceneNumber = seed % 3 == 0 ? KITCHEN : CAMP;
	startScene(sceneNumber, seed % 2);
	int started = 0;
	for (int i = 0; i < walks; i++)
	{
		const Triangle& t = allTriangles()[random() % allTriangles().size()];
		glm::vec3 p = (t.a + t.b + t.c) / 3.0f;
		if (i % 4 == 0) p = glm::vec3(part(random) * 120 - 60, 0, part(random) * 100 - 60) * (sceneNumber == CAMP ? 1.0f : 0.1f);
		p.y = surfaceAt(glm::vec3(p.x, p.y, p.z), 0.05f) + 0.002f;
		if (!isFreePlace(p) || glm::length(glm::vec2(p.x, p.z)) > 67 || p.y < -0.55f) continue;
		started++;
		place(p, part(random) * 360);
		double fps = i % 3 == 0 ? 30 : i % 3 == 1 ? 60 : 144;
		int keys[] = { GLFW_KEY_W, GLFW_KEY_A, GLFW_KEY_S, GLFW_KEY_D, GLFW_KEY_LEFT, GLFW_KEY_RIGHT, GLFW_KEY_LEFT_SHIFT };
		for (int k = 0; k < 2.5 * fps && gameState == PLAYING; k++)
		{
			if (k % 20 == 0) { releaseKeys(); for (int n = 0; n < 3; n++) key(keys[random() % 7], true); if (random() % 3 == 0) key(GLFW_KEY_SPACE, true); }
			hideEnemies(); player.hearts = 3;
			if (sceneNumber == KITCHEN) chefWaitTime = 1;
			step(1 / fps);
		}
		releaseKeys();
	}
	std::cout << "scene " << sceneNumber << ": " << started << " walks; feet on a surface " << onSurface << ", at an edge " << onFoot << ", held " << wedged << std::endl;
}

// Which objects have no box? They must be things that nobody expects to be solid
static void listWalkThrough()
{
	for (int s : { CAMP, KITCHEN })
	{
		startScene(s);
		std::map<std::string, int> names;
		std::function<void(const Node&)> visit = [&](const Node& n) { if (n.model != nullptr && n.solid == WALK_THROUGH) names[n.name + (n.parent ? " (in " + n.parent->name + ")" : "")]++; for (auto& c : n.children) visit(*c); };
		visit(*scene);
		std::cout << "scene " << s << ", not solid:";
		for (auto& n : names) std::cout << "  " << n.first << " x" << n.second;
		std::cout << std::endl;
	}
}

// ---------- R39, R87: barrels, and the same damage rules as in the 2D game

static Node* firstBarrel() { for (auto& e : enemies->children) if (e->name.compare(0, 6, "Barrel") == 0 && e->visible) return e.get(); return nullptr; }

static void testBarrels()
{
	struct { int task; glm::vec3 start, way; float speed; double interval; float length; } tracks[] = {
		{ TASK_RED_FLAG, glm::vec3(-61, 0, 10), glm::vec3(1, 0, 0), 3.75f, 3.0, 43 }, { TASK_BLUE_FLAG, glm::vec3(35, 0, 10), glm::vec3(-1, 0, 0), 4.75f, 2.5, 18 }, { TASK_GOLDEN_FLAG, glm::vec3(0, 0, -60), glm::vec3(0, 0, 1), 5.75f, 2.0, 47 } };
	for (int camper : { GWEN, DUNCAN })
	{
		startScene(CAMP, camper);
		float faster = camper == DUNCAN ? 1.2f : 1.0f;
		for (auto& t : tracks)
		{
			currentTask = t.task; taskWasChanged = true; stopBarrels(); barrelTimer = 2;
			place(onGround(0, 22));
			std::map<Node*, glm::vec3> old, oldTurn;
			std::map<Node*, float> way;
			std::vector<double> starts;
			double time = 0; int rolled = 0;
			while (time < 25)
			{
				player.hearts = 3;
				step(1 / 60.0); time += 1 / 60.0;
				bool started = false;
				for (auto& e : enemies->children)
				{
					if (e->name.compare(0, 6, "Barrel") != 0) continue;
					if (!e->visible) { old.erase(e.get()); continue; }
					if (!old.count(e.get())) started = true;
					else
					{
						// A wheel: the angle is the way divided by the radius
						glm::vec3 d = e->position - old[e.get()]; d.y = 0;
						near(glm::length(d) * 60, t.speed * faster, 0.05f, "speed of a barrel");
						near(std::abs(glm::dot(glm::normalize(d), t.way)), 1, 0.001f, "direction of a barrel");
						float turned = std::remainder(e->rotation.z - oldTurn[e.get()].z, 360.0f);
						near(turned, glm::degrees(glm::length(d) / 0.4f), 0.2f, "a barrel must turn by way / radius");
						near(e->position.y - getGroundHeight(e->position.x, e->position.z), 0.4f, 0.001f, "a barrel must touch the ground");
						rolled++;
					}
					old[e.get()] = e->position; oldTurn[e.get()] = e->rotation;
				}
				if (started) starts.push_back(time);
			}
			check(rolled > 500, "no barrels in task " + std::to_string(t.task + 1));
			near(starts.front(), 2.0f, 0.1f, "first barrel");
			for (size_t i = 1; i < starts.size(); i++) near(starts[i] - starts[i - 1], t.interval * (camper == DUNCAN ? 0.8 : 1), 0.05f, "time between two rows");
		}
		// The next numbers are from the 2D game: a relative speed of 5 or more takes a whole heart, less takes a half
		for (auto& t : tracks)
			for (float running : { 0.0f, 4.5f, 6.75f })
			{
				float expected = t.speed * faster + running >= 5 ? 1.0f : 0.5f;
				bool hit = false;
				for (int attempt = 0; attempt < 12 && !hit; attempt++)
				{
					currentTask = t.task; taskWasChanged = true; stopBarrels(); barrelTimer = 0.01f; player.hearts = 3; player.hasIdol = false;
					place(onGround(0, 22)); step();
					Node* b = firstBarrel();
					if (b == nullptr) continue;
					for (int i = 0; i < 100; i++) { player.node->position = onGround(0, 22); playerWasMoved = true; step(); }
					if (!b->visible) continue;
					glm::vec3 p = b->position + t.way * 2.5f; p = onGround(p.x, p.z);
					if (!isFreePlace(p)) continue;
					placeLookingAt(p, b->position);
					if (running > 0) key(GLFW_KEY_W, true);
					if (running > 5) key(GLFW_KEY_LEFT_SHIFT, true);
					for (int i = 0; i < 60 && player.hearts == 3; i++) step(1 / 120.0);
					releaseKeys();
					if (player.hearts < 3) { hit = true; near(3 - player.hearts, expected, 0.001f, "damage in task " + std::to_string(t.task + 1) + " at speed " + std::to_string(running)); near(player.invulnerableTime, 1.5f, 0.02f, "time without damage"); }
				}
				check(hit, "no barrel hits in task " + std::to_string(t.task + 1));
			}
	}
}

// ---------- spikes, water, idol, hearts, wrecking balls, spinner

static void testTraps()
{
	startScene(CAMP);
	hideEnemies();
	Node* s = nullptr;
	for (auto& e : enemies->children) if (e->name == "Spikes" && e->rotation.y == 0) { s = e.get(); break; }
	glm::vec3 spikes = s->position;
	for (int way = 0; way < 3; way++)		// walk, sprint, fall
	{
		player.hearts = 3; hideEnemies();
		placeLookingAt(onGround(spikes.x, spikes.z + 2.0f), spikes);
		if (way == 2) { player.node->position = spikes + glm::vec3(0, 2.0f, 0); player.onGround = false; } else key(GLFW_KEY_W, true);
		if (way == 1) key(GLFW_KEY_LEFT_SHIFT, true);
		for (int i = 0; i < 120 && player.hearts == 3; i++) step(1 / 120.0);
		releaseKeys();
		near(3 - player.hearts, way == 0 ? 0.5f : 1.0f, 0.001f, "damage of the spikes, way " + std::to_string(way));
		check(player.velocity.y > 3, "no hop out of the spikes");
		float hearts = player.hearts;
		for (int i = 0; i < 80; i++) { player.node->position = spikes; playerWasMoved = true; step(1 / 60.0); }
		near(player.hearts, hearts, 0.001f, "damage during the 1.5 s after a hit");
	}
	// Water: a whole heart, back to the last dry place
	player.hearts = 3; place(glm::vec3(0, 0.201f, 52)); hideEnemies(); step(); step();
	glm::vec3 dry = player.safePosition;
	key(GLFW_KEY_A, true); for (int i = 0; i < 300 && player.hearts == 3; i++) step(); releaseKeys();
	near(player.hearts, 2, 0.001f, "damage of the water");
	check(glm::distance(player.node->position, player.safePosition) < 0.2f && player.node->position.y > -0.1f && glm::distance(dry, player.node->position) < 3, "not back on the dock");
	step(); step(); check(player.hearts == 2, "the water hurts twice");

	// The idol stops one hit, a heart gives one back, never more than three
	for (auto& i : items->children) if (i->name == "idol") { place(onGround(i->position.x, i->position.z)); }
	step(); check(player.hasIdol, "no idol");
	place(glm::vec3(0, 0.201f, 52)); step(); step(); key(GLFW_KEY_A, true); for (int i = 0; i < 300 && player.hasIdol; i++) step(); releaseKeys();
	near(player.hearts, 2, 0.001f, "the idol stops the hit"); check(!player.hasIdol, "the idol works twice");
	int hearts = 0;
	for (auto& i : items->children) if (i->name == "heart") { place(onGround(i->position.x, i->position.z)); step(); hearts++; check(!i->visible, "the heart is still there"); near(player.hearts, 3, 0.001f, "a heart gives one back, at most three"); }
	check(hearts == 3, "three hearts in the camp");

	// Every wrecking ball and the spinner hit somebody who stands in the way
	for (auto& e : enemies->children)
		if (e->name == "WreckingBall" || e->name == "Spinner")
		{
			player.hearts = 3; hideEnemies();
			glm::vec3 p = e->name == "Spinner" ? glm::vec3(e->position.x + 1.6f, 0.201f, e->position.z) : onGround(e->position.x + 0.5f, e->position.z);
			for (int i = 0; i < 600 && player.hearts == 3; i++) { place(p); step(); }
			check(player.hearts < 3, "does not hit: " + e->name);
		}
	// All marshmallows can be reached and are counted once
	int before = marshmallows;
	for (auto& i : items->children) if (i->name == "marshmallow" && i->visible) { glm::vec3 p = i->position - glm::vec3(0, 0.8f, 0); check(isFreePlace(p + glm::vec3(0, 0.05f, 0)), "a marshmallow is inside an obstacle"); player.hearts = 3; hideEnemies(); place(p); step(); check(!i->visible, "a marshmallow was not taken"); }
	check(marshmallows == allMarshmallows && marshmallows >= before + 12, "wrong number of marshmallows");
}

// ---------- R58, R102: sun, moon, lamps

static void testLights()
{
	startScene(CAMP);
	check(pointLights.size() >= 10 && pointLights.size() <= 16, "wrong number of lights in the camp");
	int changes = 0; bool night = isNight; double dark = 0;
	glm::vec3 firstSun = lightPos, firstColor = lightColor;
	float farthest = 0, strongest = 0;
	for (int i = 0; i < 260 * 10; i++)
	{
		place(onGround(0, 22)); hideEnemies(); player.hearts = 3; step(0.1);
		if (isNight != night) { changes++; night = isNight; }
		dark += isNight ? 0.1 : 0;
		farthest = std::max(farthest, glm::distance(lightPos, firstSun)); strongest = std::max(strongest, glm::distance(lightColor, firstColor));
		check((glm::length(spotColor) > 0) == isNight, "the flashlight must work only at night");
		check(lightPos.y > 0, "the light is below the ground");
	}
	std::cout << "260 s: " << changes << " changes of day and night, dark for " << dark << " s" << std::endl;
	check(changes >= 4, "no day and night"); check(farthest > 100 && strongest > 0.2f, "the sun does not move");
	startScene(KITCHEN);
	check(pointLights.size() == 5 && glm::length(spotColor) > 0, "wrong lights in the kitchen");
}

// ---------- R100, R101: saving and loading

static void pressOnce(int k) { key(k, true); step(); key(k, false); }
static std::string readAll(const char* name) { std::ifstream f(name, std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }
static void writeAll(const char* name, const std::string& text) { std::ofstream(name, std::ios::binary) << text; }

static void testDamagedSave(unsigned seed)
{
	std::mt19937 random(seed);
	std::remove("savegame.txt");
	step();
	check(click("Load game"), "no load button"); check(gameState == MENU && messageText.find("no saved game") != std::string::npos, "a missing file is not noticed");
	startScene(CAMP);
	pressOnce(GLFW_KEY_F9); check(gameState == PLAYING && messageText.find("no saved game") != std::string::npos, "a missing file is not noticed in the game");
	step(); pressOnce(GLFW_KEY_F5); step();
	std::string good = readAll("savegame.txt");
	check(good.size() > 1000, "the file is too small");
	for (int i = 0; i < 1500; i++)
	{
		std::string bad = good;
		switch (i % 8)
		{
		case 0: bad.resize(random() % good.size()); break;
		case 1: bad[random() % good.size()] ^= 1 << random() % 7; break;
		case 2: bad.erase(random() % good.size(), 1 + random() % 50); break;
		case 3: bad.insert(random() % good.size(), std::string(1 + random() % 9, "0123456789 -.\ne\"n\0"[random() % 18])); break;
		case 4: { size_t a = random() % good.size(), b = random() % good.size(); if (good[a] == good[b]) continue; std::swap(bad[a], bad[b]); break; }
		case 5: bad = std::string(random() % 100000, (char)random()); break;
		case 6: { size_t line = good.find('\n', random() % (good.size() - 200)); bad.erase(line, good.find('\n', line + 1) - line); break; }
		case 7: bad += good.substr(0, 1 + random() % 300); break;
		}
		if (bad == good) continue;
		writeAll("savegame.txt", bad);
		messageText.clear();
		Node* before = player.node;
		pressOnce(GLFW_KEY_F9);
		check(gameState == PLAYING && player.node == before && !messageText.empty(), "a damaged file was not refused, kind " + std::to_string(i % 8));
		step();
		hideEnemies();
	}
	writeAll("savegame.txt", good);
	pressOnce(GLFW_KEY_F9); check(gameState == LOADING, "the good file is refused"); waitForScene(); check(gameState == PLAYING, "the good file does not load");

	// A file with a right checksum, but written by another version with other objects
	std::string text = good.substr(good.find('\n') + 1);
	size_t place = text.find("Totem"); text.replace(place, 5, "Tower");
	unsigned int sum = 0; for (unsigned char c : text) sum = 31 * sum + c;
	writeAll("savegame.txt", std::to_string(sum) + "\n" + text);
	pressOnce(GLFW_KEY_F9); waitForScene(); step();
	check(gameState == MENU && messageText.find("another version") != std::string::npos, "the file of another version is not refused");
	startScene(KITCHEN); step(); check(gameState == PLAYING && player.hearts == 3, "no new game after a refused file");
	std::remove("savegame.txt");
}

// Saves in one program, loads in the next one
static void testSaveForLater()
{
	startScene(KITCHEN, DUNCAN);
	key(GLFW_KEY_W, true); for (int i = 0; i < 50; i++) step(); key(GLFW_KEY_SPACE, true); for (int i = 0; i < 9; i++) step(); releaseKeys();
	pressOnce(GLFW_KEY_F5);
	writeAll("snapshot.txt", snapshot());
}
static void testLoadLater()
{
	step(); check(click("Load game"), "no load button"); waitForScene(); check(gameState == PLAYING, "not loaded in a new program");
	std::string difference = firstDifference(readAll("snapshot.txt"), snapshot());
	check(difference.empty(), "different after a restart: " + difference);
}

// ---------- R49, R72, R85, R86: many scene changes, no growing memory

static void testScenes(int count)
{
	long first = 0;
	for (int i = 0; i < count; i++)
	{
		startScene(i % 3 == 0 ? KITCHEN : CAMP, i % 2);
		for (int k = 0; k < 5; k++) step();
		if (i % 7 == 0) { drawing = true; step(); drawing = false; }
		if (i == count / 4) first = getMemory();
	}
	std::cout << count << " scenes, memory after a quarter " << first / 1024 << " MB, at the end " << getMemory() / 1024 << " MB" << std::endl;
	check(getMemory() - first < 12 * 1024, "the memory grows");
}

// ---------- R68 to R73, R89: windows of every size in every state

static void toState(GameState wanted)
{
	if (wanted == MENU) { toMenu(); return; }
	startScene(random() % 2 ? CAMP : KITCHEN);
	step();
	if (wanted == LOADING) { toMenu(); click(SCENES[CAMP]); }
	if (wanted == STORY) { toMenu(); click(SCENES[KITCHEN]); waitForScene(); }
	if (wanted == INVENTORY) { for (int i = RED_FLAG; i <= CARROT; i++) addItem(i); tap(GLFW_KEY_I); }
	if (wanted == PAUSED) tap(GLFW_KEY_ESCAPE);
	if (wanted == LOST) { player.hearts = 0; step(); }
	if (wanted == WON) { currentTask = TASKS_DONE; taskWasChanged = true; gameState = WON; step(); }
	check(gameState == wanted, "state " + std::to_string(wanted) + " was not reached");
}

static void testSizes()
{
	static const int SIZES[][2] = { { 1280, 720 }, { 1, 1 }, { 2, 900 }, { 1900, 3 }, { 320, 240 }, { 640, 480 }, { 800, 800 }, { 1024, 768 }, { 1920, 1080 }, { 600, 1000 }, { 0, 0 }, { 0, 500 }, { 500, 0 }, { 1280, 720 } };
	for (int s = MENU; s <= WON; s++)
	{
		toState((GameState)s);
		for (auto& size : SIZES)
		{
			resize(size[0], size[1]);
			drawing = true; step(); if (gameState == s) step(); drawing = false;
			if (s != LOADING) check(gameState == s, "a new size changes the state");
			check(window.getWidth() == size[0] && window.getHeight() == size[1], "wrong window size");
		}
		resize(1280, 720); step();
	}
}

static void testLong(int seconds)
{
	startScene(CAMP);
	long first = 0;
	for (long i = 0; i < seconds * 60L; i++)
	{
		player.hearts = 3;
		if (i % 97 == 0) key(GLFW_KEY_W, i % 2 == 0);
		if (i % 131 == 0) key(GLFW_KEY_LEFT, i % 2 == 0);
		if (i % 61 == 0) tap(GLFW_KEY_SPACE);
		step();
		if (i == seconds * 15L) first = getMemory();
		if (getenv("VERBOSE") && i % (seconds * 6L) == 0) std::cout << i / 60 << " s: " << getMemory() << " KB, draws " << frameCount << std::endl;
	}
	std::cout << seconds << " s of one game, state " << gameState << ": memory after a quarter " << first / 1024 << " MB, at the end " << getMemory() / 1024 << " MB, game time " << gameTime << std::endl;
	check(getMemory() - first < 5 * 1024, "the memory grows");
}

void runRules(const std::string& name, unsigned number)
{
	int before = failures;
	double start = simulatedTime;
	if (name == "context") testContext();
	else if (name == "models") testModels();
	else if (name == "movement") testMovement();
	else if (name == "camera") testCamera();
	else if (name == "hand") testHand();
	else if (name == "info") testInfo();
	else if (name == "tasks") testTasks();
	else if (name == "chef") testChef(number);
	else if (name == "walls1") testWalls(CAMP, number);
	else if (name == "walls2") testWalls(KITCHEN, number);
	else if (name == "notsolid") listWalkThrough();
	else if (name == "octree") testOctree(number, 20000);
	else if (name == "feet") testFeet(number, 400);
	else if (name == "barrels") testBarrels();
	else if (name == "traps") testTraps();
	else if (name == "lights") testLights();
	else if (name == "damaged") testDamagedSave(number);
	else if (name == "save") testSaveForLater();
	else if (name == "load") testLoadLater();
	else if (name == "scenes") testScenes(number < 10 ? 150 : number);
	else if (name == "sizes") testSizes();
	else if (name == "long") testLong(number < 10 ? 1200 : number);
	else if (name == "quit") { quitExpected = true; toState((GameState)number); click("Quit"); frame(); frame(); check(false, "the Quit button does not close the game"); }
	else if (name == "close") { quitExpected = true; toState((GameState)number); glfwSetWindowShouldClose(window.getWindow(), GLFW_TRUE); frame(); frame(); check(false, "the window does not close"); }
	else check(false, "unknown test " + name);
	std::cout << name << " " << number << ": " << failures - before << " failures, " << (long)(simulatedTime - start) << " s of play" << std::endl;
}
