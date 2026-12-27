#include "tasks.hpp"

#include <algorithm>
#include <cmath>

#include "../Enemies/barrels.hpp"
#include "../Game/game.hpp"
#include "../Items/inventory.hpp"
#include "../Player/player.hpp"
#include "../Save/save.hpp"
#include "../Scene/scene.hpp"
#include "../Scene/trails.hpp"

// The effects of the tasks only work near these distances
static const float FLAG_DISTANCE = 1.25f;		// to take a flag by touching it, like in the 2D game
static const float FLAG_REACH = 3.5f;			// to take it with E
static const float TAKE_DISTANCE = 1.9f;
static const float DOOR_DISTANCE = 2.6f;
static const float TABLE_DISTANCE = 3.0f;
static const float CATAPULT_DISTANCE = 6.0f;	// so that it can be used right after its flag was taken
static const float CAMPFIRE_DISTANCE = 3.0f;
static const float GATE_DISTANCE = 6.0f;

static const float DOOR_ANGLE = -110.0f;	// degrees, when it is open
static const float DOOR_SPEED = 80.0f;		// degrees in a second

int currentTask = TASK_RED_FLAG;
bool doorOpen = false;
std::vector<int> recipe;
int placedIngredients = 0;

std::string messageSpeaker;
std::string messageText;
float messageTime = 0.0f;

void showMessage(const std::string& speaker, const std::string& text)
{
	messageSpeaker = speaker;
	messageText = text;
	messageTime = 3.0f + 0.05f * text.size();		// a longer text stays longer
}

void startTasks(int sceneNumber)
{
	currentTask = sceneNumber == CAMP ? TASK_RED_FLAG : TASK_INGREDIENTS;
	doorOpen = false;
	placedIngredients = 0;
	messageTime = 0.0f;

	recipe.clear();
	for (int item = FIRST_INGREDIENT; item <= LAST_INGREDIENT; item++)
		recipe.push_back(item);
	std::shuffle(recipe.begin(), recipe.end(), randomNumbers);
}

const char* getTaskTitle()
{
	static const char* TITLES[] = { "Task 1: Collect the red flag", "Task 2: Collect the blue flag", "Task 3: Find the golden flag",
		"Task 4: Unlock Chef's cabin", "Task 5: Collect the ingredients", "Task 6: Cook Chef's final recipe", "All tasks done" };
	return TITLES[currentTask];
}

static int countIngredients()
{
	int count = 0;
	for (int item = FIRST_INGREDIENT; item <= LAST_INGREDIENT; item++)
		count += hasItem(item);
	return count;
}

// Chef's list: what the player still has to find
static std::string getMissingIngredients()
{
	std::string names;
	for (int item = FIRST_INGREDIENT; item <= LAST_INGREDIENT; item++)
		if (!hasItem(item))
			names += (names.empty() ? "" : ", ") + std::string(ITEMS[item].name);
	return names;
}

// Only the current task is ever shown
std::string getTaskText()
{
	switch (currentTask)
	{
	case TASK_RED_FLAG:
		return "Go west, to Barrel Alley. Dodge the barrels and everything that Chef has built behind them, and touch the flag of the Killer Bass.";
	case TASK_BLUE_FLAG:
		return "Go east, to the lagoon. Jump from platform to platform, not into the water, and touch the flag of the Screaming Gophers.";
	case TASK_GOLDEN_FLAG:
		return "Climb the mountain in the north. Falling rocks, fire, wrecking balls, and the fastest barrels guard the golden flag at the top.";
	case TASK_CABIN:
		if (!hasItem(KEY) && !doorOpen)
			return "The key is beside the totem pole, in the middle of the camp. Take it with E.";
		return "Bring the key to the door of Chef's cabin and use it.";
	case TASK_INGREDIENTS:
		return "Search all six rooms of the house and take the ingredients with E. Keep away from Chef! Found: "
			+ std::to_string(countIngredients()) + " of " + std::to_string(INGREDIENT_COUNT) + "\nStill on Chef's list: " + getMissingIngredients();
	case TASK_RECIPE:
	{
		std::string text = "Use the ingredients at the big table, in this order:";
		for (int i = 0; i < (int)recipe.size(); i++)
			text += "\n" + std::to_string(i + 1) + ". " + ITEMS[recipe[i]].name + (i < placedIngredients ? " - done" : "");
		return text;
	}
	default:
		return "";
	}
}

// Measured along the ground, so that a high flag can be touched too
static bool isNear(const Node* node, float distance)
{
	if (node == nullptr || !node->visible)
		return false;

	glm::vec3 difference = node->getWorldPosition() - player.node->position;
	return glm::length(glm::vec2(difference.x, difference.z)) < distance && std::abs(difference.y) < 3.5f;
}

