#pragma once

#include "../Scene/node.hpp"

// Collects the triangles of all solid objects in the scene graph
void findObstacles();

// The terrain of the island, or the flat floor of the house
float getGroundHeight(float x, float z);

// Is there something under the feet that never moves?
bool isOnStillGround(glm::vec3 position);

// Moves a body one step and stops it at everything that is solid. position = the point between its feet
void moveBody(glm::vec3& position, glm::vec3& velocity, bool& onGround, float dt);

// How deep a body at this position would be inside the objects that stand still. 0 = the place is free
float getOverlap(glm::vec3 position);

// Does a body at this position touch an object? If yes, place is where
bool touchesObject(glm::vec3 position, const Node& node, glm::vec3& place);

// How far a ball can go in a direction before it meets the ground, the water or something that stands still
float getFreeDistance(glm::vec3 start, glm::vec3 direction, float length, float radius);
