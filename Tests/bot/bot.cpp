// Commands for the test program. usage: bot script < commands
#include "driver.hpp"
#include "pilot.hpp"
#include "play.hpp"
#include "Scene/trails.hpp"
#include "Items/pickups.hpp"
#include "Items/inventory.hpp"
#include "Player/player.hpp"
#include "Scene/scene.hpp"
#include "Tasks/tasks.hpp"
#include "Player/followCamera.hpp"
#include <chrono>
#include <iostream>
#include <map>
#include <sstream>

static std::map<std::string, int> KEYS = { { "w", GLFW_KEY_W }, { "a", GLFW_KEY_A }, { "s", GLFW_KEY_S }, { "d", GLFW_KEY_D }, { "e", GLFW_KEY_E }, { "i", GLFW_KEY_I },
	{ "space", GLFW_KEY_SPACE }, { "shift", GLFW_KEY_LEFT_SHIFT }, { "enter", GLFW_KEY_ENTER }, { "esc", GLFW_KEY_ESCAPE }, { "left", GLFW_KEY_LEFT }, { "right", GLFW_KEY_RIGHT },
	{ "up", GLFW_KEY_UP }, { "down", GLFW_KEY_DOWN }, { "f5", GLFW_KEY_F5 }, { "f9", GLFW_KEY_F9 } };

void runMonkey(unsigned firstSeed, int count, int framesPerRun);
void runRules(const std::string& name, unsigned number);

static glm::vec3 fromAngles(float yaw, float pitch)
{
	yaw = glm::radians(yaw); pitch = glm::radians(pitch);
	return glm::vec3(-sin(yaw) * cos(pitch), sin(pitch), -cos(yaw) * cos(pitch));
}

// One command per line, for screenshots and quick experiments
static void runScript()
{
	std::string line;
	while (std::getline(std::cin, line))
	{
		std::istringstream in(line);
		std::string command, text;
		in >> command;
		float x = 0, y = 0, z = 0, a = 0, b = 0;
		if (command == "frames") { int n; double dt = 1.0 / 60; in >> n >> dt; frames(n, dt == 0 ? 1.0 / 60 : dt); }
		else if (command == "measure")		// how long one frame takes on this computer
		{
			int n; in >> n; auto start = std::chrono::steady_clock::now(); frames(n);
			std::cout << std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count() / n << " ms for a frame, " << renderedObjects << " objects" << std::endl;
		}
		else if (command == "click") { std::getline(in >> std::ws, text); if (!click(text)) std::cout << "no button: " << text << std::endl; }
		else if (command == "tap") { in >> text; tap(KEYS.at(text)); }
		else if (command == "press") { in >> text; key(KEYS.at(text), true); }
		else if (command == "release") { in >> text; key(KEYS.at(text), false); }
		else if (command == "load") { while (gameState == LOADING) frame(); }
		else if (command == "time") { in >> x; gameTime = x; }
		else if (command == "eye") { in >> x >> y >> z >> a >> b; camera = Camera(glm::vec3(x, y, z), fromAngles(a, b), glm::vec3(0, 1, 0)); }
		else if (command == "player") { in >> x >> z >> a; if (!(in >> y)) y = getGroundHeight(x, z) + 0.01f; player.node->position = glm::vec3(x, y, z); player.velocity = glm::vec3(0); player.safePosition = player.node->position; player.node->rotation.y = a; resetCamera(a); }
		else if (command == "trail")		// the player at a place of a trail, looking to its end
		{
			int trail; in >> trail >> a >> b;
			player.node->position = getTrailPlace(trail, a, b) + glm::vec3(0, 0.01f, 0); player.velocity = glm::vec3(0); player.safePosition = player.node->position;
			player.node->rotation.y = getTrailTurn(trail) + 180; resetCamera(player.node->rotation.y); player.invulnerableTime = 0; player.hearts = 3;
		}
		else if (command == "where") { glm::vec3 p = player.node->position; std::cout << "player " << p.x << " " << p.y << " " << p.z << " hearts " << player.hearts << " ground " << player.onGround << " turn " << player.node->rotation.y << std::endl; }
		else if (command == "free") gameState = (GameState)99;		// only the scene, without windows and without the follow camera
		else if (command == "play") gameState = PLAYING;
		else if (command == "item") { int n; in >> n; addItem(n); }
		else if (command == "hint") std::cout << "task " << currentTask + 1 << ", hint '" << getHint() << "'" << std::endl;
		else if (command == "near")		// how far the flags and the catapults are
			for (const char* name : { "Red flag", "Blue flag", "Golden flag", "Catapult 1", "Catapult 2", "Catapult 3" })
			{
				glm::vec3 d = scene->find(name)->getWorldPosition() - player.node->position;
				std::cout << name << ": " << glm::length(glm::vec2(d.x, d.z)) << " m, " << d.y << " m higher, visible " << scene->find(name)->visible << std::endl;
			}
		else if (command == "task") { int n; in >> n; currentTask = n; }
		else if (command == "size") { in >> x >> y; resizeWindow((int)x, (int)y); }
		else if (command == "shot") { in >> text; shot(text); }
		else if (command == "state") { std::cout << "state " << gameState << " scene " << currentScene << " time " << gameTime << " objects " << renderedObjects << std::endl; }
		else if (!command.empty() && command[0] != '#') std::cout << "unknown command: " << command << std::endl;
	}
}