// The item that is close enough to be taken with E, or NO_ITEM
static int getItemInReach()
{
	// The first three items are the three flags
	if (currentTask <= TASK_GOLDEN_FLAG)
		return isNear(scene->find(ITEMS[currentTask].name), FLAG_REACH) ? currentTask : NO_ITEM;

	int first = currentTask == TASK_CABIN ? KEY : FIRST_INGREDIENT;
	int last = currentTask == TASK_CABIN ? KEY : LAST_INGREDIENT;

	if (currentTask == TASK_CABIN || currentTask == TASK_INGREDIENTS)
		for (int item = first; item <= last; item++)
			if (isNear(scene->find(ITEMS[item].name), TAKE_DISTANCE))
				return item;

	return NO_ITEM;
}

static bool isAtDoor()
{
	return currentTask == TASK_CABIN && !doorOpen && isNear(scene->find("Door"), DOOR_DISTANCE);
}

static bool isAtTable()
{
	return currentTask == TASK_RECIPE && isNear(scene->find("Table"), TABLE_DISTANCE);
}

// A catapult works after its flag was taken: number 1 after the first task, number 2 after the second one...
static Node* getCatapultInReach()
{
	for (int number = 1; number <= 3 && number <= currentTask; number++)
	{
		Node* catapult = scene->find("Catapult " + std::to_string(number));
		if (player.flightTime <= 0.0f && isNear(catapult, CATAPULT_DISTANCE))
			return catapult;
	}
	return nullptr;
}

// The gates of the later trials are closed
static bool isAtClosedGate()
{
	for (const char* name : { "Bars 2", "Bars 3" })
		if (isNear(scene->find(name), GATE_DISTANCE))
			return true;

	return false;
}

std::string getHint()
{
	int item = getItemInReach();
	if (item != NO_ITEM)
		return std::string("E: take ") + ITEMS[item].name;
	if (getCatapultInReach() != nullptr)
		return "E: let the catapult throw you back to the camp";
	if (isAtDoor() && hasItem(KEY))
		return heldItem == KEY ? "E: use the key" : "Open the inventory (I) and use the key";
	if (isAtTable() && heldItem >= FIRST_INGREDIENT && heldItem <= LAST_INGREDIENT)
		return std::string("E: put ") + ITEMS[heldItem].name + " on the table. I: choose another one";
	if (isAtTable())
		return "Open the inventory (I) and use the right ingredient";
	if (isAtClosedGate())
		return std::string("This trial is still closed. ") + getTaskTitle() + ". The yellow arrow shows the way.";
	return "";
}

// In the camp, or in the woods behind the high walls. The platforms of the lagoon have no walls
static bool isOutsideTrial()
{
	glm::vec3 place = player.node->position;
	bool isInCamp = std::abs(place.x) < 18.0f && place.z > -14.0f;
	return isInCamp || (currentTask != TASK_BLUE_FLAG && getTrailDistance(glm::vec2(place.x, place.z)) > 9.0f);
}

Node* getTaskTarget()
{
	// The flags are behind high walls, so outside the arrow shows the gate
	if (currentTask <= TASK_GOLDEN_FLAG && isOutsideTrial())
		return scene->find("Gate " + std::to_string(currentTask + 1));
	if (currentTask <= TASK_GOLDEN_FLAG)
		return scene->find(ITEMS[currentTask].name);		// the first three items are the three flags
	if (currentTask == TASK_CABIN)
		return scene->find(hasItem(KEY) || doorOpen ? "Door" : ITEMS[KEY].name);
	if (currentTask == TASK_RECIPE)
		return scene->find("Table");
	return nullptr;
}

// Moves an item from the scene to the inventory
static void takeItem(int item)
{
	scene->find(ITEMS[item].name)->visible = false;
	addItem(item);
}

// Finishing a task shows the next one at once
static void finishTask()
{
	currentTask++;

	switch (currentTask)
	{
	case TASK_BLUE_FLAG:
		stopBarrels();
		showMessage("Chris", "The red flag! Not bad at all. The catapult throws you back to the camp, and the blue flag waits in the lagoon.");
		break;
	case TASK_GOLDEN_FLAG:
		stopBarrels();
		showMessage("Chris", "You are not even wet! Take the catapult. The golden flag is on the mountain, with Chef and his fastest barrels.");
		break;
	case TASK_CABIN:
		stopBarrels();
		scene->find(ITEMS[KEY].name)->visible = true;
		showMessage("Chris", "All three flags! A deal is a deal: the key to Chef's cabin is now beside the totem pole. One last flight!");
		break;
	case TASK_RECIPE:
		showMessage("Chef", "So you found them all. That is not enough! Put them on my table, exactly in the order of my recipe.");
		break;
	case TASKS_DONE:
		gameState = WON;
		break;
	}
}

