// Random and deliberately bad input: keys, clicks, mouse moves, sizes, freezes, saving and loading at any moment
#include "play.hpp"
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include "Items/inventory.hpp"
#include "Items/pickups.hpp"
#include "Player/player.hpp"
#include "Tasks/tasks.hpp"

static const int KEYS[] = { GLFW_KEY_W, GLFW_KEY_W, GLFW_KEY_W, GLFW_KEY_A, GLFW_KEY_S, GLFW_KEY_D, GLFW_KEY_SPACE, GLFW_KEY_SPACE, GLFW_KEY_E, GLFW_KEY_E, GLFW_KEY_I,
	GLFW_KEY_LEFT, GLFW_KEY_RIGHT, GLFW_KEY_UP, GLFW_KEY_DOWN, GLFW_KEY_LEFT_SHIFT, GLFW_KEY_ENTER, GLFW_KEY_ESCAPE, GLFW_KEY_F5,
	GLFW_KEY_TAB, GLFW_KEY_Q, GLFW_KEY_0, GLFW_KEY_F1, GLFW_KEY_KP_5, GLFW_KEY_LEFT_CONTROL, GLFW_KEY_UNKNOWN, GLFW_KEY_WORLD_2, GLFW_KEY_MENU };

static const char* BUTTONS[] = { "Gwen (normal)", "Duncan (hard, everything is 20% faster)", "Scene 1: Camp Wawanakwa", "Scene 2: Chef's kitchen", "Load game", "Save game",
	"Let's go! (Enter)", "Inventory (I)", "Close (I)", "Hold", "Put away", "Use", "Continue", "Main menu", "Main menu (Enter)", "Try again", "Scene",
	"##Red flag", "##Blue flag", "##Golden flag", "##Key", "##Tomato", "##Cheese", "##Fish", "##Egg", "##Carrot" };

static std::string readFile(const char* name)
{
	std::ifstream file(name, std::ios::binary);
	std::stringstream text;
	text << file.rdbuf();
	return text.str();
}

static void writeFile(const char* name, const std::string& text) { std::ofstream(name, std::ios::binary) << text; }

static void collect(Node* node, std::vector<Node*>& places)
{
	if (node->model != nullptr || node->name == "Chef") places.push_back(node);
	for (auto& child : node->children) collect(child.get(), places);
}

// Puts the player beside one object of the scene, so that the random keys meet everything in the game
static void visit(std::mt19937& random)
{
	if (gameState != PLAYING) return;
	std::vector<Node*> places;
	for (Node* group : { items, enemies, environment }) collect(group, places);

	glm::vec3 p = places[random() % places.size()]->getWorldPosition();
	p.x += (int)(random() % 5) - 2.0f;
	p.z += (int)(random() % 5) - 2.0f;
	if (currentScene == KITCHEN) { p.x = glm::clamp(p.x, -11.4f, 11.4f); p.z = glm::clamp(p.z, -8.4f, 8.4f); }
	else if (glm::length(glm::vec2(p.x, p.z)) > 66) return;

	// Only free places on the ground are allowed: a real player could not be anywhere else
	p.y = getGroundHeight(p.x, p.z) + 0.01f;
	if (currentScene == CAMP && p.y < -0.5f)
	{
		p.y = 0.22f;		// on the dock or on a platform, if there is one
		Box under = getBodyBox(p - glm::vec3(0, 0.1f, 0));
		if (std::none_of(obstacles.begin(), obstacles.end(), [&](const Box& o) { return overlaps(under, o); })) return;
	}
	for (const Box& o : obstacles) if (overlaps(getBodyBox(p), o)) return;
	player.node->position = p;
	player.velocity = glm::vec3(0);
}

// How the state of the game may change in one frame. Everything else is a bug
static bool isAllowed(GameState from, GameState to)
{
	if (from == to || to == MENU || to == LOADING) return true;
	switch (to)
	{
	case STORY: return from == LOADING;
	case PLAYING: return from == STORY || from == INVENTORY || from == PAUSED || from == LOADING;
	case INVENTORY: case PAUSED: return from == PLAYING;
	case LOST: return from == PLAYING;
	case WON: return from == PLAYING || from == INVENTORY;
	default: return false;
	}
}

