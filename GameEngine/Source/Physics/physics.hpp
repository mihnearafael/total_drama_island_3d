#pragma once

#include <vector>

#include "glm/glm.hpp"

// A box with its sides parallel to the axes
struct Box
{
	glm::vec3 min;
	glm::vec3 max;
	bool invisible;		// the air above a fence: it stops the player, but not the camera
};

extern std::vector<Box> obstacles;

// Makes the boxes of all solid objects in the scene graph
void findObstacles();

bool overlaps(const Box& a, const Box& b);
float getGroundHeight(float x, float z);

// Moves a body that stands at this position and stops it at every obstacle
void moveBody(glm::vec3& position, glm::vec3& velocity, bool& onGround, float dt);

// The box of a body: position is the point between its feet
Box getBodyBox(glm::vec3 position);

// How far something can go in a direction before it meets an obstacle, the ground or the water. halfSize = half of its width
float getFreeDistance(glm::vec3 start, glm::vec3 direction, float length, float halfSize);
