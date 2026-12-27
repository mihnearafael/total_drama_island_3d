#pragma once

#include "../Globals/globals.hpp"

// Fourteen kinds of traps: on the trails, on the lagoon and in Chef's house. Creates those of the current scene
void createTraps();
void updateTraps(float dt);

// Are these feet in a puddle of grease?
bool isOnGrease(glm::vec3 position);
