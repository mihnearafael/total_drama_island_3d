#include "save.hpp"

#include <fstream>
#include <iomanip>
#include <iterator>
#include <sstream>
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

// The saved game that waits until its scene is built, empty if there is none
static std::string savedText;

// The last checkpoint, written like a saved game
static std::string checkpoint;
static bool goesToCheckpoint = false;		// a player who has lost gets full hearts

// A number made from all the characters. If it is not the one in the file, somebody or something has changed the text
static unsigned int getChecksum(const std::string& text)
{
	unsigned int sum = 0;
	for (unsigned char letter : text)
		sum = 31 * sum + letter;		// 31 *: the order of the characters counts too

	return sum;
}

static void writeVector(std::ostream& file, const char* name, glm::vec3 v)
{
	file << name << " " << v.x << " " << v.y << " " << v.z << "\n";
}

// Reads the next word. Any other word than this one marks the file as not usable
static void readName(std::istream& file, const std::string& name)
{
	std::string word;
	file >> word;

	if (word != name)
		file.setstate(std::ios::failbit);
}

static double readNumber(std::istream& file, const std::string& name)
{
	double number = 0.0;
	readName(file, name);
	file >> number;
	return number;
}

// Read as double, because some compilers refuse to read the very smallest floats
static glm::vec3 readCoordinates(std::istream& file)
{
	double x = 0.0, y = 0.0, z = 0.0;
	file >> x >> y >> z;
	return glm::vec3((float)x, (float)y, (float)z);
}

static glm::vec3 readVector(std::istream& file, const std::string& name)
{
	readName(file, name);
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
	std::string name;
	readName(file, "object");
	file >> std::quoted(name) >> node.visible;
	node.position = readCoordinates(file);
	node.rotation = readCoordinates(file);
	node.scale = readCoordinates(file);

	if (name != node.name)
		file.setstate(std::ios::failbit);

	for (std::unique_ptr<Node>& child : node.children)
		readNode(file, *child);
}

// Everything that is needed to go on from exactly this moment
static void writeGame(std::ostream& file)
{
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
	file << "flightTime " << player.flightTime << "\n";
	writeVector(file, "flightStart", player.flightStart);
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
}

void saveGame()
{
	std::ostringstream text;
	writeGame(text);

	std::ofstream file(FILE_NAME);
	file << getChecksum(text.str()) << "\n" << text.str();
	file.close();
	showMessage("Chris", file ? "The game is saved." : "The game could not be saved.");
}

// Loads the scene of a saved game. The rest of the text waits until the scene is ready
static void startSavedGame(const std::string& text)
{
	std::istringstream start(text);
	int savedScene = (int)readNumber(start, "scene");
	character = (int)readNumber(start, "character");
	startNewGame(savedScene);
	savedText = text;
}

void saveCheckpoint()
{
	std::ostringstream text;
	writeGame(text);
	checkpoint = text.str();
}

void loadCheckpoint()
{
	startSavedGame(checkpoint);
	goesToCheckpoint = true;
}

void loadGame()
{
	std::ifstream file(FILE_NAME);
	if (!file)
	{
		showMessage("Chris", "There is no saved game.");
		return;
	}

	// The first line is the checksum, the rest is the game
	unsigned int checksum = 0;
	file >> checksum;
	file.ignore();
	std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

	if (!file || text.empty() || getChecksum(text) != checksum)
	{
		showMessage("Chris", "The saved game is damaged.");
		return;
	}

	startSavedGame(text);
}

// Reads the values in the order in which they were written
static void readGame(std::istream& file)
{
	readNumber(file, "scene");
	readNumber(file, "character");
	currentTask = (int)readNumber(file, "task");
	doorOpen = readNumber(file, "doorOpen") == 1;
	placedIngredients = (int)readNumber(file, "placedIngredients");
	for (int& item : recipe)
		item = (int)readNumber(file, "recipe");

	gameTime = readNumber(file, "gameTime");
	barrelTimer = (float)readNumber(file, "barrelTimer");
	chefWaitTime = (float)readNumber(file, "chefWaitTime");
	marshmallows = (int)readNumber(file, "marshmallows");
	allMarshmallows = (int)readNumber(file, "allMarshmallows");

	player.hearts = (float)readNumber(file, "hearts");
	player.invulnerableTime = (float)readNumber(file, "invulnerableTime");
	player.hasIdol = readNumber(file, "hasIdol") == 1;
	player.onGround = readNumber(file, "onGround") == 1;
	player.canJumpAgain = readNumber(file, "canJumpAgain") == 1;
	player.flightTime = (float)readNumber(file, "flightTime");
	player.flightStart = readVector(file, "flightStart");
	player.velocity = readVector(file, "velocity");
	player.safePosition = readVector(file, "safePosition");

	camera.viewDirection = readVector(file, "viewDirection");
	camera.up = readVector(file, "up");
	camera.right = readVector(file, "right");

	int count = (int)readNumber(file, "items");
	for (int i = 0; i < count; i++)
		inventory.push_back((int)readNumber(file, "item"));
	heldItem = (int)readNumber(file, "heldItem");

	readNode(file, *scene);
}

bool restoreGame()
{
	if (savedText.empty())
		return false;

	std::istringstream file(savedText);
	checkpoint = savedText;
	savedText.clear();
	readGame(file);

	if (file)
	{
		holdItem(heldItem);
		if (goesToCheckpoint)
		{
			player.hearts = 3.0f;
			player.invulnerableTime = 3.0f;		// enough time to look around
		}
		gameState = PLAYING;
		showMessage("Chris", "Welcome back! The game goes on from here.");
	}
	else
	{
		gameState = MENU;		// it was saved by an older version of the game, with other objects
		showMessage("Chris", "This saved game is from another version of the game.");
	}

	goesToCheckpoint = false;
	return true;
}
