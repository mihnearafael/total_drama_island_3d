// The same world seen in a second way, to check the physics of the game: all triangles in a flat grid instead of the octree, and other formulas
#pragma once
#include <vector>
#include "Physics/triangle.hpp"

void readWorld();												// after a scene was built
const std::vector<Triangle>& allTriangles();					// everything that stands still
std::vector<const Triangle*> trianglesNear(glm::vec3 low, glm::vec3 high);
bool isMovingThingNear(glm::vec3 point);		// a triangle of something that moves, at most 1.5 m away

float distanceTo(const Triangle& t, glm::vec3 point);
float spaceAround(glm::vec3 point, float longest);				// to the closest triangle that stands still
float overlapAt(glm::vec3 p);									// how deep a body at p is inside the things that stand still
bool goesThrough(glm::vec3 from, glm::vec3 to);					// does this way cross a triangle that stands still?

// The highest surface right below or above the point p, not higher than p.y + above. Things that move count too. -1000 if there is none
float surfaceAt(glm::vec3 p, float above);
bool isFreePlace(glm::vec3 p);
