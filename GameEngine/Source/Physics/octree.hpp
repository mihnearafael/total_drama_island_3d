#pragma once

#include <memory>
#include <vector>

#include "triangle.hpp"

// Lecture 13: a cube of space that is divided into 8 smaller cubes, and so on, until each one has only a few triangles.
// Whoever looks for the triangles around a place skips all the cubes that are somewhere else
class Octree
{
	private:
		Box box;
		std::vector<Triangle> triangles;		// empty if the cube is divided
		std::unique_ptr<Octree> children[8];

	public:
		Octree(const Box& box, const std::vector<Triangle>& allTriangles, int depth = 0);

		// Adds the triangles around a place to the list
		void find(const Box& place, std::vector<Triangle>& found) const;
};
