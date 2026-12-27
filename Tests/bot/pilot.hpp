// Finds the way through the long trials: the bot tries many short plans with the real rules of the game, then presses the keys of the best one
#pragma once
#include <functional>
#include <vector>
#include "driver.hpp"

typedef std::function<std::vector<glm::vec3>()> Way;		// the points to run along. They are asked again and again, because a raft moves

extern int plansForEachStep;		// how many plans the bot compares. With fewer plans it plays like a clumsy person
extern int mistakes;				// in percent: how often it presses the wrong keys, or the right ones too late
extern long plansTried, simulatedSteps;

// Runs along the way until its end. Returns false if it did not arrive in time or lost
bool followWay(const Way& way, float closeEnough, double timeLimit);

Way getAlleyWay();
Way getMountainWay();
Way getLagoonWay();

// Somebody who does not look: runs straight at every row of traps, with or without jumps. Prints how often each row lets them through
void testBlindRunner(int tries);