// Whole games from the menu to the winning screen. usage: bot play <first seed> <how many> [frames per second]
static void runPlay(unsigned firstSeed, int count, double fps, bool onlyHouse = false)
{
	frameTime = 1.0 / fps;
	for (int i = 0; i < count; i++)
	{
		unsigned seed = firstSeed + i;
		int camper = seed % 2, first = seed % 4 < 3 && !onlyHouse ? CAMP : KITCHEN;
		auto start = std::chrono::steady_clock::now();
		Result r = playGame(camper, first, seed);
		double real = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
		std::cout << "seed " << seed << (camper == GWEN ? " Gwen " : " Duncan ") << (first == CAMP ? "from the camp: " : "from the kitchen: ") << (r.won ? "won" : "NOT WON ") << r.problem
			<< ", deaths " << r.deaths << ", hits " << hits << ", " << (int)r.seconds << " s, hearts " << player.hearts << ", marshmallows " << marshmallows << "/" << allMarshmallows << ", rank " << getRank() << " (" << real << " s real time)" << std::endl;
		check(r.won, "game " + std::to_string(seed) + " was not won: " + r.problem);
		if (!r.won) return;
		step();
		check(click("Main menu (Enter)"), "no way back to the menu");
		step();
	}
}

// Only one trial. usage: bot trial <first seed> <how many> <task 1 to 3> [plans] [frames per second] [mistakes in percent]
static void runTrial(unsigned firstSeed, int count, int task, double fps)
{
	frameTime = 1.0 / fps;
	for (int i = 0; i < count; i++)
	{
		unsigned seed = firstSeed + i;
		auto start = std::chrono::steady_clock::now();
		Result r = playTrial(seed % 2, task - 1, seed);
		double real = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
		std::cout << "seed " << seed << (seed % 2 == GWEN ? " Gwen" : " Duncan") << " task " << task << ": " << (r.won ? "won" : "NOT WON ") << r.problem << ", deaths " << r.deaths << ", " << (int)r.seconds
			<< " s, hearts " << player.hearts << ", hits " << hits << ", marshmallows " << marshmallows << ", plans " << plansTried << " (" << real << " s real time)" << std::endl;
		check(r.won, "trial " + std::to_string(task) + " with seed " + std::to_string(seed) + " was not finished: " + r.problem);
		if (!r.won) return;
		tap(GLFW_KEY_ESCAPE); step();
		check(click("Main menu"), "no way back to the menu");
		step();
	}
}

int runTest(int argc, char** argv)
{
	std::string mode = argc > 1 ? argv[1] : "script";
	frame();
	if (mode == "script") runScript();
	if (mode == "rules") runRules(argc > 2 ? argv[2] : "", argc > 3 ? atoi(argv[3]) : 1);
	if (mode == "monkey") runMonkey(argc > 2 ? atoi(argv[2]) : 1, argc > 3 ? atoi(argv[3]) : 1, argc > 4 ? atoi(argv[4]) : 20000);
	if (mode == "play") runPlay(argc > 2 ? atoi(argv[2]) : 1, argc > 3 ? atoi(argv[3]) : 1, argc > 4 ? atof(argv[4]) : 60);
	if (mode == "house")		// like play, but only Chef's house. usage: bot house <first seed> <how many> [plans] [frames per second] [mistakes in percent]
	{
		if (argc > 4) plansForEachStep = atoi(argv[4]);
		if (argc > 6) mistakes = atoi(argv[6]);
		runPlay(argc > 2 ? atoi(argv[2]) : 1, argc > 3 ? atoi(argv[3]) : 1, argc > 5 ? atof(argv[5]) : 60, true);
	}
	if (mode == "trial")
	{
		if (argc > 5) plansForEachStep = atoi(argv[5]);
		if (argc > 7) mistakes = atoi(argv[7]);
		runTrial(argc > 2 ? atoi(argv[2]) : 1, argc > 3 ? atoi(argv[3]) : 1, argc > 4 ? atoi(argv[4]) : 1, argc > 6 ? atof(argv[6]) : 60);
	}
	return failures == 0 ? 0 : 1;
}
