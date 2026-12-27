// Commands for the test program. usage: bot script < commands
#include "driver.hpp"
#include "Player/player.hpp"
#include "Player/followCamera.hpp"
#include <iostream>
#include <map>
#include <sstream>

static std::map<std::string, int> KEYS = { { "w", GLFW_KEY_W }, { "a", GLFW_KEY_A }, { "s", GLFW_KEY_S }, { "d", GLFW_KEY_D }, { "e", GLFW_KEY_E }, { "i", GLFW_KEY_I },
	{ "space", GLFW_KEY_SPACE }, { "shift", GLFW_KEY_LEFT_SHIFT }, { "enter", GLFW_KEY_ENTER }, { "esc", GLFW_KEY_ESCAPE }, { "left", GLFW_KEY_LEFT }, { "right", GLFW_KEY_RIGHT },
	{ "up", GLFW_KEY_UP }, { "down", GLFW_KEY_DOWN }, { "f5", GLFW_KEY_F5 }, { "f9", GLFW_KEY_F9 } };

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
		else if (command == "click") { std::getline(in >> std::ws, text); if (!click(text)) std::cout << "no button: " << text << std::endl; }
		else if (command == "tap") { in >> text; tap(KEYS.at(text)); }
		else if (command == "press") { in >> text; key(KEYS.at(text), true); }
		else if (command == "release") { in >> text; key(KEYS.at(text), false); }
		else if (command == "load") { while (gameState == LOADING) frame(); }
		else if (command == "time") { in >> x; gameTime = x; }
		else if (command == "eye") { in >> x >> y >> z >> a >> b; camera = Camera(glm::vec3(x, y, z), fromAngles(a, b), glm::vec3(0, 1, 0)); }
		else if (command == "player") { in >> x >> z >> a; if (!(in >> y)) y = getGroundHeight(x, z) + 0.01f; player.node->position = glm::vec3(x, y, z); player.velocity = glm::vec3(0); player.safePosition = player.node->position; player.node->rotation.y = a; resetCamera(a); }
		else if (command == "where") { glm::vec3 p = player.node->position; std::cout << "player " << p.x << " " << p.y << " " << p.z << " hearts " << player.hearts << " ground " << player.onGround << " turn " << player.node->rotation.y << std::endl; }
		else if (command == "size") { in >> x >> y; resize((int)x, (int)y); }
		else if (command == "shot") { in >> text; shot(text); }
		else if (command == "state") { std::cout << "state " << gameState << " scene " << currentScene << " time " << gameTime << " objects " << renderedObjects << std::endl; }
		else if (!command.empty() && command[0] != '#') std::cout << "unknown command: " << command << std::endl;
	}
}

int runTest(int argc, char** argv)
{
	std::string mode = argc > 1 ? argv[1] : "script";
	frame();
	if (mode == "script") runScript();
	return failures == 0 ? 0 : 1;
}
