// Finds the way through the long trials: the bot tries many short plans with the real rules of the game, then presses the keys of the best one
#pragma once
#include <functional>
#include <random>
#include <vector>
#include "driver.hpp"

// A guide knows for every place how many meters are left, and where to look from there
struct Guide
{
	std::function<float(glm::vec3 from, glm::vec3* ahead)> look;		// ahead can be nullptr
	glm::vec3 end;
};
typedef std::function<Guide()> Way;		// asked again and again, because a raft moves

extern int plansForEachStep;		// how many plans the bot compares. With fewer plans it plays like a clumsy person
extern std::mt19937 pilotRandom;	// another player in each game
extern int mistakes;				// in percent: how often it presses the wrong keys, or the right ones too late
extern long plansTried, simulatedSteps;

// Runs along the way until its end. Returns false if it did not arrive in time or lost
bool followWay(const Way& way, float closeEnough, double timeLimit);

Way getAlleyWay();
Way getMountainWay();
Way getLagoonWay();

// Somebody who does not look: runs straight at every row of traps, with or without jumps. Prints how often each row lets them through
void testBlindRunner(int tries);
