#pragma once

// Writes the scene graph and the state of the game to savegame.txt, a text file that can be read by people too
void saveGame();

// Starts to load the scene of the saved game. If there is none, the game just goes on
void loadGame();

// Keeps this moment in the memory, and goes back to it when the player has lost
void saveCheckpoint();
void loadCheckpoint();

// Called when the models are ready. Returns false if this is a new game and not a saved one
bool restoreGame();
