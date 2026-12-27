// A bot that plays the game like a person: only with keys and mouse clicks
#pragma once
#include "driver.hpp"

struct Result
{
	bool won = false;
	int deaths = 0;
	double seconds = 0;
	std::string problem;		// why the bot gave up, empty if it did not
};

// From the main menu to the winning screen. firstScene = CAMP or KITCHEN
Result playGame(int camper, int firstScene, unsigned seed);

// Only one of the three flags, from the middle of the camp until the player has landed there again
Result playTrial(int camper, int task, unsigned seed);

// Only the recipe: all ingredients are in the inventory, the player stands where the last one was
Result playRecipe(int camper, int lastIngredient, unsigned seed);

// The rules that must hold in every frame, whatever the player does
void checkWorld();

extern int hits;						// how many times the player lost hearts
extern bool taskWasChanged;			// set by a test that jumps to another task
extern bool playerWasMoved;			// set by a test that puts the player somewhere else
extern long onSurface, onFoot, wedged;	// how often the feet were exactly on a surface, at an edge, or between two things

// One frame, then all the rules
void step(double seconds = 1.0 / 60.0);

// Walks to a place with the keys. Returns false if it did not arrive in time
bool walkTo(glm::vec3 goal, float closeEnough, double timeLimit);

extern double frameTime;		// used by the bot for every frame, so the same game can be played at 20 or 240 FPS
void disturb();				// CHAOS=1: pauses, loads, resizes and freezes while the bot plays
