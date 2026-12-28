// One test for each rule of the assignment that can be measured. usage: bot rules <name> [seed]
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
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
#include <iterator>
#include <sstream>
#include "Enemies/barrels.hpp"
#include "Enemies/chef.hpp"
#include "Items/inventory.hpp"
#include "Items/pickups.hpp"
#include "Physics/physics.hpp"
#include "Player/followCamera.hpp"
#include "Player/player.hpp"
#include "Tasks/tasks.hpp"
#include "Enemies/traps.hpp"
#include "Physics/octree.hpp"
#include "Scene/terrain.hpp"
#include "Scene/trails.hpp"
#include "pilot.hpp"
#include "world.hpp"

// ---------- helpers

static const char* CAMPERS[] = { "Gwen (normal)", "Duncan (hard)" };
static const char* SCENES[] = { "", "Scene 1: Camp Wawanakwa", "Scene 2: Chef's kitchen" };

static void toMenu()
{
	releaseKeys();
	for (int b = 0; b < 3; b++) mouseButton(b, false);
	step();
	for (int attempt = 0; attempt < 2 && gameState != MENU; attempt++)		// Chef's door can open just now, then the next scene is loaded first
	{
		for (int i = 0; i < 400 && gameState == LOADING; i++) step();
		if (gameState == STORY) tap(GLFW_KEY_ENTER);
		if (gameState == INVENTORY) tap(GLFW_KEY_ESCAPE);
		if (gameState == PLAYING) tap(GLFW_KEY_ESCAPE);
		if (gameState == PAUSED) { step(); click("Main menu"); }
		if (gameState == LOST || gameState == WON) { step(); click("Main menu (Enter)"); }
		step();
	}
	step(); step();		// the menu needs a few frames until its buttons are there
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

static void hideEnemies() { if (currentScene == CAMP) stopBarrels(); barrelTimer = 1e6f; }
static bool isInHouse(glm::vec3 p) { return std::abs(p.x) < 38.6f && p.z > -26.6f && p.z < 8.6f; }

// Puts everything that hurts, except one, far under the ground. A second call with -1 brings it back
static void hideTraps(int way = 1, const Node* except = nullptr)
{
	for (auto& e : enemies->children)
		if (e.get() != except && e->name != "Barrels" && e->name != "Chef" && e->name != "Chef_NextPlace") e->position.y -= 1000.0f * way;
}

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
		<< "\nmarshmallows " << marshmallows << " " << allMarshmallows << " hearts " << player.hearts << " " << player.invulnerableTime << " " << player.hasIdol << " " << player.onGround << " " << player.canJumpAgain << " flight " << player.flightTime << "\nrecipe";
	for (int r : recipe) out << " " << r;
	out << "\ninventory";
	for (int i : inventory) out << " " << i;
	out << " held " << heldItem << "\n";
	for (const glm::vec3& v : { player.velocity, player.safePosition, player.flightStart, camera.position, camera.viewDirection, camera.up, camera.right }) out << v.x << " " << v.y << " " << v.z << "\n";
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

static const int KEYS_TO_WALK[] = { GLFW_KEY_W, GLFW_KEY_A, GLFW_KEY_S, GLFW_KEY_D, GLFW_KEY_LEFT_SHIFT };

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
		// The ground and the sea are two meshes for the whole island. Every other model must be low poly
		for (auto& m : models) if (m.first != "terrain" && m.first != "sea") check(m.second.first < 3000, "a high poly model: " + m.first);
		check(all < 400000, "too many triangles");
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
				if (jumps == 2) near(highest, 3.34f, n < 25 ? 0.3f : 0.15f, "height of a double jump at " + std::to_string(n) + " FPS");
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
		for (int item = RED_FLAG; item <= LAST_INGREDIENT; item++)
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
			check(renderedObjects > 10, "too few objects: " + std::to_string(renderedObjects));
		}
		std::cout << "scene " << s << ": " << renderedObjects << " rendered objects" << std::endl;
	}
}

// ---------- R76 to R82, R93, R95, R103 to R106: tasks one by one, only from near

static int wrongItem() { for (int i = FIRST_INGREDIENT; i <= LAST_INGREDIENT; i++) if (hasItem(i) && i != recipe[placedIngredients]) return i; return NO_ITEM; }

static void useWithMouse(int item)
{
	step();
	check(click("Inventory (I)"), "no inventory button");
	check(gameState == INVENTORY, "the button does not open the inventory");
	step(); step();
	check(click(std::string("##") + ITEMS[item].name), "the item is not in the inventory window");
	step();
	bool staysOpen = currentTask == TASK_RECIPE;		// ten ingredients one after the other
	check(click("Use"), "no Use button");
	check((gameState == INVENTORY) == staysOpen || gameState == WON, "the inventory is not open only at the recipe");
	step();
	if (gameState == INVENTORY) tap(GLFW_KEY_I);
	step();
}

static void setTask(int task);

// The recipe can be cooked with the mouse in a window of any size
static void testWindowSizes(unsigned seed)
{
	std::mt19937 random(seed);
	for (int n = 0; n < 60; n++)
	{
		startScene(KITCHEN); hideEnemies(); hideTraps();
		for (int i = FIRST_INGREDIENT; i <= LAST_INGREDIENT; i++) addItem(i);
		setTask(TASK_RECIPE);
		place(glm::vec3(0, 0.001f, 0.6f));
		int width = 640 + random() % 1300, height = 360 + random() % 800;
		resizeWindow(width, height); step(); step(); step();
		useWithMouse(recipe[0]); useWithMouse(recipe[1]);
		check(placedIngredients == 2, "the recipe does not work in a window of " + std::to_string(width) + " x " + std::to_string(height));
	}
	resizeWindow(1280, 720);
}

// A flag is taken by touching it (1.25 m) or with E from 3.5 m
static void tryFlag(int task, const char* name, bool withKey)
{
	glm::vec3 flag = scene->find(name)->getWorldPosition();
	for (float angle = 0; angle < 360; angle += 45)
		for (float distance : { 12.0f, 5.0f, 3.55f, 3.4f, 2.0f, 1.3f })
		{
			glm::vec3 p = flag + glm::vec3(std::cos(glm::radians(angle)), 0, std::sin(glm::radians(angle))) * distance;
			p.y = std::max(getGroundHeight(p.x, p.z), 0.0f) + 3.0f * (task == TASK_BLUE_FLAG);
			if (!isFreePlace(p)) continue;
			hideEnemies(); player.hearts = 3; heldItem = NO_ITEM;
			place(p); step(0.001);
			bool inReach = glm::distance(glm::vec2(player.node->position.x, player.node->position.z), glm::vec2(flag.x, flag.z)) < 3.5f && std::abs(flag.y - player.node->position.y) < 3.5f;
			check(inReach == (getHint() == std::string("E: take ") + name), std::string("wrong hint near ") + name + " at " + std::to_string(distance));
			if (!inReach) { key(GLFW_KEY_E, true); step(0.001); key(GLFW_KEY_E, false); step(0.001); }
			check(currentTask == task && scene->find(name)->visible && !hasItem(task), std::string(name) + " was taken from too far away: " + std::to_string(distance));
		}
	glm::vec3 p = flag + (withKey ? glm::vec3(-1.6f, 0, 1.2f) : glm::vec3(1.0f, 0, 0.6f)); p.y = std::max(getGroundHeight(p.x, p.z), 0.2f) + 0.001f;
	std::string oldText = getTaskText(), oldTitle = getTaskTitle();
	messageTime = 0;
	place(p); step(0.001);
	if (withKey)
	{
		check(currentTask == task, "taken without E from 2 m");
		key(GLFW_KEY_E, true); step(0.001); key(GLFW_KEY_E, false);
	}
	check(currentTask == task + 1 && hasItem(task) && heldItem == task && !scene->find(name)->visible, std::string(name) + " was not taken");
	check(getTaskText() != oldText && getTaskTitle() != oldTitle && messageTime > 1, "the next task is not shown");
	check(player.hearts == 3, "a flag does not fill the hearts");

	// Its catapult works only from near, and it throws the player to the camp
	for (int number = 1; number <= 3; number++)
	{
		glm::vec3 c = scene->find("Catapult " + std::to_string(number))->position;
		for (float distance : { 20.0f, 7.0f, 6.2f, 5.8f, 3.0f, 1.9f })
			for (float angle : { 0.0f, 90.0f, 180.0f, 270.0f })
			{
				glm::vec3 q = c + glm::vec3(std::cos(glm::radians(angle)), 0, std::sin(glm::radians(angle))) * distance;
				q.y = std::max(getGroundHeight(q.x, q.z), 0.2f) + 0.001f;
				if (!isFreePlace(q) || glm::distance(glm::vec2(q.x, q.z), glm::vec2(scene->find(ITEMS[number - 1].name)->getWorldPosition().x, scene->find(ITEMS[number - 1].name)->getWorldPosition().z)) < (number == currentTask + 1 ? 3.6f : 1.4f)) continue;		// there E takes the flag
				place(q); step(0.001);
				glm::vec3 now = player.node->position - c;
				if (std::abs(glm::length(glm::vec2(now.x, now.z)) - 6.0f) < 0.05f) continue;		// pushed to the edge of the reach
				bool works = number <= task + 1 && glm::length(glm::vec2(now.x, now.z)) < 6.0f && std::abs(now.y) < 3.5f;		// also the catapults of the flags before
				check(works == (getHint().find("catapult") != std::string::npos), "wrong hint at catapult " + std::to_string(number));
				if (works) continue;
				key(GLFW_KEY_E, true); step(0.001); key(GLFW_KEY_E, false);
				check(player.flightTime == 0, "catapult " + std::to_string(number) + " works in the wrong place or task");
			}
	}
	glm::vec3 c = scene->find("Catapult " + std::to_string(task + 1))->position;
	for (float angle = 0; angle < 360 && player.flightTime == 0; angle += 30)
	{
		glm::vec3 q = c + glm::vec3(std::cos(glm::radians(angle)), 0, std::sin(glm::radians(angle))) * 1.9f;
		q.y = std::max(getGroundHeight(q.x, q.z), 0.2f) + 0.001f;
		if (!isFreePlace(q)) continue;
		place(q); step(0.001); key(GLFW_KEY_E, true); step(0.001); key(GLFW_KEY_E, false);
	}
	near(player.flightTime, 5, 0.01f, "the catapult does not throw");
	float highest = 0; double flight = 0;
	int keys[] = { GLFW_KEY_W, GLFW_KEY_SPACE, GLFW_KEY_E, GLFW_KEY_I, GLFW_KEY_ESCAPE, GLFW_KEY_LEFT, GLFW_KEY_D };
	for (int i = 0; player.flightTime > 0 && i < 2000; i++)
	{
		if (i % 7 == 0) tap(keys[random() % 7]);		// any keys during the flight, also a pause
		if (gameState != PLAYING) { step(); tap(GLFW_KEY_ESCAPE); continue; }
		step(); flight += 1 / 60.0;
		highest = std::max(highest, player.node->position.y);
		for (float x : { -1.0f, 0.0f, 1.0f }) for (float z : { -1.0f, 0.0f, 1.0f })
			if (player.flightTime > 0.4f && player.flightTime < 4.6f) check(player.node->position.y > getGroundHeight(player.node->position.x + x, player.node->position.z + z) + 3, "flies into a mountain");
	}
	releaseKeys();
	check(highest > 75 && player.node->position.y < 3, "no real flight: " + std::to_string(highest));
	check(glm::distance(player.node->position, CAMP_CENTER) < 1.5f, "the flight does not end in the camp");
	step(); step();
	check(player.onGround && player.node->rotation.x == 0 && isFreePlace(player.node->position), "the player does not stand after the flight");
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
		tryFlag(TASK_RED_FLAG, "Red flag", camper == DUNCAN);
		tryFlag(TASK_BLUE_FLAG, "Blue flag", camper == DUNCAN);
		tryFlag(TASK_GOLDEN_FLAG, "Golden flag", camper == DUNCAN);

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
		hideTraps();
		for (int item = FIRST_INGREDIENT; item <= LAST_INGREDIENT; item++)
		{
			glm::vec3 there = scene->find(ITEMS[item].name)->getWorldPosition();
			glm::vec3 nearPlace(1000);
			for (float x = there.x - 3; x <= there.x + 3; x += 0.3f) for (float z = there.z - 3; z <= there.z + 3; z += 0.3f)
			{
				glm::vec3 p(x, 0.001f, z);
				if (!isInHouse(p) || !isFreePlace(p)) continue;
				float distance = glm::length(glm::vec2(x - there.x, z - there.z));
				if (distance < 1.85f) nearPlace = p;
				if (distance > 1.95f && distance < 2.6f)
				{
					place(p); player.hearts = 3; step(0.001); key(GLFW_KEY_E, true); step(0.001); key(GLFW_KEY_E, false); step(0.001);
					check(!hasItem(item), std::string("taken from too far away: ") + ITEMS[item].name);
				}
			}
			check(getTaskText().find(ITEMS[item].name) != std::string::npos, std::string("not on Chef's list: ") + ITEMS[item].name);
			check(nearPlace.x < 900, std::string("cannot be reached: ") + ITEMS[item].name);
			check(currentTask == TASK_INGREDIENTS && getTaskText().find("Found: " + std::to_string(item - FIRST_INGREDIENT) + " of " + std::to_string(INGREDIENT_COUNT)) != std::string::npos, "wrong count: " + getTaskText());
			place(nearPlace); player.hearts = 3; step(0.001); tap(GLFW_KEY_E);
			check(getTaskText().find(ITEMS[item].name) == std::string::npos || currentTask == TASK_RECIPE, std::string("still on Chef's list: ") + ITEMS[item].name);
			check(hasItem(item) && !scene->find(ITEMS[item].name)->visible, std::string("not taken: ") + ITEMS[item].name);
		}
		check(currentTask == TASK_RECIPE && inventory.size() == 3 + INGREDIENT_COUNT, "the recipe is not the next task");

		// The recipe: from too far away, in the wrong order, then in the right one
		place(glm::vec3(0, 0.001f, 4)); player.hearts = 3; holdItem(recipe[0]); step(0.001); tap(GLFW_KEY_E);
		check(placedIngredients == 0 && hasItem(recipe[0]), "the table works from too far away");
		useWithMouse(recipe[0]); check(placedIngredients == 0 && hasItem(recipe[0]), "the inventory works from too far away");
		place(glm::vec3(0, 0.001f, 0.6f)); step(0.001);
		useWithMouse(GOLDEN_FLAG); check(placedIngredients == 0 && hasItem(GOLDEN_FLAG), "a flag is an ingredient");
		for (int right = 0; right < INGREDIENT_COUNT; right++)
		{
			// put some right ones, then a wrong one: all of them come back
			for (int i = 0; i < right; i++) { holdItem(recipe[placedIngredients]); tap(GLFW_KEY_E); }
			check(placedIngredients == right, "a right ingredient was refused");
			int wrong = wrongItem();
			if (wrong == NO_ITEM) break;
			for (int i = 0; i < right; i++) check(scene->find(ITEMS[recipe[i]].name)->visible && !hasItem(recipe[i]), "not on the table");
			useWithMouse(wrong);
			check(placedIngredients == 0 && inventory.size() == 3 + INGREDIENT_COUNT, "a wrong ingredient does not send all back");
		}
		check(currentTask == TASK_RECIPE && gameState == PLAYING, "the recipe ended too early");
		tap(GLFW_KEY_E); if (placedIngredients == INGREDIENT_COUNT - 1) { holdItem(recipe[INGREDIENT_COUNT - 1]); tap(GLFW_KEY_E); }
		check(gameState == WON && currentTask == TASKS_DONE, "the game is not won: placed " + std::to_string(placedIngredients));
		for (int k : { GLFW_KEY_E, GLFW_KEY_I, GLFW_KEY_ESCAPE, GLFW_KEY_F5, GLFW_KEY_F9, GLFW_KEY_SPACE, GLFW_KEY_W }) { tap(k); check(gameState == WON, "a key leaves the winning screen"); }
		tap(GLFW_KEY_ENTER);
		check(gameState == MENU, "Enter does not go back to the menu");
	}
}

