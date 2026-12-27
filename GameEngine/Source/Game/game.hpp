#pragma once

#include <random>

enum GameState { MENU, LOADING, STORY, PLAYING, INVENTORY, PAUSED, LOST, WON };
enum SceneNumber { CAMP = 1, KITCHEN = 2 };
enum Character { GWEN, DUNCAN };

extern GameState gameState;
extern int currentScene;
extern int character;
extern double gameTime;			// seconds of play, it stands still in the menus
extern std::mt19937 randomNumbers;

// Duncan plays the hard version: everything that hurts is 20% faster
float getDifficulty();

// A new game from the menu, with full hearts and an empty inventory
void startNewGame(int sceneNumber);
// Goes to a scene and keeps the hearts and the items
void loadScene(int sceneNumber);

void updateGame();
void drawGame();
