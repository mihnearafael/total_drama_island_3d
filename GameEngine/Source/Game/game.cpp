#include "game.hpp"

#include <algorithm>
#include <cmath>

#include "imgui/imgui.h"

#include "../Enemies/barrels.hpp"
#include "../Enemies/chef.hpp"
#include "../Enemies/traps.hpp"
#include "../Globals/globals.hpp"
#include "../Gui/gui.hpp"
#include "../Items/inventory.hpp"
#include "../Items/pickups.hpp"
#include "../Physics/physics.hpp"
#include "../Player/followCamera.hpp"
#include "../Player/player.hpp"
#include "../Save/save.hpp"
#include "../Scene/camp.hpp"
#include "../Scene/scenery.hpp"
#include "../Scene/kitchen.hpp"
#include "../Scene/lights.hpp"
#include "../Scene/platforms.hpp"
#include "../Scene/scene.hpp"
#include "../Tasks/tasks.hpp"

static const float LONGEST_FRAME = 0.1f;		// after a freeze, or on a very slow computer, the game does not try to catch up
static const float LONGEST_STEP = 1.0f / 120.0f;

GameState gameState = MENU;
int currentScene = CAMP;
int character = GWEN;
double gameTime = 0.0;
std::mt19937 randomNumbers(std::random_device{}());

// The scene is not changed in the middle of a frame, because the frame still draws the old textures
static bool sceneRequested = false;

float getDifficulty()
{
	return character == DUNCAN ? 1.2f : 1.0f;
}

void startNewGame(int sceneNumber)
{
	player = Player();
	inventory.clear();
	heldItem = NO_ITEM;
	marshmallows = 0;
	allMarshmallows = 0;
	gameTime = 0.0;
	loadScene(sceneNumber);
}

void loadScene(int sceneNumber)
{
	currentScene = sceneNumber;
	gameState = LOADING;
	sceneRequested = true;
}

// Builds the scene graph. The models are read afterwards, one per frame, while the loading screen is shown
static void buildScene()
{
	deleteScene();
	createScene();
	startTasks(currentScene);

	if (currentScene == CAMP)
	{
		buildCamp();
		createBarrels();
		createPlayer(glm::vec3(0.0f, 0.2f, 55.0f), 180.0f);
		resetCamera(180.0f);
	}
	else
	{
		buildKitchen();
		createChef(glm::vec3(8.5f, 0.0f, -4.5f));
		createPlayer(glm::vec3(0.0f, 0.0f, 4.0f), 180.0f);
		resetCamera(180.0f);
		player.hearts = std::max(player.hearts, 2.0f);		// nobody starts the kitchen almost eliminated
	}

	createTraps();

	// The flags stay in the inventory, so every scene needs their models, also when a saved game brings them back
	for (int item = RED_FLAG; item <= GOLDEN_FLAG; item++)
		getModel(ITEMS[item].file, ITEMS[item].textures);
}

static void updateLoading()
{
	if (sceneRequested)
	{
		buildScene();
		sceneRequested = false;
	}
	else if (!loadNextModel())
	{
		if (!restoreGame())
		{
			gameState = STORY;		// a new game starts with the story
			saveCheckpoint();
		}

		findObstacles();
		if (currentScene == KITCHEN)
			findFreeSquares();
		updateCamera();
	}
}

// One small step of the world
static void updateWorld(float dt)
{
	gameTime += dt;
	updatePlayer(dt);

	if (currentScene == CAMP)
	{
		updateCamp();
		updateScenery();
		updatePlatforms(dt);
		updateBarrels(dt);
	}
	else
	{
		updateKitchen();
		updateChef(dt);
	}
	updateTraps(dt);

	if (player.hearts <= 0.0f)
	{
		gameState = LOST;
		return;
	}

	updatePickups();
	updateTasks(dt);
}

// True only in the frame in which the key goes down
static bool isJustPressed(ImGuiKey key)
{
	return ImGui::IsKeyPressed(key, false);
}

// The game can be saved and loaded at any point
static void readSaveKeys()
{
	if (isJustPressed(ImGuiKey_F5))
		saveGame();
	else if (isJustPressed(ImGuiKey_F9))
		loadGame();
}

static void updatePlaying()
{
	if (isJustPressed(ImGuiKey_Space))
		jumpPlayer();
	if (isJustPressed(ImGuiKey_E))
		interact();

	// A long frame is cut into small steps, so nothing can jump through a wall
	float time = std::min((float)deltaTime, LONGEST_FRAME);
	int steps = (int)std::ceil(time / LONGEST_STEP);
	for (int i = 0; i < steps && gameState == PLAYING; i++)
		updateWorld(time / steps);

	updateCamera();

	if (gameState != PLAYING)
		return;
	if (isJustPressed(ImGuiKey_I))
		gameState = INVENTORY;
	else if (isJustPressed(ImGuiKey_Escape))
		gameState = PAUSED;
	else
		readSaveKeys();
}

// Every state reads only its own keys
void updateGame()
{
	messageTime = std::max(0.0f, messageTime - (float)deltaTime);

	switch (gameState)
	{
	case LOADING:
		updateLoading();
		break;
	case STORY:
		if (isJustPressed(ImGuiKey_Enter))
			gameState = PLAYING;
		readSaveKeys();
		break;
	case PLAYING:
		updatePlaying();
		break;
	case INVENTORY:
		if (isJustPressed(ImGuiKey_I) || isJustPressed(ImGuiKey_Escape))
			gameState = PLAYING;
		readSaveKeys();
		break;
	case PAUSED:
		if (isJustPressed(ImGuiKey_Escape))
			gameState = PLAYING;
		readSaveKeys();
		break;
	case LOST:
	case WON:
		if (isJustPressed(ImGuiKey_Enter))
			gameState = MENU;
		break;
	case MENU:
		break;
	}
}

void drawGame()
{
	glClearColor(skyColor.r, skyColor.g, skyColor.b, 1.0f);
	window.clear();

	if (gameState != MENU && gameState != LOADING)
		drawScene();

	drawGui();
}