// ---------- R88: Chef finds the player everywhere

// All places of the house where a player can walk to from its middle, in steps of 15 cm. Some furniture is hollow, but nobody can get into it
static std::set<std::pair<int, int>> findReachablePlaces()
{
	std::set<std::pair<int, int>> reached = { { 0, 27 } };
	std::vector<std::pair<int, int>> border = { { 0, 27 } };
	while (!border.empty())
	{
		auto [x, z] = border.back(); border.pop_back();
		for (auto next : { std::pair<int, int>(x + 1, z), { x - 1, z }, { x, z + 1 }, { x, z - 1 } })
		{
			glm::vec3 p(next.first * 0.15f, 0.01f, next.second * 0.15f);
			if (isInHouse(p) && !reached.count(next) && isFreePlace(p)) { reached.insert(next); border.push_back(next); }
		}
	}
	return reached;
}

static void testChef(unsigned seed)
{
	std::mt19937 random(seed);
	std::uniform_real_distribution<float> part(0, 1);
	startScene(KITCHEN, seed % 2);
	std::vector<glm::vec3> places;
	// 60 places anywhere in the house, also the narrow ones beside the furniture. The traps are where they always are
	std::set<std::pair<int, int>> reachable = findReachablePlaces();
	int hollow = 0;
	while (places.size() < 60)
	{
		glm::vec3 p(part(random) * 77.4f - 38.7f, 0.01f, part(random) * 35.4f - 26.7f);
		if (!isFreePlace(p)) continue;
		bool isReachable = false;
		for (int x = -1; x <= 1; x++) for (int z = -1; z <= 1; z++) if (reachable.count({ (int)std::lround(p.x / 0.15f) + x, (int)std::lround(p.z / 0.15f) + z })) isReachable = true;
		if (isReachable) places.push_back(p);
		else { hollow++; std::cout << "nobody can walk to " << p.x << " " << p.z << std::endl; }
	}
	std::cout << reachable.size() << " places of 15 cm can be reached, " << hollow << " free places are inside furniture" << std::endl;
	Node* chef = enemies->find("Chef");
	double longest = 0; int reached = 0, looked = 0;
	for (glm::vec3 p : places)
	{
		// Not into Chef himself
		if (glm::distance(p, chef->position) < 1.5f) continue;
		place(p); chefWaitTime = 0;
		double time = 0;
		while (time < 60 && chefWaitTime == 0)
		{
			player.node->position = p; player.velocity = glm::vec3(0); playerWasMoved = true;
			player.hearts = 3; player.invulnerableTime = 0;		// a trap may hurt the player here, only Chef counts
			glm::vec3 old = chef->position;
			step(1 / 30.0); time += 1 / 30.0;
			// He steps over what is lower than 30 cm, like the player. If he went around it, the player could hide behind the foot of a rack
			for (float height : { 0.31f, 0.7f, 1.05f, 1.4f }) if (goesThrough(old + glm::vec3(0, height, 0), chef->position + glm::vec3(0, height, 0))) check(false, "Chef walks through a wall at " + std::to_string(old.x) + " " + std::to_string(old.z) + " height " + std::to_string(height) + " to " + std::to_string(chef->position.x) + " " + std::to_string(chef->position.z));
			check(isInHouse(chef->position) && chef->position.y == 0, "Chef left the house");
			if (overlapAt(chef->position) > 0.12f) check(false, "Chef walks through furniture at " + std::to_string(chef->position.x) + " " + std::to_string(chef->position.z));
		}
		if (chefWaitTime == 0) check(false, "Chef does not reach " + std::to_string(p.x) + " " + std::to_string(p.z) + ", he is at " + std::to_string(chef->position.x) + " " + std::to_string(chef->position.z));
		else reached++;
		longest = std::max(longest, time);
	}
	// Not through a wall: the player and Chef on the two sides of the wall between the kitchen and the pantry, and of the one to the boiler room
	hideTraps();
	for (int side = 0; side < 2; side++)
		for (float gap = 1.22f; gap < 1.3f; gap += 0.02f)
		{
			glm::vec3 a = side == 0 ? glm::vec3(12.0f + gap / 2, 0.001f, -7.0f) : glm::vec3(6.9f, 0.001f, -9.0f - gap / 2), b = side == 0 ? glm::vec3(12.0f - gap / 2, 0, -7.0f) : glm::vec3(6.9f, 0, -9.0f + gap / 2);
			if (getOverlap(a) > 0 || getOverlap(b) > 0) continue;
			place(a); chef->position = b; chefWaitTime = 0; player.hearts = 3; player.invulnerableTime = 0; step();
			check(player.hearts == 3, "Chef hits through a wall, gap " + std::to_string(gap) + ", side " + std::to_string(side));
			looked++;
		}
	std::cout << looked << " places at a wall" << std::endl;
	// The ladle takes half a heart, once
	hideTraps(); place(glm::vec3(0, 0.001f, 4)); player.hearts = 3; chefWaitTime = 0;
	for (int i = 0; i < 60 * 60 && player.hearts == 3; i++) { player.node->position = glm::vec3(0, 0.001f, 4); playerWasMoved = true; step(); }
	near(player.hearts, 2.5f, 0.001f, "damage of the ladle");
	for (int i = 0; i < 60; i++) { player.node->position = glm::vec3(0, 0.001f, 4); playerWasMoved = true; step(); }
	near(player.hearts, 2.5f, 0.001f, "Chef hits again at once");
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
	size_t objects = all.size();
	std::shuffle(all.begin(), all.end(), random);
	if (all.size() > 100) all.resize(100);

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
			if (p.y < -0.55f || !isFreePlace(p) || (sceneNumber == KITCHEN && !isInHouse(p))) continue;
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
	std::cout << "scene " << sceneNumber << ": " << all.size() << " of " << objects << " solid objects, pushed " << pushes << " times; feet on a surface " << onSurface << ", at an edge " << onFoot << ", held " << wedged << std::endl;
	check(pushes > 500, "too few pushes: " + std::to_string(pushes));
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
	Octree octree({ glm::vec3(-320), glm::vec3(320) }, all);
	long found = 0;
	for (int i = 0; i < boxes; i++)
	{
		// Mostly around an object, sometimes anywhere, small and large
		const Triangle& t = all[random() % all.size()];
		glm::vec3 center = i % 5 == 0 ? glm::vec3(part(random) - 0.5f, part(random) * 0.1f, part(random) - 0.5f) * 500.0f : t.a + (glm::vec3(part(random), part(random), part(random)) - 0.5f) * 3.0f;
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
		if (i % 4 == 0) p = sceneNumber == CAMP ? glm::vec3(part(random) * 460 - 250, 0, part(random) * 330 - 270) : glm::vec3(part(random) * 78 - 39, 0, part(random) * 36 - 27);
		p.y = surfaceAt(glm::vec3(p.x, p.y, p.z), 0.05f) + 0.002f;
		if (!isFreePlace(p) || p.y < -0.55f) continue;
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

struct TrackInfo { int task, trail; float stage, hurdle; };
static const TrackInfo TRACKS[] = { { TASK_RED_FLAG, ALLEY_1, 46, 6 }, { TASK_RED_FLAG, ALLEY_1, 85, 51 }, { TASK_BLUE_FLAG, LAGOON_PATH, 16, 1 }, { TASK_GOLDEN_FLAG, MOUNTAIN_3, 76, 8 } };
static const float BARREL_SPEEDS[] = { 3.75f, 4.75f, 5.75f };
static const double BARREL_TIMES[] = { 3.0, 2.5, 2.0 };

static std::vector<Node*> getBarrelGroups()
{
	std::vector<Node*> groups;
	for (auto& e : enemies->children) if (e->name == "Barrels") groups.push_back(e.get());
	check(groups.size() == 4, "wrong number of barrel tracks");
	return groups;
}

static glm::vec3 getRollingWay(const TrackInfo& t)
{
	glm::vec3 way = getTrailPlace(t.trail, t.hurdle, 0) - getTrailPlace(t.trail, t.stage, 0); way.y = 0;
	return glm::normalize(way);
}

static void setTask(int task) { currentTask = task; taskWasChanged = true; }

static void testBarrels()
{
	for (int camper : { GWEN, DUNCAN })
	{
		startScene(CAMP, camper);
		std::vector<Node*> groups = getBarrelGroups();
		float faster = camper == DUNCAN ? 1.2f : 1.0f;
		for (int task = TASK_RED_FLAG; task <= TASK_CABIN; task++)
		{
			setTask(task); stopBarrels(); barrelTimer = 2;
			place(CAMP_CENTER);
			std::map<Node*, glm::vec3> old, oldTurn;
			std::vector<double> starts;
			double time = 0; int rolled[4] = {}, together = 0;
			while (time < 25)
			{
				player.hearts = 3;
				step(1 / 60.0); time += 1 / 60.0;
				for (int g = 0; g < 4; g++)
				{
					const TrackInfo& t = TRACKS[g];
					int started = 0, visible = 0;
					for (auto& b : groups[g]->children)
					{
						if (!b->visible) { old.erase(b.get()); continue; }
						visible++;
						if (!old.count(b.get())) started++;
						else
						{
							// A wheel: the angle is the way divided by the radius
							glm::vec3 d = b->position - old[b.get()]; d.y = 0;
							near(glm::length(d) * 60, BARREL_SPEEDS[t.task] * faster, 0.05f, "speed of a barrel");
							near(glm::dot(glm::normalize(d), getRollingWay(t)), 1, 0.001f, "direction of a barrel");
							near(std::remainder(b->rotation.z - oldTurn[b.get()].z, 360.0f), glm::degrees(glm::length(d) / 0.4f), 0.2f, "a barrel must turn by way / radius");
							float hop = 0;		// a parabola, 1.4 m high, over the rows of spikes
							for (float along : { 26.0f, 68.0f, 34.0f, 66.0f })
								if (t.trail == (along == 26 || along == 68 ? ALLEY_1 : MOUNTAIN_3) && along < t.stage && along > t.hurdle)
								{
									glm::vec3 row = b->position - getTrailPlace(t.trail, along, 0); row.y = 0;
									hop = std::max(hop, 1.4f * (1 - glm::length(glm::dot(row, getRollingWay(t))) * glm::length(glm::dot(row, getRollingWay(t))) / 4));
								}
							near(b->position.y - getGroundHeight(b->position.x, b->position.z), 0.4f + hop, 0.01f, "a barrel must roll on the ground or jump over spikes");
							rolled[g]++;
						}
						old[b.get()] = b->position; oldTurn[b.get()] = b->rotation;
						glm::vec3 fromHurdle = b->position - getTrailPlace(t.trail, t.hurdle, 0); fromHurdle.y = 0;
						check(glm::dot(fromHurdle, getRollingWay(t)) < 0, "a barrel rolls through the hurdle");
					}
					check(started == 0 || started == 2, "a row must have two barrels: " + std::to_string(started));
					check(t.task == task || visible == 0, "barrels in the wrong task");
					together = std::max(together, visible);
					if (started > 0 && (g == 0 || g > 1)) starts.push_back(time);
				}
			}
			std::cout << (camper == GWEN ? "Gwen" : "Duncan") << ", task " << task + 1 << ": at most " << together << " barrels at once on a track" << std::endl;
			check(together < 14, "too few barrels, a row can be missing");
			for (int g = 0; g < 4; g++) check((rolled[g] > 500) == (TRACKS[g].task == task), "no barrels on track " + std::to_string(g));
			if (task == TASK_CABIN) { check(starts.empty(), "barrels after the third flag"); continue; }
			near(starts.front(), 2.0f, 0.1f, "first barrel");
			for (size_t i = 1; i < starts.size(); i++) near(starts[i] - starts[i - 1], BARREL_TIMES[task] * (camper == DUNCAN ? 0.8 : 1), 0.05f, "time between two rows");
		}
		// The next numbers are from the 2D game: a relative speed of 5 or more takes a whole heart, less takes a half
		for (int g = 0; g < 4; g++)
			for (float running : { 0.0f, 4.5f, 6.75f })
			{
				const TrackInfo& t = TRACKS[g];
				float expected = BARREL_SPEEDS[t.task] * faster + running >= 5 ? 1.0f : 0.5f;
				bool hit = false;
				for (int attempt = 0; attempt < 12 && !hit; attempt++)
				{
					setTask(t.task); stopBarrels(); barrelTimer = 0.01f; player.hearts = 3; player.hasIdol = false;
					hideTraps();		// only the barrel can hurt here
					place(CAMP_CENTER); step();
					Node* b = nullptr;
					for (auto& c : groups[g]->children) if (c->visible) b = c.get();
					if (b == nullptr) continue;
					// The other attempts wait longer, because the place in front of the barrel can be inside a trap
					for (int i = 0; i < 60 + 15 * attempt; i++) { player.node->position = CAMP_CENTER; playerWasMoved = true; step(); }
					if (!b->visible) continue;
					glm::vec3 p = b->position + getRollingWay(t) * 2.5f; p = onGround(p.x, p.z);
					if (!isFreePlace(p)) continue;
					placeLookingAt(p, b->position);
					if (running > 0) key(GLFW_KEY_W, true);
					if (running > 5) key(GLFW_KEY_LEFT_SHIFT, true);
					for (int i = 0; i < 90 && player.hearts == 3; i++) step(1 / 120.0);
					releaseKeys();
					if (player.hearts < 3) { hit = true; near(3 - player.hearts, expected, 0.001f, "damage on track " + std::to_string(g) + " at speed " + std::to_string(running)); near(player.invulnerableTime, 1.5f, 0.02f, "time without damage"); check(!b->visible, "the barrel does not break"); }
				}
				check(hit, "no barrel hits on track " + std::to_string(g));
			}
	}
}

// ---------- the fourteen kinds of traps: each one hurts who stands in its way, and nobody who stands beside it

// Places relative to the trap: x = across the trail, z = towards the player. On a slope the traps lean, so they need a little more space
struct TrapInfo { const char* name; glm::vec3 hit, safe; float cycle; };
static const TrapInfo TRAPS[] = {
	{ "Spikes", glm::vec3(0, 0, 0), glm::vec3(0, 0, 0.85f), 1 }, { "Stakes", glm::vec3(0), glm::vec3(0, 0, 1.6f), 1 }, { "HiddenSpikes", glm::vec3(0), glm::vec3(0, 0, 1.75f), 3.6f }, { "Saw", glm::vec3(1, 0, 0), glm::vec3(1, 0, 1.1f), 3.6f },
	{ "Stomper", glm::vec3(0), glm::vec3(0, 0, 2.1f), 3 }, { "Fire", glm::vec3(0), glm::vec3(0, 0, 1.2f), 3 }, { "WreckingBall", glm::vec3(0.5f, 0, 0), glm::vec3(0.5f, 0, 1.5f), 3.7f },
	{ "Spinner", glm::vec3(1.6f, 0, 0), glm::vec3(0, 0, 3.1f), 5 }, { "Ram", glm::vec3(-2, 0, 0), glm::vec3(-2, 0, 1.3f), 3.5f }, { "Crusher", glm::vec3(-1.5f, 0, 0), glm::vec3(-1.5f, 0, 1.4f), 4 },
	{ "Cannon", glm::vec3(4, 0, 0), glm::vec3(4, 0, 13.5f), 2.5f }, { "FallingRock", glm::vec3(0), glm::vec3(0, 0, 2.0f), 3 }, { "Crab", glm::vec3(0), glm::vec3(0, 0, 1.35f), 3 }, { "Grease", glm::vec3(0), glm::vec3(0, 0, 2.0f), 0.5f } };

// Stands still at a place for a time. Returns the lost hearts
static float standStill(glm::vec3 p, float seconds)
{
	player.hearts = 3; player.hasIdol = false; player.invulnerableTime = 0;
	for (int i = 0; i < seconds * 60 && player.hearts == 3; i++)
	{
		playerWasMoved = true;
		player.node->position = p; player.velocity = glm::vec3(0); player.onGround = true;
		barrelTimer = 1e6f;
		step(1 / 60.0);
	}
	return 3 - player.hearts;
}

static void testEveryTrap(int sceneNumber, int camper)
{
	startScene(sceneNumber, camper);
	if (sceneNumber == KITCHEN) { enemies->find("Chef")->position.x += 1000; chefWaitTime = 1e6f; }		// he waits far away
	float size = sceneNumber == KITCHEN ? 0.75f : 1.0f;
	hideEnemies();
	for (auto& i : items->children) i->visible = false;		// a heart beside a trap would heal the hit
	std::map<std::string, int> count;
	int number = 0;
	for (auto& e : enemies->children)
	{
		if (e->name == "Barrels" || e->name == "Chef" || e->name == "Chef_NextPlace") continue;
		const TrapInfo* info = nullptr;
		for (const TrapInfo& t : TRAPS) if (e->name == t.name) info = &t;
		check(info != nullptr, "unknown trap " + e->name);
		if (info == nullptr) continue;
		count[e->name]++;
		number++;
		glm::mat4 turn = glm::rotate(glm::mat4(1.0f), e->rotation.y, glm::vec3(0, 1, 0));
		glm::vec3 hit = e->position + glm::vec3(turn * glm::vec4(info->hit * size, 0)), safe = e->position;
		// The traps of the house are smaller, but the body of the player (0.4) is not
		glm::vec3 beside = info->safe * size; beside.z += (1 - size) * 0.5f;
		safe += glm::vec3(turn * glm::vec4(beside, 0));
		bool onLagoon = sceneNumber == CAMP && e->position.x > 40 && e->position.z > -40;
		for (glm::vec3* p : { &hit, &safe }) p->y = onLagoon ? 0.201f : getGroundHeight(p->x, p->z) + 0.001f;

		// All the other traps go far down, so that only this one can hurt
		hideTraps(1, e.get());
		float lost = standStill(hit, info->cycle * 1.2f + 0.1f);
		if (e->name == "Grease") { check(lost == 0, "grease hurts"); check(isOnGrease(hit) && !isOnGrease(safe), "the grease is not where it can be seen"); }
		else if (lost != 0.5f && lost != 1.0f) check(false, "does not hurt: " + e->name + " at " + std::to_string(hit.x) + " " + std::to_string(hit.z) + ", lost " + std::to_string(lost));

		lost = standStill(safe, info->cycle * 1.2f + 0.1f);
		if (lost != 0) check(false, "hurts beside it: " + e->name + " at " + std::to_string(safe.x) + " " + std::to_string(safe.z));
		hideTraps(-1, e.get());
	}
	std::cout << number << " traps:";
	for (auto& c : count) std::cout << "  " << c.first << " x" << c.second;
	std::cout << std::endl;
	check(count.size() == (sceneNumber == CAMP ? 13 : 7), "wrong number of kinds: " + std::to_string(count.size()));
	if (sceneNumber == KITCHEN) return;

	// A cannon shoots at who comes towards it, and never at who has passed it
	hideEnemies();
	int cannons = 0;
	for (auto& e : enemies->children)
	{
		if (e->name != "Cannon") continue;
		int trail = e->position.z > -40 ? LAGOON : e->position.x < 0 ? ALLEY_3 : MOUNTAIN_2;
		cannons++;
		for (auto& other : enemies->children) if (other != e) other->position.y -= 1000.0f;
		for (float along : { -8.0f, -4.0f, 0.7f, 3.0f, 8.0f })
		{
			glm::vec3 p = getTrailPlace(trail, getPlaceOnTrail(trail, e->position) + along, trail == LAGOON ? e->position.z : 0.0f);
			p.y = trail == LAGOON ? 0.201f : getGroundHeight(p.x, p.z) + 0.001f;
			player.invulnerableTime = 0; standStill(CAMP_CENTER, 3);		// the last meatball flies away
			float lost = standStill(p, 4);
			check((lost > 0) == (along < 0), "cannon at " + std::to_string(e->position.x) + " " + std::to_string(e->position.z) + ", player " + std::to_string(along) + " m behind it: lost " + std::to_string(lost));
			check(along < 0 || !e->children[0]->visible, "a passed cannon is loaded");
		}
		for (auto& other : enemies->children) if (other != e) other->position.y += 1000.0f;
	}
	check(cannons == 8, "eight cannons");
}

// ---------- on grease the feet slide on, everywhere else they stop at once

static void testGrease()
{
	startScene(KITCHEN);
	glm::vec3 grease(0); bool found = false;
	for (auto& e : enemies->children) if (e->name == "Grease" && !found) { grease = e->position; found = true; }
	hideTraps();		// only the picture is gone
	for (int onIt = 0; onIt < 2; onIt++)
	{
		if (onIt == 1) hideTraps(-1);
		enemies->find("Chef")->position = glm::vec3(0, 0, 4); chefWaitTime = 1e6f;
		place(grease + glm::vec3(3.0f, 0.001f, 0), -90); player.hearts = 3;
		key(GLFW_KEY_W, true); for (int i = 0; i < 200 && player.node->position.x > grease.x + 0.9f; i++) { chefWaitTime = 1e6f; step(); } releaseKeys();
		float start = player.node->position.x;
		for (int i = 0; i < 60; i++) { chefWaitTime = 1e6f; step(); }
		float slid = start - player.node->position.x;
		std::cout << (onIt ? "grease" : "floor") << ": slides " << slid << " m" << std::endl;
		check(onIt ? slid > 1.0f && slid < 4.0f : slid < 0.1f, "wrong way on the grease");
	}
	// Whoever stands on grease for long has a speed smaller than any normal float. A game that was saved then must load too
	place(grease + glm::vec3(0.5f, 0.001f, 0), -90); step();
	key(GLFW_KEY_W, true); for (int i = 0; i < 5; i++) { chefWaitTime = 1e6f; step(); } releaseKeys();
	for (int i = 0; i < 90 * 60; i++) { chefWaitTime = 1e6f; player.hearts = 3; step(); }
	glm::vec3 slow = player.velocity;
	std::cout << "speed after 90 s on grease: " << slow.x << std::endl;
	tap(GLFW_KEY_F5); tap(GLFW_KEY_F9); while (gameState == LOADING) step();
	check(gameState == PLAYING && slow.x != 0 && std::abs(player.velocity.x) <= std::abs(slow.x), "a game saved on grease does not load");
}

// ---------- spikes, water, idol, hearts, marshmallows

static void testTraps()
{
	startScene(CAMP);
	hideEnemies();
	Node* s = nullptr;
	for (auto& e : enemies->children) if (e->name == "Spikes") { s = e.get(); break; }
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

	// The idol stops one hit, a heart gives one back, never more than three. Nobody can take a heart that is not needed
	for (auto& i : items->children) if (i->name == "idol") { place(onGround(i->position.x, i->position.z)); }
	step(); check(player.hasIdol, "no idol");
	place(glm::vec3(0, 0.201f, 52)); step(); step(); key(GLFW_KEY_A, true); for (int i = 0; i < 300 && player.hasIdol; i++) step(); releaseKeys();
	near(player.hearts, 2, 0.001f, "the idol stops the hit"); check(!player.hasIdol, "the idol works twice");
	int hearts = 0;
	for (auto& i : items->children) if (i->name == "heart")
	{
		glm::vec3 p = i->position - glm::vec3(0, 0.999f, 0);
		check(isFreePlace(p), "a heart is inside an obstacle: " + std::to_string(p.x) + " " + std::to_string(p.y) + " " + std::to_string(p.z) + ", " + std::to_string(overlapAt(p)));
		float before = hearts % 2 == 0 ? 0.5f : 2.5f;
		player.hearts = 3; player.invulnerableTime = 1; place(p); player.invulnerableTime = 1; step(0.01); check(i->visible && player.hearts == 3, "a heart was taken with full hearts");
		player.hearts = before; place(p); player.invulnerableTime = 1; step(0.01);
		check(!i->visible, "the heart is still there"); near(player.hearts, std::min(3.0f, before + 1), 0.001f, "a heart gives one back, at most three");
		hearts++;
	}
	check(hearts == 9, "nine hearts on the trails: " + std::to_string(hearts));

	// All marshmallows can be reached and are counted once
	int before = marshmallows;
	for (auto& i : items->children) if (i->name == "marshmallow" && i->visible) { glm::vec3 p = i->position - glm::vec3(0, 0.8f, 0); check(isFreePlace(p + glm::vec3(0, 0.05f, 0)), "a marshmallow is inside an obstacle"); player.hearts = 3; hideEnemies(); place(p); step(); check(!i->visible, "a marshmallow was not taken"); }
	check(marshmallows == allMarshmallows && marshmallows >= before + 20, "wrong number of marshmallows: " + std::to_string(marshmallows));
}

// ---------- the platforms of the lagoon

static void testPlatforms()
{
	for (int camper : { GWEN, DUNCAN })
	{
		startScene(CAMP, camper);
		hideEnemies();
		float faster = camper == DUNCAN ? 1.2f : 1.0f;
		int rafts = 0, sinking = 0;
		for (auto& p : environment->find("Platforms")->children)
		{
			// A raft carries the player over its whole way
			if (p->model->file == "raft")
			{
				rafts++;
				for (glm::vec2 corner : { glm::vec2(0, 0), glm::vec2(1.3f, 1.3f), glm::vec2(-1.4f, 0.5f) })
				{
					place(p->position + glm::vec3(corner.x, 0.021f, corner.y)); player.hearts = 3; step();
					glm::vec3 there = player.node->position - p->position, low = p->position, high = p->position;
					for (int i = 0; i < 60 * 9; i++)
					{
						hideEnemies(); step(i % 7 == 0 ? 0.11 : 1 / 60.0);
						if (glm::distance(player.node->position - p->position, there) > 0.06f) { check(false, "the raft loses the player at " + std::to_string(corner.x) + " " + std::to_string(corner.y)); break; }
						low = glm::min(low, p->position); high = glm::max(high, p->position);
					}
					near(player.hearts, 3, 0.001f, "damage on a raft");
					check(glm::length(high - low) > 6.5f, "a raft does not swim: " + std::to_string(glm::length(high - low)));
				}
			}
			// A sinking platform goes down with the player, and up again without
			if (p->model->file == "shaky_platform")
			{
				sinking++;
				place(p->position + glm::vec3(0.5f, 0.001f, 0.4f)); player.hearts = 3; step();
				double time = 0;
				while (player.hearts == 3 && time < 10) { hideEnemies(); step(); time += 1 / 60.0; }
				near(time, 1.4f / (0.6f * faster), 0.1f, "seconds until a sinking platform is under the water");
				near(player.hearts, 2, 0.001f, "damage of the water");
				place(CAMP_CENTER);
				for (int i = 0; i < 60 * 3; i++) { hideEnemies(); step(); }
				near(p->position.y, 0.2f, 0.001f, "a sinking platform must come back");
			}
		}
		check(rafts == 3 && sinking == 5, "wrong number of platforms: " + std::to_string(rafts) + " " + std::to_string(sinking));
	}
}

// ---------- the campfires: whoever loses goes on from the last one, with full hearts and everything that was found before

static void lose()
{
	player.hearts = 0; step();
	check(gameState == LOST, "not lost without hearts");
	step();
	check(click("Try again from the last checkpoint"), "no button to try again");
	waitForScene(); 
	check(gameState == PLAYING && player.hearts == 3, "no new try with full hearts");
}

static void testCheckpoints(unsigned seed)
{
	std::mt19937 random(seed);
	startScene(CAMP, seed % 2);
	hideEnemies();
	step();
	glm::vec3 start = player.node->position;
	lose();
	check(glm::distance(player.node->position, start) < 0.5f && currentTask == TASK_RED_FLAG && inventory.empty(), "without a campfire the game must start again at the dock");

	// All campfires in a mixed order, sometimes with a flag between them
	std::vector<int> order = { 0, 1, 2, 3, 4, 5 };
	std::shuffle(order.begin(), order.end(), random);
	for (int number : order)
	{
		if (random() % 3 == 0 && currentTask <= TASK_GOLDEN_FLAG)
		{
			glm::vec3 flag = scene->find(ITEMS[currentTask].name)->getWorldPosition() + glm::vec3(1.0f, 0, 0.6f); flag.y = std::max(getGroundHeight(flag.x, flag.z), 0.2f) + 0.001f;
			int task = currentTask; player.hearts = 1; place(flag); step(0.001);
			check(currentTask == task + 1 && player.hearts == 3, "no checkpoint at a flag");
			glm::vec3 there = player.node->position;
			place(onGround(20, 24)); step(); check(marshmallows > 0, "no marshmallow");
			lose();
			check(currentTask == task + 1 && hasItem(task) && !scene->find(ITEMS[task].name)->visible && glm::distance(player.node->position, there) < 0.2f, "the flag is lost after a new try");
		}
		Node* fire = environment->find("Checkpoints")->children[number].get();
		check(!fire->find("Flame")->visible, "a campfire burns too early");
		for (float distance : { 3.3f, 2.2f })
		{
			glm::vec3 p = fire->position; float angle = 0;
			do { angle += 0.37f; p = fire->position + distance * glm::vec3(std::cos(angle), 0, std::sin(angle)); p.y = std::max(getGroundHeight(p.x, p.z), 0.2f) + 0.001f; } while (angle < 7 && (!isFreePlace(p) || surfaceAt(p, 0.05f) < p.y - 0.1f));
			if (angle >= 7) continue;
			player.hearts = 1.5f; place(p); step(0.001);
			check(fire->find("Flame")->visible == (distance < 3), "a campfire must be lit from less than 3 m");
			check(player.hearts == (distance < 3 ? 3.0f : 1.5f), "the campfire must fill the hearts");
		}
		glm::vec3 there = player.node->position; int task = currentTask, found = marshmallows; size_t things = inventory.size();
		std::string before = snapshot();
		// Play on, then lose
		for (int i = 0; i < 200; i++) { if (i % 30 == 0) { releaseKeys(); key(KEYS_TO_WALK[random() % 5], true); } if (i % 40 == 0) tap(GLFW_KEY_SPACE); player.hearts = std::max(player.hearts, 1.0f); step(); }
		releaseKeys();
		if (gameState != PLAYING) { check(false, "wrong state after the campfire"); return; }
		lose();
		check(glm::distance(player.node->position, there) < 0.3f, "the new try does not start at the campfire");
		check(currentTask == task && marshmallows == found && inventory.size() == things, "something is different after a new try");
		check(environment->find("Checkpoints")->children[number]->find("Flame")->visible, "the campfire is out after a new try");
		hideEnemies();
	}
	// In the menu everything starts from the beginning
	toMenu(); startScene(CAMP);
	for (auto& fire : environment->find("Checkpoints")->children) check(!fire->find("Flame")->visible, "a campfire burns in a new game");
	check(marshmallows == 0 && currentTask == TASK_RED_FLAG, "the new game is not new");
}

// ---------- R58, R102: sun, moon, lamps

static void testLights()
{
	startScene(CAMP);
	check(pointLights.size() >= 60, "too few lights in the camp: " + std::to_string(pointLights.size()));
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
	check(pointLights.size() >= 24 && glm::length(spotColor) > 0, "wrong lights in the kitchen");
}

// ---------- R100, R101: saving and loading

static void pressOnce(int k) { key(k, true); step(); key(k, false); }
static std::string readAll(const char* name) { std::ifstream f(name, std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }
static void writeAll(const char* name, const std::string& text) { std::ofstream(name, std::ios::binary) << text; }

static void testDamagedSave(unsigned seed)
{
	std::mt19937 random(seed);
	std::remove("savegame.txt");
	for (int i = 0; i < 5; i++) step();		// the menu finds its place in the first frames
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
		if (gameState == LOADING)
		{
			// Only a change that no reader can see is allowed, for example a zero in front of the checksum
			std::istringstream a(good), b(bad); unsigned long long sumA = 0, sumB = 0; a >> sumA; b >> sumB; a.ignore(); b.ignore();
			std::string textA((std::istreambuf_iterator<char>(a)), std::istreambuf_iterator<char>()), textB((std::istreambuf_iterator<char>(b)), std::istreambuf_iterator<char>());
			check(sumA == sumB && textA == textB, "a damaged file was loaded, kind " + std::to_string(i % 8) + ", number " + std::to_string(i));
			waitForScene(); check(gameState == PLAYING, "a file with the same text does not load"); messageText = "loaded"; before = player.node;
		}
		check(gameState == PLAYING && player.node == before && !messageText.empty(), "a damaged file was not refused, kind " + std::to_string(i % 8));
		step();
		hideEnemies();
	}
	// What is left after a power cut: a file full of zeros. It must not count as a text with the checksum 0
	for (size_t size : { size_t(1), size_t(4096), good.size() })
	{
		writeAll("savegame.txt", std::string(size, '\0')); messageText.clear();
		pressOnce(GLFW_KEY_F9); check(gameState == PLAYING && !messageText.empty(), "a file full of zeros was not refused");
		step();
	}
	// Nonsense with the right checksum
	for (std::string text : { std::string("scene 7\n"), std::string("scene 2\ncharacter 0\n"), std::string(500, 'x'), std::string("scene -1\ncharacter 99\ntask 77\n"), good.substr(good.find('\n') + 1, good.size() / 2) })
	{
		unsigned int sum = 0; for (unsigned char c : text) sum = 31 * sum + c;
		writeAll("savegame.txt", std::to_string(sum) + "\n" + text);
		pressOnce(GLFW_KEY_F9); waitForScene(); for (int i = 0; i < 5; i++) step();
		check(gameState == MENU, "nonsense with the right checksum was not refused");
		startScene(CAMP); step();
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
	for (int i = 0; i < 5; i++) step();		// the menu finds its place in the first frames
	check(click("Load game"), "no load button"); waitForScene(); check(gameState == PLAYING, "not loaded in a new program");
	std::string difference = firstDifference(readAll("snapshot.txt"), snapshot());
	check(difference.empty(), "different after a restart: " + difference);
}

// ---------- the saved games for the presentation, in the folder SavedGames

// Saves at a quiet place, loads the game again and tries that the next step of the task works with E alone
static void saveForPresentation(const std::string& fileName, const std::string& hint)
{
	for (int i = 0; i < 120; i++) step();
	check(player.hearts == 3 && player.onGround, fileName + ": the player is not safe there");
	tap(GLFW_KEY_F5);
	writeAll(fileName.c_str(), readAll("savegame.txt"));
	toMenu();
	check(click("Load game"), "no load button"); waitForScene(); step();
	check(gameState == PLAYING, fileName + " does not load");
	std::cout << fileName << ": task " << currentTask + 1 << ", " << getTaskTitle() << ", at " << player.node->position.x << " " << player.node->position.y << " " << player.node->position.z << std::endl;
	for (int i = 0; i < 120 && getHint() != hint; i++) { key(GLFW_KEY_W, true); step(); }		// the player looks to the goal
	releaseKeys();
	check(getHint() == hint, fileName + ": E does not work after some steps forward, but '" + getHint() + "'");
	tap(GLFW_KEY_E);
}

static void testPreparedGames()
{
	startScene(CAMP);
	const char* names[] = { "Red flag", "Blue flag", "Golden flag" };
	const char* files[] = { "1_red_flag.txt", "2_blue_flag.txt", "3_golden_flag.txt" };
	for (int task = TASK_RED_FLAG; task <= TASK_GOLDEN_FLAG; task++)
	{
		glm::vec3 flag = scene->find(names[task])->getWorldPosition();
		// 4.5 m away, with a free way to the flag
		glm::vec3 p(1000);
		for (float angle = 0; angle < 360 && p.x > 900; angle += 10)
		{
			glm::vec3 way(std::cos(glm::radians(angle)), 0, std::sin(glm::radians(angle)));
			bool isFree = true;
			for (float distance = 3.0f; distance <= 4.5f; distance += 0.25f)
			{
				glm::vec3 q = onGround(flag.x + distance * way.x, flag.z + distance * way.z);
				q.y = std::max(q.y, 0.201f);		// the last island of the lagoon is a model
				if (surfaceAt(q, 0.05f) < q.y - 0.1f || std::abs(q.y - flag.y) > 3.3f || !isFreePlace(q)) isFree = false;
			}
			if (isFree) { p = onGround(flag.x + 4.5f * way.x, flag.z + 4.5f * way.z); p.y = std::max(p.y, 0.201f); }
		}
		check(p.x < 900, std::string("no free way to the ") + names[task]);
		if (p.x > 900) return;
		placeLookingAt(p, flag);
		saveForPresentation(files[task], std::string("E: take ") + names[task]);
		check(currentTask == task + 1, std::string(names[task]) + " was not taken");
	}
	glm::vec3 keyPlace = scene->find("Key")->getWorldPosition(), door = scene->find("Door")->getWorldPosition();
	place(onGround(keyPlace.x + 1.2f, keyPlace.z)); step(0.001); tap(GLFW_KEY_E);
	check(hasItem(KEY), "the key was not taken");
	placeLookingAt(onGround(door.x + 0.6f, door.z + 5.0f), door + glm::vec3(0.6f, 0, 0));
	saveForPresentation("4_chefs_door.txt", "E: use the key");
	check(doorOpen, "the door does not open");

	for (int i = 0; i < 2000 && gameState != STORY; i++) step();
	tap(GLFW_KEY_ENTER);
	for (int item = FIRST_INGREDIENT; item <= LAST_INGREDIENT; item++)
	{
		glm::vec3 there = scene->find(ITEMS[item].name)->getWorldPosition();
		for (float angle = 0; angle < 360 && !hasItem(item); angle += 15)
			for (float distance : { 0.8f, 1.3f, 1.7f })
			{
				glm::vec3 p(there.x + distance * std::cos(glm::radians(angle)), 0.001f, there.z + distance * std::sin(glm::radians(angle)));
				if (!isInHouse(p) || !isFreePlace(p) || hasItem(item)) continue;
				place(p); player.hearts = 3; step(0.001); tap(GLFW_KEY_E);
			}
		check(hasItem(item), std::string("not taken: ") + ITEMS[item].name);
	}
	chefWaitTime = 6;		// a little time to look around before Chef comes
	placeLookingAt(glm::vec3(0, 0.001f, 2.5f), glm::vec3(0));
	saveForPresentation("5_at_the_table.txt", std::string("E: put ") + ITEMS[heldItem].name + " on the table. I: choose another one");
	check(currentTask == TASK_RECIPE, "the recipe is not the task");
}

// ---------- R49, R72, R85, R86: many scene changes, no growing memory

static void testScenes(int count)
{
	// The two scenes need different amounts of memory, so compare the highest value of the second quarter with that of the last one
	long before = 0, after = 0;
	for (int i = 0; i < count; i++)
	{
		startScene(i % 3 == 0 ? KITCHEN : CAMP, i % 2);
		for (int k = 0; k < 5; k++) step();
		if (i % 7 == 0) { drawing = true; step(); drawing = false; }
		if (i >= count / 4 && i < count / 2) before = std::max(before, getMemory());
		if (i >= count * 3 / 4) after = std::max(after, getMemory());
		if (i % 25 == 0) std::cout << "scene " << i << ": " << getMemory() / 1024 << " MB" << std::endl;
	}
	std::cout << count << " scenes, highest memory in the second quarter " << before / 1024 << " MB, in the last quarter " << after / 1024 << " MB" << std::endl;
	check(after - before < 12 * 1024, "the memory grows");
}

// ---------- R68 to R73, R89: windows of every size in every state

static void toState(GameState wanted)
{
	if (wanted == MENU) { toMenu(); return; }
	startScene(random() % 2 ? CAMP : KITCHEN);
	step();
	if (wanted == LOADING) { toMenu(); click(SCENES[CAMP]); }
	if (wanted == STORY) { toMenu(); click(SCENES[KITCHEN]); waitForScene(); }
	if (wanted == INVENTORY) { for (int i = RED_FLAG; i <= LAST_INGREDIENT; i++) addItem(i); tap(GLFW_KEY_I); }
	if (wanted == PAUSED) tap(GLFW_KEY_ESCAPE);
	if (wanted == LOST) { player.hearts = 0; step(); }
	if (wanted == WON) { currentTask = TASKS_DONE; taskWasChanged = true; gameState = WON; step(); }
	check(gameState == wanted, "state " + std::to_string(wanted) + " was not reached");
}

// What happens at each flag and catapult, in each task, with E and by touching?
static void testFlagsAndCatapults()
{
	for (int task = TASK_RED_FLAG; task <= TASK_CABIN; task++)
		for (int flag = RED_FLAG; flag <= GOLDEN_FLAG; flag++)
			for (bool withKey : { true, false })
			{
				startScene(CAMP); hideEnemies(); hideTraps();
				setTask(task); for (int i = 0; i < task && i < 3; i++) { addItem(i); scene->find(ITEMS[i].name)->visible = false; }
				glm::vec3 pole = scene->find(ITEMS[flag].name)->getWorldPosition();
				auto standAt = [&](float x, float z) { glm::vec3 p = onGround(x, z); p.y = std::max(p.y, 0.201f); place(p); step(); };
				standAt(pole.x + (withKey ? 2.0f : 0.9f), pole.z);
				if (withKey) { pressOnce(GLFW_KEY_E); step(); }
				check(currentTask == task + (task == flag), "flag " + std::to_string(flag + 1) + (withKey ? " with E" : " touched") + " in task " + std::to_string(task + 1) + ": now task " + std::to_string(currentTask + 1));
				check(hasItem(flag) == (flag <= task && !(task == TASK_CABIN && flag > 2)), "the wrong flag is in the inventory");

				if (player.flightTime > 0) { check(flag < task, "thrown away too early"); continue; }		// E was close enough to the catapult

				// Its catapult works if the flag was taken now or before
				glm::vec3 c = scene->find("Catapult " + std::to_string(flag + 1))->position;
				standAt(c.x + 1.8f, c.z); check((getHint().find("catapult") != std::string::npos) == (flag < currentTask), "wrong hint at catapult " + std::to_string(flag + 1) + " in task " + std::to_string(currentTask + 1) + ": '" + getHint() + "', player at " + std::to_string(player.node->position.x) + " " + std::to_string(player.node->position.y) + " " + std::to_string(player.node->position.z) + ", catapult at " + std::to_string(c.x) + " " + std::to_string(c.y) + " " + std::to_string(c.z) + " started in task " + std::to_string(task + 1) + (withKey ? " with E" : " by touch"));
				pressOnce(GLFW_KEY_E); step();
				check((player.flightTime > 0) == (flag < currentTask), "catapult " + std::to_string(flag + 1) + " in task " + std::to_string(currentTask + 1) + ": flies " + std::to_string(player.flightTime > 0));
			}
}

// The gates of the lagoon and the mountain are closed until it is their turn, and nobody can jump over them
static void testGates(unsigned seed)
{
	std::mt19937 random(seed);
	for (int task = TASK_RED_FLAG; task <= TASK_CABIN; task++)
		for (int trail : { ALLEY_1, LAGOON_PATH, MOUNTAIN_1 })
		{
			int opens = trail == ALLEY_1 ? TASK_RED_FLAG : trail == LAGOON_PATH ? TASK_BLUE_FLAG : TASK_GOLDEN_FLAG;
			startScene(CAMP); hideEnemies(); hideTraps(); setTask(task); step();
			int passed = 0;
			for (int attempt = 0; attempt < 12; attempt++)
			{
				glm::vec3 start = getTrailPlace(trail, -5, -3.0f + random() % 7), end = getTrailPlace(trail, 6, -3.0f + random() % 7);
				start.y = std::max(getGroundHeight(start.x, start.z), 0.0f) + 0.01f;
				if (!isFreePlace(start)) continue;
				player.hearts = 3; placeLookingAt(start, end); step();
				if (glm::distance(start, getTrailPlace(trail, 0.5f, 0)) < 5.8f) check((getHint().find("still closed") != std::string::npos) == (task < opens), "wrong hint at a gate");
				key(GLFW_KEY_W, true); key(GLFW_KEY_LEFT_SHIFT, attempt % 2);
				float farthest = -100;
				for (int i = 0; i < 240; i++)
				{
					if (random() % 12 == 0) tap(GLFW_KEY_SPACE);
					if (i % 20 == 0) { int side = random() % 6; key(GLFW_KEY_A, side == 0); key(GLFW_KEY_D, side == 1); }
					step();
					glm::vec3 q = player.node->position, middle = getTrailPlace(trail, getPlaceOnTrail(trail, q), 0);
					if (glm::distance(glm::vec2(q.x, q.z), glm::vec2(middle.x, middle.z)) < 5.0f) farthest = std::max(farthest, getPlaceOnTrail(trail, q));
				}
				releaseKeys();
				passed += farthest > 1.6f;
			}
			check(task < opens ? passed == 0 : passed > 6, "gate of trail " + std::to_string(trail) + " in task " + std::to_string(task + 1) + ": passed " + std::to_string(passed) + " of 12 times");
		}
}

// Nobody gets around the closed gate of the lagoon: along the outside of its walls, then with a jump to the first platform
static void testAroundGate()
{
	for (int side = -1; side <= 1; side += 2)
		for (float jumpFrom : { 33.0f, 35.0f, 36.0f, 37.0f, 38.0f })
			for (float to : { 40.5f, 43.0f, 46.0f })
			{
				startScene(CAMP); hideEnemies(); step();
				glm::vec3 start = onGround(jumpFrom, 10 + side * (7.0f + 0.4f * (jumpFrom - 33)));
				if (!isFreePlace(start)) continue;
				placeLookingAt(start, glm::vec3(to, 0, 10 + side * 7)); step();
				key(GLFW_KEY_LEFT_SHIFT, true); key(GLFW_KEY_W, true); tap(GLFW_KEY_SPACE);
				for (int i = 0; i < 150; i++)
				{
					step();
					glm::vec3 q = player.node->position;
					if (i == 28) tap(GLFW_KEY_SPACE);
					if (q.x > to - 1) { glm::vec3 d = glm::normalize(glm::vec3(41, 0, 10) - glm::vec3(q.x, 0, q.z)); camera.viewDirection = d; camera.right = glm::cross(d, glm::vec3(0, 1, 0)); }
					check(!(q.x > 38.5f && player.onGround && std::abs(q.z - 10) < 5), "around the closed gate of the lagoon, jump from " + std::to_string(jumpFrom) + " to " + std::to_string(to));
				}
				releaseKeys();
			}
	check(scene->find("Bars 2")->visible, "the gate of the lagoon is open");
}

// Nothing can be taken through a wall: from every free place in reach, the way from the chest to the item is free
static void testReach()
{
	for (int s : { CAMP, KITCHEN })
	{
		startScene(s); hideEnemies();
		for (int item = RED_FLAG; item <= LAST_INGREDIENT; item++)
		{
			Node* node = scene->find(ITEMS[item].name);
			if (node == nullptr) continue;
			glm::vec3 goal = node->getWorldPosition(); if (item <= GOLDEN_FLAG) goal.y -= 1.5f;
			std::vector<Triangle> triangles;
			std::function<void(const Node&)> visit = [&](const Node& n)
			{
				if (&n == node || &n == player.node || n.name == "Enemies") return;
				if (n.solid == SOLID) addTriangles(n, { goal - glm::vec3(4), goal + glm::vec3(4) }, triangles);
				for (auto& c : n.children) visit(*c);
			};
			visit(*scene);
			int looked = 0, blocked = 0;
			float reach = item <= GOLDEN_FLAG ? 3.5f : 1.9f;
			for (float x = -reach; x <= reach; x += 0.1f) for (float z = -reach; z <= reach; z += 0.1f)
			{
				if (x * x + z * z >= reach * reach) continue;
				glm::vec3 p = onGround(goal.x + x, goal.z + z); if (s == CAMP) p.y = std::max(p.y, 0.21f);
				if (!isFreePlace(p)) continue;
				if (s == KITCHEN && (std::abs(p.x) > 38.5f || p.z > 8.5f || p.z < -26.6f)) continue;		// behind the outer walls
				looked++;
				glm::vec3 from = p + glm::vec3(0, 1.5f, 0), way = goal + glm::vec3(0, 0.1f, 0) - from;
				for (const Triangle& t : triangles)
				{
					glm::vec3 e1 = t.b - t.a, e2 = t.c - t.a, q = glm::cross(way, e2); float d = glm::dot(e1, q);
					if (std::abs(d) < 1e-7f) continue;
					glm::vec3 r = from - t.a; float u = glm::dot(r, q) / d; glm::vec3 w = glm::cross(r, e1); float v = glm::dot(way, w) / d, k = glm::dot(e2, w) / d;
					bool isPole = item <= GOLDEN_FLAG && glm::length(glm::vec2((from + way * k).x - goal.x, (from + way * k).z - goal.z)) < 0.4f;
					if (!isPole && u >= 0 && v >= 0 && u + v <= 1 && k > 0.02f && k < 0.9f) { blocked++; if (blocked <= 3) std::cout << "    from " << p.x << " " << p.y << " " << p.z << " something is in the way at " << (from + way * k).x << " " << (from + way * k).y << " " << (from + way * k).z << std::endl; break; }
				}
			}
			std::cout << ITEMS[item].name << ": " << looked << " places in reach, " << blocked << " behind something" << std::endl;
			check(looked > 20, std::string("too few places around ") + ITEMS[item].name);
			check(blocked == 0, std::string(ITEMS[item].name) + " can be taken through something from " + std::to_string(blocked) + " places");
		}
	}
}

// F5 and F9 work while playing, in the inventory and in the pause
static void testSaveKeys()
{
	for (GameState state : { PLAYING, INVENTORY, PAUSED, STORY })
	{
		startScene(CAMP); hideEnemies(); hideTraps();
		glm::vec3 there = onGround(3, 30); place(there); step();
		if (state == INVENTORY) tap(GLFW_KEY_I);
		if (state == PAUSED) tap(GLFW_KEY_ESCAPE);
		if (state == STORY) gameState = STORY;
		check(gameState == state, "wrong state before saving");
		messageTime = 0; tap(GLFW_KEY_F5);
		check(gameState == state && messageTime > 0, "no message after saving");
		gameState = PLAYING; place(onGround(-6, 40)); step();
		if (state == INVENTORY) tap(GLFW_KEY_I);
		if (state == PAUSED) tap(GLFW_KEY_ESCAPE);
		if (state == STORY) gameState = STORY;
		tap(GLFW_KEY_F9); while (gameState == LOADING) step(); step();
		check(glm::distance(player.node->position, there) < 0.3f, "F9 did not bring back the saved place");
	}
}

// The recipe can always be finished, no matter where the last ingredient was and where Chef is
static void testRecipe(unsigned seed)
{
	for (int item = FIRST_INGREDIENT; item <= LAST_INGREDIENT; item++)
	{
		toMenu();
		Result r = playRecipe((seed + item) % 2, item, 100 * seed + item);
		std::cout << "last " << ITEMS[item].name << ": " << (r.won ? "won" : "NOT WON ") << r.problem << ", " << (int)r.seconds << " s, deaths " << r.deaths << std::endl;
		check(r.won, "the recipe was not finished: " + r.problem);
		step();
		if (r.won) click("Main menu (Enter)");
	}
}

// Is there anything outside of the walls from which somebody could jump over them, and so miss the traps?
static void testShortcuts()
{
	startScene(CAMP);
	std::map<std::string, int> found; int looked = 0;
	const float WALL = 10.4f, JUMP = 3.4f;
	std::function<void(const Node&, const std::string&)> visit = [&](const Node& n, const std::string& path)
	{
		if (n.name == "Wall" || n.name == "CaveRoof" || &n == enemies) return;
		std::vector<Triangle> triangles;
		if (n.solid != WALK_THROUGH) addTriangles(n, { glm::vec3(-10000), glm::vec3(10000) }, triangles);
		for (const Triangle& t : triangles)
		{
			if (std::abs(t.normal.y) < 0.57f) continue;		// nobody can stand there
			for (glm::vec3 p : { t.a, t.b, t.c, (t.a + t.b + t.c) / 3.0f })
			{
				// The closest trail that has walls
				float closest = 1000, height = 0;
				for (int trail = ALLEY_1; trail <= MOUNTAIN_3; trail++)
				{
					float length = glm::distance(getTrailPlace(trail, 0, 0), glm::vec3(TRAILS[trail].endX, getTrailPlace(trail, 0, 0).y, TRAILS[trail].endZ));
					float along = glm::clamp(getPlaceOnTrail(trail, p), 0.0f, length);
					glm::vec3 middle = getTrailPlace(trail, along, 0);
					float d = glm::distance(glm::vec2(p.x, p.z), glm::vec2(middle.x, middle.z));
					if (d < closest) { closest = d; height = middle.y; }
				}
				looked++;
				// A double jump with sprint goes at most 9 m far, and less if it also has to go up. The walls are 5.5 m from the middle
				if (closest < 5.5f + 9.0f && p.y > height + WALL - JUMP) found[path + n.name + " near " + std::to_string((int)p.x) + " " + std::to_string((int)p.z)]++;
			}
		}
		for (auto& c : n.children) visit(*c, n.name + "/");
	};
	visit(*environment, "");
	// The ground itself
	for (float x = -260; x < 200; x += 1.0f) for (float z = -260; z < 60; z += 1.0f)
	{
		float d = getTrailDistance(glm::vec2(x, z));
		if (d > 6.5f && d < 14.5f && getTerrainHeight(x, z) > getTrailHeight(glm::vec2(x, z)) + WALL - JUMP) found["ground near " + std::to_string((int)x / 10 * 10) + " " + std::to_string((int)z / 10 * 10)]++;
	}
	for (auto& f : found) check(false, "a way over the wall from " + f.first);
	std::cout << looked << " places looked at, " << found.size() << " of them are too high and too close to a wall" << std::endl;
}

// The mountains are not too steep to walk on, the trails are flat across and not steep, and water is all around
static void testTerrain()
{
	startScene(CAMP);
	float steepest = 0, steepestTrail = 0; glm::vec2 where(0), whereTrail(0); int count[10] = {};
	for (float x = -298; x < 298; x += 0.93f)
		for (float z = -298; z < 298; z += 0.93f)
		{
			float h = getTerrainHeight(x, z);
			if (h < WATER_LEVEL - 0.6f) continue;
			float slope = glm::length(glm::vec2(getTerrainHeight(x + 0.1f, z) - getTerrainHeight(x - 0.1f, z), getTerrainHeight(x, z + 0.1f) - getTerrainHeight(x, z - 0.1f))) / 0.2f;
			float angle = glm::degrees(std::atan(slope));
			count[std::min(9, (int)(angle / 10))]++;
			if (angle > steepest) { steepest = angle; where = glm::vec2(x, z); }
			bool shore = (x > 30 && z > -20) || z > 30;
			if (!shore && getTrailDistance(glm::vec2(x, z)) < 5 && angle > steepestTrail) { steepestTrail = angle; whereTrail = glm::vec2(x, z); }
			check(std::max(std::abs(x), std::abs(z)) < 295, "land at the end of the world");
		}
	std::cout << "steepest place " << steepest << " degrees at " << where.x << " " << where.y << ", on a trail " << steepestTrail << " at " << whereTrail.x << " " << whereTrail.y << "; places per 10 degrees:";
	for (int n : count) std::cout << " " << n;
	std::cout << std::endl;
	check(steepest < 55, "the ground is too steep");
	check(steepestTrail < 15, "a trail is too steep");
}

static void testSizes()
{
	static const int SIZES[][2] = { { 1280, 720 }, { 1, 1 }, { 2, 900 }, { 1900, 3 }, { 320, 240 }, { 640, 480 }, { 800, 800 }, { 1024, 768 }, { 1920, 1080 }, { 600, 1000 }, { 0, 0 }, { 0, 500 }, { 500, 0 }, { 1280, 720 } };
	for (int s = MENU; s <= WON; s++)
	{
		toState((GameState)s);
		for (auto& size : SIZES)
		{
			if (size[0] >= 300 && size[1] >= 200) resizeWindow(size[0], size[1]); else resize(size[0], size[1]);
			drawing = true; step(); if (gameState == s) step(); drawing = false;
			if (s != LOADING) check(gameState == s, "a new size changes the state");
			check(window.getWidth() == size[0] && window.getHeight() == size[1], "wrong window size");
		}
		resizeWindow(1280, 720); step();
	}
}

static void testLong(int seconds)
{
	if (getenv("DRAW_ALL")) resizeWindow(320, 200);		// small pictures are drawn faster
	startScene(CAMP);
	long first = 0, last = 0;
	for (long i = 0; i < seconds * 60L; i++)
	{
		player.hearts = 3;
		if (i % 97 == 0) key(GLFW_KEY_W, i % 2 == 0);
		if (i % 131 == 0) key(GLFW_KEY_LEFT, i % 2 == 0);
		if (i % 61 == 0) tap(GLFW_KEY_SPACE);
		step();
		if (i == seconds * 15L) first = getMemory();
		if (i == seconds * 45L) last = getMemory();
		if (getenv("VERBOSE") && i % (seconds * 6L) == 0) std::cout << i / 60 << " s: " << getMemory() << " KB, draws " << frameCount << std::endl;
	}
	std::cout << seconds << " s of one game, state " << gameState << ": memory after a quarter " << first / 1024 << " MB, at the end " << getMemory() / 1024 << " MB, game time " << gameTime << std::endl;
	// The driver takes some memory for its first pictures, once. A leak grows all the time, also in the last quarter
	check(getMemory() - (seconds >= 400 ? last : first) < 5 * 1024, "the memory grows");
}


// ---------- bugs that the code review found

// The flags in the inventory have their models in both scenes, also after loading and after a new try
static void testItemModels()
{
	auto checkModels = [](const char* when) { for (int item : inventory) check(getModel(ITEMS[item].file, ITEMS[item].textures)->mesh != nullptr, std::string(ITEMS[item].name) + " has no model " + when); };
	startScene(CAMP);
	for (int i = RED_FLAG; i <= KEY; i++) addItem(i);
	setTask(TASK_CABIN); hideEnemies(); hideTraps();
	place(onGround(14.3f, -0.2f)); step();
	for (int i = 0; i < 3 && !doorOpen; i++) tap(GLFW_KEY_E);
	check(doorOpen, "the door does not open");
	for (int i = 0; i < 600 && gameState == PLAYING; i++) step();
	waitForScene(); tap(GLFW_KEY_ENTER);
	check(currentScene == KITCHEN && gameState == PLAYING && hasItem(GOLDEN_FLAG), "not in the house with the flags");
	checkModels("after walking in");
	pressOnce(GLFW_KEY_F5); step(); pressOnce(GLFW_KEY_F9); waitForScene(); step(); checkModels("after F9");
	player.hearts = -1; step(); step(); click("Try again from the last checkpoint"); waitForScene(); step(); checkModels("after a new try");
}

// A player who still blinks after a hit is not hidden during the whole flight
static void testFlightBlinking()
{
	startScene(CAMP);
	for (int n = 0; n < 24; n++)
	{
		hideEnemies(); setTask(TASK_BLUE_FLAG);
		glm::vec3 p = scene->find("Catapult 1")->position + glm::vec3(0, 0, -2.4f); p.y = getGroundHeight(p.x, p.z) + 0.001f;
		place(p); player.hearts = 3; player.invulnerableTime = 1.5f;
		for (int i = 0; i < 3 + n; i++) step();
		tap(GLFW_KEY_E);
		int hidden = 0, all = 0;
		while (player.flightTime > 0 && all < 1000) { all++; hidden += !player.node->find("Body")->visible; step(); }
		check(all > 250 && hidden < 45, "the player is hidden in " + std::to_string(hidden) + " of " + std::to_string(all) + " frames of the flight");
	}
}

// Moving the mouse while a window is open does not turn the camera later
static void testMouseJump()
{
	startScene(CAMP); hideEnemies(); place(onGround(0, 28)); mouse(300, 300); step(); step();
	glm::vec3 before = camera.viewDirection;
	tap(GLFW_KEY_ESCAPE); mouse(900, 300); step(); mouseButton(GLFW_MOUSE_BUTTON_RIGHT, true); step();
	tap(GLFW_KEY_ESCAPE); step(); step();
	check(glm::dot(glm::normalize(before), glm::normalize(camera.viewDirection)) > 0.999f, "the camera jumps after a window was closed");
	mouse(960, 300); step(); step();
	check(glm::dot(glm::normalize(before), glm::normalize(camera.viewDirection)) < 0.999f, "the right button does not turn the camera any more");
	mouseButton(GLFW_MOUSE_BUTTON_RIGHT, false);
}

// The long tree of the scene stays on the screen and has a scroll bar
static void testTree()
{
	startScene(CAMP); hideEnemies(); hideTraps();
	for (const char* n : { "Scene", "Environment", "Plants" }) { for (int i = 0; i < 40; i++) step(); check(click(n), std::string("no line in the tree: ") + n); }
	for (int i = 0; i < 40; i++) step();
	bool scrollBar = false;
	for (ImGuiWindow* w : ImGui::GetCurrentContext()->Windows)
		if (w->WasActive && std::string(w->Name).find("Info") == 0) { scrollBar = scrollBar || w->ScrollbarY; check(w->Pos.y + w->Size.y <= window.getHeight() + 1, std::string("ends below the screen: ") + w->Name); }
	check(scrollBar, "the tree has no scroll bar");
}

// Chef comes closer also when the player stands on high furniture that is hollow
static void testHighPlayer()
{
	startScene(KITCHEN); hideTraps();
	for (glm::vec3 p : { glm::vec3(-9.5f, 3.002f, -25.9f), glm::vec3(9.5f, 3.002f, -25.9f), glm::vec3(-38.2f, 2.9f, -17.0f), glm::vec3(-9.5f, 0.002f, -24.0f) })
	{
		Node* chef = enemies->find("Chef"); chef->position = glm::vec3(0, 0, 4); chefWaitTime = 0; place(p);
		glm::vec3 old = chef->position; float way = 0;
		for (int i = 0; i < 180; i++) { player.hearts = 3; step(); way += glm::distance(old, chef->position); old = chef->position; }
		check(way > 5, "Chef walks only " + std::to_string(way) + " m to a player at " + std::to_string(p.x) + " " + std::to_string(p.y) + " " + std::to_string(p.z));
	}
}

// Chef rests for 2 seconds after every hit
static void testLadle()
{
	startScene(KITCHEN); hideTraps();
	Node* chef = enemies->find("Chef"); glm::vec3 p(3, 0.001f, 5);
	double last = -100; int hits = 0; float hearts = 3; player.hearts = 3;
	for (int i = 0; i < 60 * 12; i++)
	{
		place(p); player.invulnerableTime = 0; player.hearts = 3; hearts = 3;
		if (i == 0) chef->position = p + glm::vec3(1.1f, -0.001f, 0);
		step();
		if (player.hearts < hearts) { check(simulatedTime - last > 1.9, "Chef hits again after " + std::to_string(simulatedTime - last) + " s"); last = simulatedTime; hits++; }
	}
	check(hits >= 5 && hits <= 7, "hits in 12 s: " + std::to_string(hits));
}

// Hard changes of the state: scenes, loading, new tries, at every bad moment
static void testStates(unsigned seed)
{
	std::mt19937 random(seed);
	startScene(CAMP, seed % 2);
	pressOnce(GLFW_KEY_F5); std::string campSave = readAll("savegame.txt");
	startScene(KITCHEN, seed % 2);
	for (int i = FIRST_INGREDIENT; i <= LAST_INGREDIENT; i += 2) { scene->find(ITEMS[i].name)->visible = false; addItem(i); }
	step(); pressOnce(GLFW_KEY_F5); std::string kitchenSave = readAll("savegame.txt");
	int counts[9] = {};
	for (int n = 0; n < (getenv("N") ? atoi(getenv("N")) : 220); n++)
	{
		if (gameState == LOADING) waitForScene();
		if (gameState == STORY) { if (n % 2) tap(GLFW_KEY_ENTER); else click("Let's go! (Enter)"); }
		if (gameState == MENU) { click(SCENES[1 + random() % 2]); waitForScene(); tap(GLFW_KEY_ENTER); }
		step();
		if (gameState != PLAYING) { if (gameState == LOST) { click("Try again from the last checkpoint"); } else toMenu(); continue; }
		int what = random() % 9; counts[what]++;
		writeAll("savegame.txt", random() % 2 ? campSave : kitchenSave);
		switch (what)
		{
		case 0: pressOnce(GLFW_KEY_F9); break;
		case 1: if (!inventory.empty()) holdItem(inventory[random() % inventory.size()]); pressOnce(GLFW_KEY_F9); break;
		case 2: tap(GLFW_KEY_ESCAPE); step(); click("Load game"); break;
		case 3: tap(GLFW_KEY_ESCAPE); step(); click("Main menu"); step(); click(SCENES[1 + random() % 2]); break;
		case 4: for (int k = 0; k < 6; k++) { player.hearts = -1; step(); if (gameState != LOST) { check(false, "not lost"); break; } step(); click("Try again from the last checkpoint"); waitForScene(); step(); } break;
		case 5: player.hearts = -1; step(); step(); click("Load game"); break;
		case 6: if (currentScene == CAMP) { setTask(TASK_CABIN); doorOpen = true; for (int k = 0; k < (int)(random() % 90); k++) step(); pressOnce(GLFW_KEY_F9); } break;		// while the door turns
		case 7: if (currentScene == CAMP) { setTask(1 + random() % 3); throwPlayer(player.node->position); for (int k = 0; k < (int)(random() % 200); k++) step(); if (random() % 2) { pressOnce(GLFW_KEY_F5); step(); } pressOnce(GLFW_KEY_F9); } break;	// in the air
		case 8: if (currentScene == KITCHEN) { setTask(TASK_RECIPE); if (placedIngredients == 0) for (int i = FIRST_INGREDIENT; i <= LAST_INGREDIENT; i++) if (!hasItem(i)) addItem(i); place(glm::vec3(0, 0.001f, 0.6f)); step(); tap(GLFW_KEY_I); step();
			for (int k = 0; k < 4 && gameState == INVENTORY; k++) { click(std::string("##") + ITEMS[random() % 3 ? recipe[placedIngredients] : LAST_INGREDIENT].name); click("Use"); if (gameState == PLAYING) tap(GLFW_KEY_I); step(); }
			if (gameState == INVENTORY) tap(GLFW_KEY_I);
			pressOnce(random() % 2 ? GLFW_KEY_F5 : GLFW_KEY_F9); } break;
		}
		if (random() % 4 == 0) frame(5.0);
		for (int k = 0; k < 5; k++) step(random() % 3 == 0 ? 5.0 : 1 / 60.0);
	}
	std::cout << "states:"; for (int c : counts) std::cout << " " << c; std::cout << std::endl;
}

// ---------- places where a player gets in but not out again

// Can a body that stands here get at least 1.5 m away, in any of 16 directions, walking or with a double jump?
static bool isTrapped(glm::vec3 start, int rate)
{
	for (int jump = 0; jump < 2; jump++)
		for (int d = 0; d < 16; d++)
		{
			float angle = glm::radians(22.5f * d);
			glm::vec3 p = start, v(0); bool ground = true, again = true;
			for (int i = 0; i < rate * (jump + 1); i++)
			{
				if (jump && i == 0) v.y = 10;
				if (jump && i == rate * 2 / 5 && again) { v.y = 6; again = false; }
				v.x = 6.75f * std::cos(angle); v.z = 6.75f * std::sin(angle);
				moveBody(p, v, ground, 1.0f / rate);
				if (glm::length(glm::vec2(p.x - start.x, p.z - start.z)) > 1.5f || (currentScene == CAMP && p.y < WATER_LEVEL - 0.6f)) return false;
			}
		}
	return true;
}

// The same in the real game, where things move: presses random keys for 20 s
static bool isTrappedWithKeys(glm::vec3 start, glm::vec3 lastFree, int rate, std::mt19937& random)
{
	place(start, (float)(random() % 360));
	player.safePosition = lastFree;
	bool isTrapped = true;
	for (int i = 0; i < 40 && isTrapped; i++)
	{
		for (int k : { GLFW_KEY_W, GLFW_KEY_A, GLFW_KEY_S, GLFW_KEY_D }) key(k, random() % 5 < 2);
		key(GLFW_KEY_LEFT_SHIFT, random() % 2);
		int jump = random() % 3 ? rate / 10 : -1, again = jump + rate / 5 + random() % (rate / 4);
		for (int k = 0; k < rate / 2 && isTrapped; k++)
		{
			player.hearts = 3;
			key(GLFW_KEY_SPACE, jump >= 0 && (k == jump || k == jump + 1 || k == again || k == again + 1));
			step(1.0 / rate);
			glm::vec3 p = player.node->position;
			isTrapped = glm::length(glm::vec2(p.x - start.x, p.z - start.z)) < 1.5f;
		}
	}
	releaseKeys();
	return isTrapped;
}

// The same for somebody who holds one direction and hammers Space. After at most 4 s the player must be away, or on free ground again
static bool isTrappedWhileJumping(glm::vec3 start, glm::vec3 lastFree, std::mt19937& random)
{
	for (int k : { GLFW_KEY_W, GLFW_KEY_A, GLFW_KEY_S, GLFW_KEY_D })
	{
		place(start, (float)(random() % 360));
		player.safePosition = lastFree;
		int every = 10 + random() % 45;
		bool isTrapped = true;
		key(k, true);
		for (int i = 0; i < 240 && isTrapped; i++)
		{
			player.hearts = 3;
			key(GLFW_KEY_SPACE, i % every < 3);
			step(1.0 / 60);
			glm::vec3 p = player.node->position;
			isTrapped = glm::length(glm::vec2(p.x - start.x, p.z - start.z)) < 0.5f && !(player.onGround && getOverlap(p) < 0.001f);
		}
		releaseKeys(); step();
		if (isTrapped) return true;
	}
	return false;
}

// Round 10 found this gap between a torch and the wall of the mountain. Every small jump started the time of the rescue again
static void testWedged(unsigned seed)
{
	startScene(CAMP); hideEnemies();
	std::mt19937 random(seed);
	glm::vec3 gap(69.6769f, 21.9604f, -86.587f), free = onGround(71.7856f, -91.5373f);
	check(getOverlap(gap) > 0.001f, "nothing holds the player in the gap, so this test needs another place");
	for (int i = 0; i < 25; i++) check(!isTrappedWhileJumping(gap, free, random), "held between the torch and the wall");

	// The rescue must not move somebody who only runs against a wall or jumps there
	for (int k = 0; k < 20; k++)
	{
		float angle = 6.283f * (random() % 1000) / 1000;
		place(onGround(71.8f, -88.0f), glm::degrees(angle));
		glm::vec3 last = player.safePosition = player.node->position;
		key(GLFW_KEY_W, true);
		for (int i = 0; i < 300; i++)
		{
			key(GLFW_KEY_SPACE, k % 2 && i % 40 < 3);
			step(1.0 / 60);
			bool wasFree = getOverlap(last) < 0.001f;		// some runs end in the gap, then the rescue is right
			check(!wasFree || glm::distance(player.node->position, last) < 0.6f, "the rescue moved a free player");
			last = player.node->position;
		}
		releaseKeys(); step();
	}
}

// Is a place inside the box around a model?
static bool isInBox(const Node& node, glm::vec3 place)
{
	glm::vec3 p = glm::vec3(glm::inverse(node.getWorldMatrix()) * glm::vec4(place, 1)), low(1e6f), high(-1e6f);
	for (const Vertex& v : node.model->mesh->vertices) { low = glm::min(low, v.pos); high = glm::max(high, v.pos); }
	return p.x > low.x && p.x < high.x && p.y > low.y - 0.5f && p.y < high.y && p.z > low.z && p.z < high.z;
}

// The moving traps are hollow, but nobody can get in, so no test may start there
static bool isInSomeTrap(glm::vec3 place)
{
	for (auto& e : enemies->children)
	{
		Node* part = e->find("Part");
		if (part != nullptr && part->solid == MOVING && e->name != "Spinner" && isInBox(*part, place)) return true;
	}
	return false;
}

// Minimises the window at random moments, in the air, on moving things and beside Chef. The game must stand still and then go on
static void testMinimised(int sceneNumber, unsigned seed)
{
	std::mt19937 random(seed);
	std::vector<Node*> traps;
	auto start = [&] { startScene(sceneNumber, seed % 2); traps.clear(); for (auto& e : enemies->children) if (e->children.size() > 0) traps.push_back(e.get()); };
	start();
	int inTheAir = 0, onTraps = 0, tries = 400;
	for (int n = 0; n < tries; n++)
	{
		if (gameState != PLAYING) start();
		player.hearts = 3;
		glm::vec3 p = traps[random() % traps.size()]->getWorldPosition() + glm::vec3((int)(random() % 5) - 2.0f, 0, (int)(random() % 5) - 2.0f);
		p.y = surfaceAt(p + glm::vec3(0, 3, 0), 0) + 0.01f;
		if (p.y > -0.5f && isFreePlace(p)) place(p, (float)(random() % 360));
		key(GLFW_KEY_W, true); key(GLFW_KEY_SPACE, random() % 2 == 0);
		for (int i = random() % 40; i > 0 && gameState == PLAYING; i--) step(random() % 4 ? 1.0 / 60 : 0.1);
		if (gameState != PLAYING) { releaseKeys(); continue; }

		glm::vec3 position = player.node->position, velocity = player.velocity;
		float hearts = player.hearts; double time = gameTime;
		std::vector<glm::vec3> places;
		for (Node* t : traps) places.push_back(t->position + t->children[0]->position + t->children[0]->rotation);
		inTheAir += !player.onGround; onTraps += isMovingThingNear(position);
		resize(0, 0);
		for (int i = 0; i < 30; i++) { if (i % 7 == 3) { key(GLFW_KEY_SPACE, i % 2 == 0); key(GLFW_KEY_D, i % 2 == 0); } step(i == 20 ? 3600 : 1.0 / 60); }
		check(player.node->position == position && player.velocity == velocity && player.hearts == hearts && gameTime == time, "the player goes on while the window is minimised");
		for (size_t i = 0; i < traps.size(); i++) check(traps[i]->position + traps[i]->children[0]->position + traps[i]->children[0]->rotation == places[i], "a trap goes on while the window is minimised");
		resize(1280, 720); releaseKeys();
		for (int i = 0; i < 30 && gameState == PLAYING; i++) step(1.0 / 60);
		check(gameState != PLAYING || gameTime > time + 0.4, "the game does not go on");
	}
	std::cout << "scene " << sceneNumber << ": minimised " << tries << " times, " << inTheAir << " in the air, " << onTraps << " beside a moving trap" << std::endl;
}

// Walks and jumps at every solid object of a scene from all sides, and then tries to get away
static void testTrappedPlayer(int sceneNumber, unsigned part, unsigned parts, int tries)
{
	startScene(sceneNumber); hideEnemies();
	struct Thing { std::string name; glm::vec3 place; float size; };
	std::vector<Thing> things;
	std::function<void(const Node&)> visit = [&](const Node& n)
	{
		std::vector<Triangle> triangles;
		if (n.solid == SOLID && n.name.find("Wall") == std::string::npos && n.name.find("wall") == std::string::npos) addTriangles(n, { glm::vec3(-10000), glm::vec3(10000) }, triangles);
		if (!triangles.empty())
		{
			glm::vec3 low(1e6f), high(-1e6f);
			for (const Triangle& t : triangles) for (glm::vec3 p : { t.a, t.b, t.c }) { low = glm::min(low, p); high = glm::max(high, p); }
			glm::vec3 middle = (low + high) / 2.0f;
			if (high.x - low.x < 25 && high.z - low.z < 25) things.push_back({ n.name, middle, 0.5f * std::max(high.x - low.x, high.z - low.z) });
		}
		for (auto& c : n.children) visit(*c);
	};
	visit(*scene);

	std::mt19937 random(part + 1000 * tries);
	std::uniform_real_distribution<float> u(0, 1);
	int runs = 0, looked = 0, suspects = 0;
	for (size_t k = part % parts; k < things.size(); k += parts)
	{
		const Thing& thing = things[k]; looked++;
		for (int n = 0; n < tries; n++)
		{
			float angle = 6.283f * u(random), away = 1.0f + (thing.size + 4.0f) * u(random);
			glm::vec3 p = onGround(thing.place.x + away * std::cos(angle), thing.place.z + away * std::sin(angle)), start = p, v(0);
			bool isFree = (currentScene == KITCHEN || p.y > WATER_LEVEL) && !isInSomeTrap(p);
			for (int h = 0; h < 12 && isFree; h++) isFree = getOverlap(p + glm::vec3(0, 0.2f * h, 0)) < 0.001f;		// somebody could fall down to this place
			if (!isFree || getFreeDistance(p + glm::vec3(0, 2, 0), glm::vec3(0, -1, 0), 1.8f, 0.15f) < 1.8f) continue;
			int rate = u(random) < 0.7f ? 120 : 240;
			float aim = std::atan2(thing.place.z - p.z, thing.place.x - p.x) + (u(random) - 0.5f) * 1.2f;
			float speed = u(random) < 0.5f ? 6.75f : 4.5f, first = u(random) < 0.4f ? 9.0f : 0.5f * u(random), second = first + 0.1f + 0.9f * u(random);
			float release = u(random) < 0.5f ? 9.0f : 1.5f * u(random), turnAt = u(random) < 0.4f ? 1.2f * u(random) : 9.0f, turnTo = aim + 4.0f * (u(random) - 0.5f);
			bool ground = true, again = true, isWet = false;
			glm::vec3 lastFree = start;		// the same rule as in updatePlayer()
			for (int i = 0; i < 2.5f * rate && !isWet; i++)
			{
				float t = (float)i / rate, way = t > turnAt ? turnTo : aim, pace = t < release ? speed : 0;
				if (i == (int)(first * rate) && ground) v.y = 10;
				if (i == (int)(second * rate)) { if (ground) v.y = 10; else if (again) { v.y = 6; again = false; } }
				v.x = pace * std::cos(way); v.z = pace * std::sin(way);
				moveBody(p, v, ground, 1.0f / rate);
				if (ground && getOverlap(p) < 0.001f && p.y > WATER_LEVEL && isOnStillGround(p)) lastFree = p;
				isWet = currentScene == CAMP && p.y < WATER_LEVEL - 0.6f;
			}
			if (isWet) continue;
			runs++;
			if (isTrapped(p, rate) && isTrapped(start, rate)) { std::cout << "closed place: " << thing.name << " " << start.x << " " << start.z << std::endl; continue; }	// nobody can get in there
			if (isTrapped(p, rate) && ++suspects && (isTrappedWithKeys(p, lastFree, rate, random) || isTrappedWhileJumping(p, lastFree, random)))
			{
				std::ostringstream text;
				text << "trapped at the " << thing.name << " (" << thing.place.x << ", " << thing.place.z << "): place " << p.x << " " << p.y << " " << p.z << ", " << rate << " steps, start " << start.x << " " << start.z << ", aim " << aim << ", speed " << speed << ", jumps " << first << " " << second << ", release " << release << ", turn " << turnAt << " " << turnTo;
				check(false, text.str());
				break;		// the next object
			}
		}
	}
	std::cout << things.size() << " solid objects, " << looked << " of them tried with " << runs << " runs, " << suspects << " places tried with real keys" << std::endl;
}

// Moving traps are solid but hollow. Can one of them close around a player who stands in its way or runs against it?
static void testSwallowed(int sceneNumber, unsigned seed)
{
	startScene(sceneNumber, seed % 2);
	if (sceneNumber == KITCHEN) { enemies->find("Chef")->position.x += 1000; chefWaitTime = 1e6f; }
	std::mt19937 random(seed);
	std::uniform_real_distribution<float> u(0, 1);
	int looked = 0, inside = 0;
	for (auto& e : enemies->children)
	{
		Node* part = e->find("Part");
		if (part == nullptr || part->solid != MOVING) continue;
		for (int n = 0; n < 25; n++)
		{
			glm::mat4 turn = glm::rotate(glm::mat4(1.0f), e->rotation.y, glm::vec3(0, 1, 0));
			glm::vec3 p = e->position + glm::vec3(turn * glm::vec4(9.6f * u(random) - 4.8f, 0, 3.6f * u(random) - 1.8f, 0));
			bool onLagoon = sceneNumber == CAMP && e->position.x > 40 && e->position.z > -40;
			p.y = onLagoon ? 0.201f : getGroundHeight(p.x, p.z) + 0.001f;
			for (int i = 0; i < (int)(240 * u(random)); i++) step(1 / 60.0);		// any moment of the cycle
			glm::vec3 touched;
			if (!isFreePlace(p) || touchesObject(p, *part, touched) || isInSomeTrap(p)) continue;		// nobody starts inside it
			place(p, 360.0f * u(random));
			looked++;
			bool runs = u(random) < 0.6f;
			for (int i = 0; i < 300; i++)
			{
				player.hearts = 3;
				if (runs && i % 40 == 0) for (int k : { GLFW_KEY_W, GLFW_KEY_A, GLFW_KEY_S, GLFW_KEY_D }) key(k, random() % 5 < 2);
				step(1 / 60.0);
				if (i % 30 != 29) continue;
				glm::vec3 now = player.node->position, free = player.safePosition;
				if (!isTrapped(now, 120)) continue;
				inside++;
				releaseKeys();
				if (isTrappedWithKeys(now, free, 120, random))
					check(false, "swallowed by " + e->name + " (" + std::to_string(e->position.x) + " " + std::to_string(e->position.z) + ") at " + std::to_string(now.x) + " " + std::to_string(now.y) + " " + std::to_string(now.z) + ", started at " + std::to_string(p.x) + " " + std::to_string(p.z));
				break;
			}
			releaseKeys();
		}
	}
	std::cout << looked << " players at moving traps, " << inside << " times something was closed around them for a moment" << std::endl;
}

// Two saved games line by line. The arms and legs are left out: after loading, a step of the walk begins again
static void compareSaves(const std::string& a, const std::string& b, const std::string& what)
{
	std::istringstream x(a), y(b); std::string l, m; int bad = 0, line = 0;
	std::getline(x, l); std::getline(y, m);		// checksum
	while (std::getline(x, l))
	{
		if (!std::getline(y, m)) { check(false, what + ": shorter"); return; }
		line++;
		std::istringstream u(l), v(m); std::string s, t; bool same = true;
		while (u >> s) { if (!(v >> t)) { same = false; break; } if (s != t) { char* e; double p = strtod(s.c_str(), &e); if (*e) same = false; else if (std::abs(p - atof(t.c_str())) > 2e-3) same = false; } }
		if (!same && l.find("Arm\"") == std::string::npos && l.find("Leg\"") == std::string::npos && ++bad < 6) check(false, what + " line " + std::to_string(line) + ": [" + l + "] / [" + m + "]");
	}
}

// Save, play N frames, save; load the first save, play the same frames again: the second save must be the same
static void testReplay(unsigned seed)
{
	std::mt19937 random(seed);
	std::uniform_real_distribution<float> u(0, 1);
	const int keys[] = { GLFW_KEY_W, GLFW_KEY_W, GLFW_KEY_W, GLFW_KEY_A, GLFW_KEY_D, GLFW_KEY_S };
	int kinds[8] = {};
	for (int run = 0; run < 12; run++)
	{
		int scn = run % 2 ? KITCHEN : CAMP;
		startScene(scn, random() % 2);
		std::string what = "seed " + std::to_string(seed) + " run " + std::to_string(run);
		int kind = 0;
		if (scn == CAMP)
		{
			kind = random() % 5; kinds[kind]++;
			int task = random() % 3; setTask(task);
			const int trails[3][3] = { { ALLEY_1, ALLEY_2, ALLEY_3 }, { LAGOON, LAGOON, LAGOON }, { MOUNTAIN_1, MOUNTAIN_2, MOUNTAIN_3 } };
			int trail = trails[task][random() % 3];
			float along = 5 + u(random) * (task == 1 ? 170 : 75);
			glm::vec3 p = getTrailPlace(trail, along, task == 1 ? 0 : 6 * u(random) - 3);
			if (task == 1) { auto& pl = environment->find("Platforms")->children; Node* n = pl[random() % pl.size()].get(); p = n->position + glm::vec3(0, 0.3f, 0); }
			place(p + glm::vec3(0, 0.05f, 0), getTrailTurn(trail) + (random() % 2 ? 0 : 180));
			player.safePosition = p;
			if (kind == 1) { throwPlayer(p); }
			if (kind == 2) { setTask(TASK_CABIN); doorOpen = true; place(onGround(13, 2)); }
			if (kind == 3) { player.hearts = 0.5f; }
		}
		else
		{
			setTask(random() % 2 ? TASK_INGREDIENTS : TASK_RECIPE);
			for (int i = FIRST_INGREDIENT; i <= LAST_INGREDIENT; i++) if (random() % 3 == 0 || currentTask == TASK_RECIPE) { scene->find(ITEMS[i].name)->visible = false; addItem(i); }
			glm::vec3 p;
			do p = glm::vec3(u(random) * 70 - 35, 0.01f, u(random) * 32 - 24); while (getOverlap(p) > 0);
			place(p, u(random) * 360);
		}
		player.hearts = std::max(player.hearts, 0.5f);
		auto play = [&](std::mt19937 r, int n)
		{
			for (int i = 0; i < n; i++)
			{
				if (i % 20 == 0) { releaseKeys(); if (r() % 5) key(keys[r() % 6], true); if (r() % 3 == 0) key(GLFW_KEY_LEFT_SHIFT, true); }
				if (i % 23 == 5) key(GLFW_KEY_SPACE, true);
				if (i % 23 == 7) key(GLFW_KEY_SPACE, false);
				frame();
			}
			releaseKeys();
		};
		std::mt19937 before(random()), after(random());
		play(before, 5 + random() % 250);
		if (gameState != PLAYING) continue;
		frame();
		key(GLFW_KEY_F5, true); frame(); key(GLFW_KEY_F5, false);
		if (gameState != PLAYING) continue;
		std::string first = readAll("savegame.txt");
		std::mt19937 rng = randomNumbers;
		int n = 30 + random() % 300;
		frame(); play(after, n); frame();
		if (gameState != PLAYING) continue;
		key(GLFW_KEY_F5, true); frame(); key(GLFW_KEY_F5, false); frame();
		std::string end1 = readAll("savegame.txt");
		if (gameState != PLAYING) continue;
		writeAll("savegame.txt", first);
		if (random() % 2) startScene(scn == CAMP ? KITCHEN : CAMP);
		key(GLFW_KEY_F9, true); frame(); key(GLFW_KEY_F9, false);
		while (gameState == LOADING) frame();
		check(gameState == PLAYING, what + " did not load"); readWorld();
		randomNumbers = rng;
		frame(); play(after, n); frame();
		if (gameState != PLAYING) { check(false, what + " other state after load " + std::to_string(gameState)); continue; }
		key(GLFW_KEY_F5, true); frame(); key(GLFW_KEY_F5, false); frame();
		compareSaves(end1, readAll("savegame.txt"), what + " scene " + std::to_string(scn) + " kind " + std::to_string(kind) + " n " + std::to_string(n));
	}
	for (int k : kinds) std::cout << k << " ";
	std::cout << std::endl;
}

// Many keys in the same frame at the moments where something happens
static void testCombo(unsigned seed)
{
	std::mt19937 random(seed);
	const int keys[] = { GLFW_KEY_E, GLFW_KEY_I, GLFW_KEY_ESCAPE, GLFW_KEY_F5, GLFW_KEY_F9, GLFW_KEY_ENTER, GLFW_KEY_SPACE };
	std::remove("savegame.txt");
	int where[8] = {}, wins = 0, losses = 0;
	startScene(CAMP, seed % 2);
	int scn = CAMP;
	for (int n = 0; n < 200; n++)
	{
		if (gameState == LOADING) waitForScene();
		if (n % 40 == 0) { scn = (n / 40) % 2 ? KITCHEN : CAMP; startScene(scn, random() % 2); }
		if (gameState == STORY) tap(GLFW_KEY_ENTER);
		if (gameState == INVENTORY || gameState == PAUSED) tap(GLFW_KEY_ESCAPE);
		while (gameState == PLAYING && player.flightTime > 0) step();		// first let the flight end
		if (gameState != PLAYING) startScene(scn, random() % 2);
		int kind = random() % 6; where[kind]++;
		player.hearts = std::max(player.hearts, 1.0f);
		if (currentScene == CAMP)
		{
			hideEnemies();
			if (currentTask <= TASK_GOLDEN_FLAG && kind == 0) { glm::vec3 f = scene->find(ITEMS[currentTask].name)->getWorldPosition() + glm::vec3(2.0f, 0, 0); f.y = std::max(getGroundHeight(f.x, f.z), 0.2f) + 0.001f; place(f); }
			else if (currentTask >= 1 && kind == 1) { glm::vec3 f = scene->find("Catapult " + std::to_string(std::min(currentTask, 3)))->getWorldPosition() + glm::vec3(2.0f, 0.3f, 0); place(f); }
			else if (kind == 2) { setTask(TASK_CABIN); if (!hasItem(KEY) && !doorOpen) { addItem(KEY); } glm::vec3 d = scene->find("Door")->getWorldPosition() + glm::vec3(0.6f, 0, 1.2f); d.y = getGroundHeight(d.x, d.z) + 0.001f; place(d); }
			else if (kind == 3) { place(glm::vec3(60, -0.5f, 30)); player.onGround = false; player.hearts = random() % 2 ? 1.0f : 3.0f; }
		}
		else
		{
			if (kind <= 2 && (currentTask != TASK_RECIPE || placedIngredients == 0))
			{
				for (int i = FIRST_INGREDIENT; i <= LAST_INGREDIENT; i++) if (!hasItem(i)) { scene->find(ITEMS[i].name)->visible = false; addItem(i); }
				setTask(TASK_RECIPE);
				if (placedIngredients == 0) { while (placedIngredients < 9) { place(glm::vec3(0, 0.001f, 0.6f)); useItem(recipe[placedIngredients]); if (placedIngredients == 0) break; } }
				place(glm::vec3(0, 0.001f, 0.6f)); if (placedIngredients < 10 && hasItem(recipe[placedIngredients])) holdItem(recipe[placedIngredients]);
			}
			else if (kind == 3) { player.hearts = 0.5f; glm::vec3 c = scene->find("Chef")->position; place(glm::vec3(c.x + 1.0f, 0.001f, c.z)); }
		}
		step(0.001);
		if (gameState != PLAYING) continue;
		int down = random() % 128;
		double dt = random() % 4 == 0 ? 0.1 : 1 / 60.0;
		for (int i = 0; i < 7; i++) if (down & 1 << i) key(keys[i], true);
		step(dt);
		releaseKeys();
		for (int i = 0; i < (int)(random() % 120); i++) step();
		if (gameState == WON) wins++;
		if (gameState == LOST) losses++;
		std::string what = "seed " + std::to_string(seed) + " n " + std::to_string(n) + " keys " + std::to_string(down) + " kind " + std::to_string(kind);
		if (gameState == PLAYING) check(player.hearts > 0, what + " playing without hearts");
		if (gameState == LOST) { step(); click("Try again from the last checkpoint"); waitForScene(); check(gameState == PLAYING && player.hearts == 3, what + " no new try"); }
		std::string save = readAll("savegame.txt");
		size_t h = save.find("\nhearts "); if (h != std::string::npos) check(atof(save.c_str() + h + 8) > 0, what + " saved without hearts");
		if (gameState == PLAYING)
		{
			for (int i : inventory) check(std::count(inventory.begin(), inventory.end(), i) == 1, what + " item twice");
			for (int t = 0; t < std::min(currentTask, 3); t++) if (currentScene == CAMP && kind == 99) check(hasItem(t), what + " flag missing");
			if (currentScene == KITCHEN) for (int i = FIRST_INGREDIENT; i <= LAST_INGREDIENT; i++) if (currentTask == TASK_RECIPE) { bool placed = std::find(recipe.begin(), recipe.begin() + placedIngredients, i) != recipe.begin() + placedIngredients; check(placed != hasItem(i), what + " ingredient lost or doubled: " + ITEMS[i].name); }
		}
	}
	std::cout << "kinds:"; for (int c : where) std::cout << " " << c; std::cout << " wins " << wins << " losses " << losses << std::endl;
}

// Whoever lands on a raft or on a sinking platform, also on its edge, is carried by it
static void testCarried(unsigned seed)
{
	std::mt19937 random(seed);
	std::uniform_real_distribution<float> part(-1, 1);
	startScene(CAMP, seed % 2);
	hideEnemies(); hideTraps();
	std::vector<Node*> moving;
	for (auto& p : environment->find("Platforms")->children) if (p->solid == MOVING) moving.push_back(p.get());
	int landed = 0, lost = 0;
	for (int i = 0; i < 1500; i++)
	{
		Node* platform = moving[random() % moving.size()];
		double dt = i % 3 == 0 ? 1 / 20.0 : i % 3 == 1 ? 1 / 60.0 : 1 / 144.0;
		glm::vec3 offset(part(random) * 1.7f, 0.5f + part(random) * 0.4f, part(random) * 1.7f);
		if (i % 2) (random() % 2 ? offset.x : offset.z) = (random() % 2 ? 1 : -1) * (1.5f + part(random) * 0.17f);		// near an edge
		for (int k = random() % 200; k > 0; k--) { player.node->position = CAMP_CENTER; playerWasMoved = true; step(1 / 60.0); }
		place(platform->position + offset); player.onGround = false; player.hearts = 3;
		for (int k = 0; k < 400 && !player.onGround && player.hearts == 3 && player.node->position.y > -0.55f; k++) step(dt);
		if (!player.onGround || player.hearts < 3) continue;
		landed++;
		glm::vec3 first = player.node->position - platform->position, last = first;
		for (double t = 0; t < 1.5 && player.onGround && player.node->position.y > -0.4f; t += dt) { step(dt); last = player.node->position - platform->position; }
		if (glm::distance(glm::vec2(first.x, first.z), glm::vec2(last.x, last.z)) < 0.35f) continue;
		lost++;
		std::cout << "lost by the platform at " << platform->position.x << ", " << 1 / dt << " FPS: stood at " << first.x << " " << first.y << " " << first.z << ", then at " << last.x << " " << last.y << " " << last.z << std::endl;
	}
	std::cout << landed << " landings, lost " << lost << std::endl;
	check(lost == 0, "a platform leaves the player behind");
}

void runRules(const std::string& name, unsigned number)
{
	int before = failures;
	double start = simulatedTime;
	if (name == "context") testContext();
	else if (name == "windowsizes") testWindowSizes(number);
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
	else if (name == "terrain") testTerrain();
	else if (name == "shortcuts") testShortcuts();
	else if (name == "octree") testOctree(number, 20000);
	else if (name == "minimised1") testMinimised(CAMP, number);
	else if (name == "minimised2") testMinimised(KITCHEN, number);
	else if (name == "wedged") testWedged(number);
	else if (name == "trapped1") testTrappedPlayer(CAMP, number % 100, 8, 60 + number / 100 * 100);
	else if (name == "trapped2") testTrappedPlayer(KITCHEN, number % 100, 4, 60 + number / 100 * 100);
	else if (name == "swallowed1") testSwallowed(CAMP, number);
	else if (name == "swallowed2") testSwallowed(KITCHEN, number);
	else if (name == "feet") testFeet(number, 400);
	else if (name == "barrels") testBarrels();
	else if (name == "traps") testTraps();
	else if (name == "alltraps") testEveryTrap(number < 2 ? CAMP : KITCHEN, number % 2);
	else if (name == "blind") { startScene(CAMP, number % 2); hideEnemies(); testBlindRunner(100); }
	else if (name == "grease") testGrease();
	else if (name == "replay") testReplay(number);
	else if (name == "combo") testCombo(number);
	else if (name == "carried") testCarried(number);
	else if (name == "recipe") testRecipe(number);
	else if (name == "flags") testFlagsAndCatapults();
	else if (name == "itemmodels") testItemModels();
	else if (name == "ladle") testLadle();
	else if (name == "blinking") testFlightBlinking();
	else if (name == "mousejump") testMouseJump();
	else if (name == "tree") testTree();
	else if (name == "high") testHighPlayer();
	else if (name == "states") testStates(number);
	else if (name == "gates") testGates(number);
	else if (name == "aroundgate") testAroundGate();
	else if (name == "reach") testReach();
	else if (name == "savekeys") testSaveKeys();
	else if (name == "platforms") testPlatforms();
	else if (name == "checkpoints") testCheckpoints(number);
	else if (name == "lights") testLights();
	else if (name == "damaged") testDamagedSave(number);
	else if (name == "save") testSaveForLater();
	else if (name == "load") testLoadLater();
	else if (name == "prepared") testPreparedGames();
	else if (name == "scenes") testScenes(number < 10 ? 150 : number);
	else if (name == "sizes") testSizes();
	else if (name == "long") testLong(number < 10 ? 1200 : number);
	else if (name == "quit") { quitExpected = true; toState(number % 2 == 0 ? MENU : PAUSED); check(click("Quit"), "no Quit button"); frame(); frame(); check(false, "the Quit button does not close the game"); }
	else if (name == "close") { quitExpected = true; toState((GameState)number); glfwSetWindowShouldClose(window.getWindow(), GLFW_TRUE); frame(); frame(); check(false, "the window does not close"); }
	else check(false, "unknown test " + name);
	std::cout << name << " " << number << ": " << failures - before << " failures, " << (long)(simulatedTime - start) << " s of play" << std::endl;
}