// Fills the hearts and remembers this moment. A player who loses goes on from here
static void reachCheckpoint()
{
	player.hearts = 3.0f;
	saveCheckpoint();
}

static void finishFlag()
{
	finishTask();
	reachCheckpoint();
}

void interact()
{
	int item = getItemInReach();
	Node* catapult = getCatapultInReach();

	if (item != NO_ITEM)
	{
		takeItem(item);
		if (item <= GOLDEN_FLAG)
			finishFlag();
		else if (item == KEY)
			showMessage("Chris", "You have the key! Chef's cabin is east of the campfire.");
		else if (countIngredients() == INGREDIENT_COUNT)
			finishTask();
		saveCheckpoint();		// nobody has to find an ingredient twice
	}
	else if (catapult != nullptr)
	{
		throwPlayer(catapult->position + glm::vec3(0.0f, 1.5f, 0.0f));		// the player sits in its spoon
	}
	else if (heldItem != NO_ITEM && (isAtDoor() || isAtTable()))
	{
		useItem(heldItem);
	}
}

// Puts the next ingredient on the table. A wrong one sends all of them back to the inventory
static void placeIngredient(int item)
{
	if (item == recipe[placedIngredients])
	{
		removeItem(item);

		Node* node = scene->find(ITEMS[item].name);
		int column = placedIngredients % 5;		// two rows of five
		int row = placedIngredients / 5;
		node->position = scene->find("Table")->position + glm::vec3(-1.4f + 0.7f * column, 1.3f, 0.4f - 0.8f * row);
		node->visible = true;

		placedIngredients++;
		if (placedIngredients == (int)recipe.size())
			finishTask();
		else
			showMessage("Chef", "Hmm. Correct. Next one!");
	}
	else
	{
		for (int i = 0; i < placedIngredients; i++)
		{
			scene->find(ITEMS[recipe[i]].name)->visible = false;
			addItem(recipe[i]);
		}
		placedIngredients = 0;
		showMessage("Chef", "WRONG! That is not my recipe! Take everything back and start again!");
	}
}

void useItem(int item)
{
	if (item == KEY && isAtDoor())
	{
		doorOpen = true;
		removeItem(KEY);
		showMessage("Chris", "The door is open. Good luck, Chef is in a very bad mood today!");
	}
	else if (item >= FIRST_INGREDIENT && item <= LAST_INGREDIENT && isAtTable())
	{
		placeIngredient(item);
	}
	else if (item <= GOLDEN_FLAG)
	{
		showMessage("Chris", "Nice trophy! But a flag does not open anything.");
	}
	else
	{
		showMessage("Chris", item == KEY ? "The key only works at the door of Chef's cabin." : "The ingredients belong on the big table.");
	}
}

// The first visit lights a campfire
static void updateCampfires()
{
	for (std::unique_ptr<Node>& campfire : environment->find("Checkpoints")->children)
	{
		Node* flame = campfire->find("Flame");
		if (!flame->visible && isNear(campfire.get(), CAMPFIRE_DISTANCE))
		{
			flame->visible = true;
			showMessage("Chris", "A campfire! Your hearts are full again. If you lose, you go on from here.");
			reachCheckpoint();
		}
	}
}

// The lagoon opens after the red flag and the mountain after the blue flag
static void openGates()
{
	scene->find("Bars 2")->visible = currentTask < TASK_BLUE_FLAG;
	scene->find("Bars 3")->visible = currentTask < TASK_GOLDEN_FLAG;
}

void updateTasks(float dt)
{
	// A flag is taken by touching it, like in the 2D game
	if (currentTask <= TASK_GOLDEN_FLAG && isNear(scene->find(ITEMS[currentTask].name), FLAG_DISTANCE))
	{
		takeItem(currentTask);
		finishFlag();
	}

	if (currentScene == CAMP)
	{
		updateCampfires();
		openGates();
	}

	// The door turns around its hinges. When it is open, the second scene starts to load
	if (currentTask == TASK_CABIN && doorOpen)
	{
		Node* door = scene->find("Door");
		door->rotation.y -= DOOR_SPEED * dt;
		if (door->rotation.y < DOOR_ANGLE)
			loadScene(KITCHEN);
	}
}
