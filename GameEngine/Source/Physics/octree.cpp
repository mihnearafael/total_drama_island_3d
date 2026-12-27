#include "octree.hpp"

static const size_t FEW_TRIANGLES = 20;
static const int LARGEST_DEPTH = 8;

// A triangle that crosses the border between two cubes belongs to both
Octree::Octree(const Box& box, const std::vector<Triangle>& allTriangles, int depth) :
	box(box)
{
	for (const Triangle& triangle : allTriangles)
		if (overlaps(triangle.box, box))
			triangles.push_back(triangle);

	if (triangles.size() <= FEW_TRIANGLES || depth == LARGEST_DEPTH)
		return;

	// Cut the cube in half along each axis: 2 x 2 x 2 = 8 smaller cubes
	glm::vec3 half = (box.max - box.min) * 0.5f;
	for (int i = 0; i < 8; i++)
	{
		glm::vec3 corner = box.min + half * glm::vec3(i % 2, i / 2 % 2, i / 4);
		children[i] = std::make_unique<Octree>(Box{ corner, corner + half }, triangles, depth + 1);
	}
	triangles.clear();
	triangles.shrink_to_fit();		// gives the memory back
}

void Octree::find(const Box& place, std::vector<Triangle>& found) const
{
	if (!overlaps(box, place))
		return;

	for (const Triangle& triangle : triangles)
		if (overlaps(triangle.box, place))
			found.push_back(triangle);

	for (const std::unique_ptr<Octree>& child : children)
		if (child != nullptr)
			child->find(place, found);
}
