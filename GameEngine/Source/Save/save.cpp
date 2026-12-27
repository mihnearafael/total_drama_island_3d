#include "save.hpp"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <string>

#include "../Enemies/barrels.hpp"
#include "../Enemies/chef.hpp"
#include "../Game/game.hpp"
#include "../Globals/globals.hpp"
#include "../Items/inventory.hpp"
#include "../Items/pickups.hpp"
#include "../Player/player.hpp"
#include "../Scene/scene.hpp"
#include "../Tasks/tasks.hpp"

static const char* FILE_NAME = "savegame.txt";
static const float LARGEST = 1000.0f;		// no place on the island is farther away

// True while the scene of the saved game is being loaded
static bool isWaiting = false;

static void writeVector(std::ostream& file, const char* name, glm::vec3 v)
{
	file << name << " " << v.x << " " << v.y << " " << v.z << "\n";
}

// Reads a name and a number. A wrong name or a number outside its limits marks the file as damaged
static float readNumber(std::istream& file, const std::string& name, float smallest, float largest)
{
	std::string word;
	float number = 0.0f;
	file >> word >> number;

	if (word != name || number < smallest || number > largest)
		file.setstate(std::ios::failbit);

	return glm::clamp(number, smallest, largest);
}

static glm::vec3 readCoordinates(std::istream& file)
{
	glm::vec3 v(0.0f);
	file >> v.x >> v.y >> v.z;

	if (glm::length(v) > LARGEST)
		file.setstate(std::ios::failbit);

	return v;
}

static glm::vec3 readVector(std::istream& file, const std::string& name)
{
	std::string word;
	file >> word;

	if (word != name)
		file.setstate(std::ios::failbit);

	return readCoordinates(file);
}

// One line for each object, parents before their children: name, visible, position, rotation, scale
static void writeNode(std::ostream& file, const Node& node)
{
	file << "object " << std::quoted(node.name) << " " << node.visible;
	for (const glm::vec3& v : { node.position, node.rotation, node.scale })
		file << "  " << v.x << " " << v.y << " " << v.z;
	file << "\n";

	for (const std::unique_ptr<Node>& child : node.children)
		writeNode(file, *child);
}

// The scene was built again before, so the same objects come in the same order
static void readNode(std::istream& file, Node& node)
{
	std::string word, name;
	file >> word >> std::quoted(name) >> node.visible;
	node.position = readCoordinates(file);
	node.rotation = readCoordinates(file);
	node.scale = readCoordinates(file);

	if (word != "object" || name != node.name)
		file.setstate(std::ios::failbit);

	for (std::unique_ptr<Node>& child : node.children)
		readNode(file, *child);
}

void saveGame()
{
	std::ofstream file(FILE_NAME);
	file.precision(9);		// enough digits to read back exactly the same float

	file << "scene " << currentScene << "\n";
	file << "character " << character << "\n";
	file << "task " << currentTask << "\n";
	file << "doorOpen " << doorOpen << "\n";
	file << "placedIngredients " << placedIngredients << "\n";
	for (int item : recipe)
		file << "recipe " << item << "\n";

	file << "gameTime " << gameTime << "\n";
	file << "barrelTimer " << barrelTimer << "\n";
	file << "chefWaitTime " << chefWaitTime << "\n";
	file << "marshmallows " << marshmallows << "\n";
	file << "allMarshmallows " << allMarshmallows << "\n";

	file << "hearts " << player.hearts << "\n";
	file << "invulnerableTime " << player.invulnerableTime << "\n";
	file << "hasIdol " << player.hasIdol << "\n";
	file << "onGround " << player.onGround << "\n";
	file << "canJumpAgain " << player.canJumpAgain << "\n";
	writeVector(file, "velocity", player.velocity);
	writeVector(file, "safePosition", player.safePosition);

	writeVector(file, "viewDirection", camera.viewDirection);
	writeVector(file, "up", camera.up);
	writeVector(file, "right", camera.right);

	file << "items " << inventory.size() << "\n";
	for (int item : inventory)
		file << "item " << item << "\n";
	file << "heldItem " << heldItem << "\n";

	writeNode(file, *scene);

	file.close();
	showMessage("Chris", file ? "The game is saved." : "The game could not be saved.");
}

void loadGame()
{
	std::ifstream file(FILE_NAME);
	int savedScene = (int)readNumber(file, "scene", CAMP, KITCHEN);
	int savedCharacter = (int)readNumber(file, "character", GWEN, DUNCAN);

	if (!file)
	{
		showMessage("Chris", "There is no saved game.");
		return;
	}

	character = savedCharacter;
	startNewGame(savedScene);
	isWaiting = true;
}

// Reads the values in the order in which they were written
static void readGame(std::istream& file)
{
	readNumber(file, "scene", CAMP, KITCHEN);
	readNumber(file, "character", GWEN, DUNCAN);
	currentTask = (int)readNumber(file, "task", TASK_RED_FLAG, TASK_RECIPE);
	doorOpen = readNumber(file, "doorOpen", 0, 1) == 1;
	placedIngredients = (int)readNumber(file, "placedIngredients", 0, 4);
	for (int& item : recipe)
		item = (int)readNumber(file, "recipe", TOMATO, CARROT);

	gameTime = readNumber(file, "gameTime", 0, 1000000);
	barrelTimer = readNumber(file, "barrelTimer", 0, 10);
	chefWaitTime = readNumber(file, "chefWaitTime", 0, 10);
	marshmallows = (int)readNumber(file, "marshmallows", 0, 100);
	allMarshmallows = (int)readNumber(file, "allMarshmallows", 0, 100);

	player.hearts = readNumber(file, "hearts", 0.5f, 3);
	player.invulnerableTime = readNumber(file, "invulnerableTime", 0, 10);
	player.hasIdol = readNumber(file, "hasIdol", 0, 1) == 1;
	player.onGround = readNumber(file, "onGround", 0, 1) == 1;
	player.canJumpAgain = readNumber(file, "canJumpAgain", 0, 1) == 1;
	player.velocity = readVector(file, "velocity");
	player.safePosition = readVector(file, "safePosition");

	camera.viewDirection = readVector(file, "viewDirection");
	camera.up = readVector(file, "up");
	camera.right = readVector(file, "right");

	int count = (int)readNumber(file, "items", 0, NO_ITEM);
	for (int i = 0; i < count; i++)
		inventory.push_back((int)readNumber(file, "item", RED_FLAG, CARROT));
	heldItem = (int)readNumber(file, "heldItem", RED_FLAG, NO_ITEM);

	readNode(file, *scene);
}

bool restoreGame()
{
	if (!isWaiting)
		return false;

	isWaiting = false;
	std::ifstream file(FILE_NAME);
	readGame(file);

	if (file)
	{
		holdItem(heldItem);
		gameState = PLAYING;
		showMessage("Chris", "Welcome back! The game is loaded.");
	}
	else
	{
		gameState = MENU;
		showMessage("Chris", "The saved game is damaged.");
	}

	return true;
}