void runMonkey(unsigned firstSeed, int count, int framesPerRun)
{
	long states[8] = {}, wins = 0, losses = 0, saves = 0, loads = 0;
	std::remove("savegame.txt");		// the same seed must always play the same game
	for (int run = 0; run < count; run++)
	{
		unsigned seed = firstSeed + run;
		std::mt19937 random(seed);
		randomNumbers.seed(seed);
		std::uniform_real_distribution<double> part(0, 1);
		int failuresBefore = failures;
		double calm = part(random);			// some runs press few keys, some press many

		for (int i = 0; i < framesPerRun; i++)
		{
			GameState before = gameState;
			double action = part(random);

			// Not too long in the menus, most of the time in the game
			if (gameState == MENU && part(random) < 0.15) { const char* starts[] = { "Gwen (normal)", "Duncan (hard, everything is 20% faster)", "Scene 1: Camp Wawanakwa", "Scene 2: Chef's kitchen", "Load game" }; click(starts[random() % 5]); before = gameState; }
			else if (gameState == STORY && part(random) < 0.1) { key(GLFW_KEY_ENTER, false); tap(GLFW_KEY_ENTER); before = gameState; }
			else if ((gameState == INVENTORY || gameState == PAUSED) && part(random) < 0.03) { key(GLFW_KEY_ESCAPE, false); tap(GLFW_KEY_ESCAPE); before = gameState; }
			else if ((gameState == LOST || gameState == WON) && part(random) < 0.03) { key(GLFW_KEY_ENTER, false); tap(GLFW_KEY_ENTER); before = gameState; }

			if (action < 0.10 + 0.4 * calm) key(KEYS[random() % (sizeof(KEYS) / sizeof(int))], random() % 5 < 3);
			else if (action < 0.52) mouse(part(random) * 1400 - 60, part(random) * 800 - 40);
			else if (action < 0.55) { bool down = random() % 2 == 0 && !isMouseOn("Quit"); mouseButton(random() % 3, down); }
			else if (action < 0.57) { releaseKeys(); for (int b = 0; b < 3; b++) mouseButton(b, false); }
			else if (action < 0.575) { int big = random() % 20 == 0 ? 4 : 1; resize(random() % (900 * big), random() % (600 * big)); }
			else if (action < 0.58) resize(0, 0);
			else if (action < 0.60) resize(1280, 720);
			else if (action < 0.6005) { key(GLFW_KEY_F9, false); tap(GLFW_KEY_F9); before = gameState; }
			else if (action < 0.605) visit(random);
			else if (action < 0.61 && gameState == PLAYING && random() % 8 == 0)		// jump ahead in the story, as if the task was done
			{
				Node* target = getTaskTarget();
				if (target != nullptr)
				{
					glm::vec3 t = target->getWorldPosition() + glm::vec3(0.8f, 0, 0.8f);
					if (currentTask == TASK_CABIN || currentTask == TASK_RECIPE) t.z += 1.2f;
					t.y = std::max(getGroundHeight(t.x, t.z), 0.21f) + 0.01f;
					bool isFree = std::none_of(obstacles.begin(), obstacles.end(), [&](const Box& o) { return overlaps(getBodyBox(t), o); });
					if (isFree) player.node->position = t;
					if (isFree) for (int k = 0; k < 6 && gameState == PLAYING; k++) { key(GLFW_KEY_E, false); tap(GLFW_KEY_E); checkWorld(); }
					before = gameState;
				}
			}
			else if (action < 0.62 && window.getWidth() > 0 && window.getHeight() > 0)
			{
				const char* button = BUTTONS[random() % (sizeof(BUTTONS) / sizeof(char*))];
				saves += std::string(button) == "Save game" && hasButton(button);
				loads += std::string(button) == "Load game" && hasButton(button);
				GameState old = gameState;
				if (hasButton(button) && click(button)) { checkWorld(); before = gameState; (void)old; }
			}

			// The time of one frame: normal, very short, very long, or none at all
			double t = part(random);
			double seconds = t < 0.8 ? 1.0 / 60 : t < 0.9 ? part(random) * 0.001 : t < 0.98 ? part(random) * 0.12 : t < 0.995 ? part(random) * 3 : t < 0.998 ? 0 : 3600;
			step(seconds);
			if (!isAllowed(before, gameState)) check(false, "strange change of state from " + std::to_string(before) + " to " + std::to_string(gameState));
			states[gameState]++;
			wins += gameState == WON && before != WON;
			losses += gameState == LOST && before != LOST;

			// Sometimes the saved game is damaged or gone
			if (random() % 4000 == 0)
			{
				std::string text = readFile("savegame.txt");
				int way = random() % 5;
				if (way == 0) std::remove("savegame.txt");
				else if (way == 1) writeFile("savegame.txt", text.substr(0, text.empty() ? 0 : random() % text.size()));
				else if (way == 2) writeFile("savegame.txt", "");
				else if (!text.empty()) { for (int k = 0; k < 1 + way; k++) text[random() % text.size()] = (char)(random() % 256); writeFile("savegame.txt", text); }
			}
		}

		std::cout << "seed " << seed << ": " << failures - failuresBefore << " failures" << std::endl;
		releaseKeys();
		for (int b = 0; b < 3; b++) mouseButton(b, false);
		resize(1280, 720);
	}
	std::cout << "seed " << firstSeed << " to " << firstSeed + count - 1 << ": " << (long)count * framesPerRun << " frames; in each state:";
	for (long s : states) std::cout << " " << s;
	std::cout << "; won " << wins << ", lost " << losses << ", saves " << saves << ", loads " << loads << ", failures " << failures << std::endl;
}
