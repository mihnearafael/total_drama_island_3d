#include "game.hpp"

#include <algorithm>
#include <cmath>

#include "imgui/imgui.h"

#include "../Globals/globals.hpp"
#include "../Gui/gui.hpp"
#include "../Physics/physics.hpp"
#include "../Player/followCamera.hpp"
#include "../Player/player.hpp"
#include "../Scene/camp.hpp"
#include "../Scene/lights.hpp"
#include "../Scene/scene.hpp"

static const float LONGEST_FRAME = 0.25f;		// after a freeze the game does not try to catch up
static const float LONGEST_STEP = 1.0f / 120.0f;

GameState gameState = MENU;
int currentScene = CAMP;
int character = GWEN;
double gameTime = 0.0;

// The scene is not changed in the middle of a frame, because the frame still draws the old textures
static bool sceneRequested = false;

void loadScene(int number)
{
	currentScene = number;
	gameState = LOADING;
	sceneRequested = true;
}

// Builds the scene graph. Its models are read afterwards, one per frame, while the loading screen is shown
static void buildScene()
{
	deleteScene();
	createScene();
	gameTime = 0.0;

	buildCamp();
	createPlayer(glm::vec3(0.0f, 0.3f, 55.0f), 180.0f);
	resetCamera(180.0f);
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
		findObstacles();
		gameState = PLAYING;
	}
}

// One small step of the world
static void updateWorld(float dt)
{
	gameTime += dt;
	updateCamp();
	updatePlayer(dt);
}

static void updatePlaying()
{
	if (ImGui::IsKeyPressed(ImGuiKey_Space, false))
		jumpPlayer();

	// A long frame is cut into small steps, so nothing can jump through a wall
	float time = std::min((float)deltaTime, LONGEST_FRAME);
	int steps = (int)std::ceil(time / LONGEST_STEP);
	for (int i = 0; i < steps && gameState == PLAYING; i++)
		updateWorld(time / steps);

	updateCamera();

	if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
		gameState = PAUSED;
}

void updateGame()
{
	if (gameState == LOADING)
		updateLoading();
	else if (gameState == PLAYING)
		updatePlaying();
}

void drawGame()
{
	glClearColor(skyColor.r, skyColor.g, skyColor.b, 1.0f);
	window.clear();

	if (gameState != MENU && gameState != LOADING)
		drawScene();

	drawGui();
}
