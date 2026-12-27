#include "sea.hpp"

#include <vector>

#include "terrain.hpp"

static const float SQUARE = 2.0f;			// the side of a square around the island, in meters
static const int SQUARES_NEAR = 112;			// from the middle to the end of these small squares
static const int SQUARES_FAR = 14;			// after them every square is larger than the one before
static const float GROWTH = 1.25f;

// The same distances to the east, west, north and south: small squares near the island, large ones at the horizon
static std::vector<float> getGridLines()
{
	std::vector<float> lines = { 0.0f };
	float size = SQUARE;

	for (int i = 1; i <= SQUARES_NEAR + SQUARES_FAR; i++)
	{
		if (i > SQUARES_NEAR)
			size *= GROWTH;
		lines.push_back(lines.back() + size);
		lines.insert(lines.begin(), -lines.back());
	}

	return lines;
}

std::unique_ptr<Mesh> createSea()
{
	std::vector<float> lines = getGridLines();
	std::vector<Vertex> vertices;

	// The shader needs the depth of the water: there are no high waves in shallow water, and foam where it is almost 0
	for (float x : lines)
		for (float z : lines)
			vertices.push_back(Vertex(glm::vec3(x, 0.0f, z), glm::vec3(0.0f, 1.0f, 0.0f), glm::vec2(WATER_LEVEL - getTerrainHeight(x, z), 0.0f)));

	return std::make_unique<Mesh>(vertices, getGridIndices((int)lines.size() - 1), std::vector<Texture>());
}
