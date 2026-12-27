#pragma once

enum GameState { MENU, LOADING, STORY, PLAYING, INVENTORY, PAUSED, LOST, WON };
enum SceneNumber { CAMP = 1, KITCHEN = 2 };
enum Character { GWEN, DUNCAN };

extern GameState gameState;
extern int currentScene;
extern int character;
extern double gameTime;		// seconds of play, it stands still in the menus

void loadScene(int number);
void updateGame();
void drawGame();
