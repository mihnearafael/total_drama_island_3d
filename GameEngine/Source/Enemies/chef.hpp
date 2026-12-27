#pragma once

#include "glm/glm.hpp"

// Chef follows the player through the kitchen
void createChef(glm::vec3 position);

// Finds out on which squares of the floor Chef can stand, then adds Chef himself to the obstacles
void findFreeSquares();
void updateChef(float dt);

// Seconds in which Chef stands still after he has hit the player
extern float chefWaitTime;
