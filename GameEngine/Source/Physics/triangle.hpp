#pragma once

#include <vector>

#include "../Scene/node.hpp"

// A box with its sides parallel to the axes
struct Box
{
	glm::vec3 min;
	glm::vec3 max;
};

struct Triangle
{
	glm::vec3 a, b, c;
	glm::vec3 normal;
	Box box;			// the smallest box around it, for quick tests
	bool isMoving;		// does it belong to an object that moves?
};

bool overlaps(const Box& a, const Box& b);

// Adds the triangles of an object that are around a place, exactly as they are drawn
void addTriangles(const Node& node, const Box& place, std::vector<Triangle>& triangles);

// The point of a triangle that is closest to another point
glm::vec3 getClosestPoint(const Triangle& triangle, glm::vec3 point);

// Is the triangle right above or below the place x, z? If yes, height is where
bool getHeightAt(const Triangle& triangle, float x, float z, float& height);
