#include "terrain.hpp"

#include <cmath>
#include <vector>

#include "trails.hpp"

static const int SQUARES = 150;							// the ground is a grid of 150 x 150 squares
static const float SQUARE = 4.0f;						// the side of a square in meters
static const float BORDER = SQUARES * SQUARE / 2.0f;	// the grid goes from -300 to 300

static float heights[SQUARES + 1][SQUARES + 1];			// at the corners of the squares

// Lab 10: the wave formula y = 2A * ((sin(D . (x, z) * w) + 1) / 2)^2, where w = 2 * pi / L
// A = height of the wave, D = its direction, L = its length
static float wave(float A, glm::vec2 D, float L, glm::vec2 point)
{
	float w = 2.0f * 3.14159f / L;
	return 2.0f * A * std::pow((std::sin(glm::dot(D, point) * w) + 1.0f) / 2.0f, 2.0f);
}

static float calculateHeight(glm::vec2 point)
{
	// The lagoon in the east is a long lake around a line that starts at x = 72
	glm::vec2 middle(glm::max(point.x, 72.0f), 4.0f - 0.12f * (glm::max(point.x, 72.0f) - 72.0f));
	float toLagoon = glm::distance(point, middle);
	float toCenter = glm::distance(point, glm::vec2(-12.0f, -45.0f));

	// Three waves added together make the mountains
	float mountains = wave(9.0f, glm::vec2(1.0f, 0.0f), 120.0f, point)
		+ wave(7.0f, glm::vec2(0.0f, 1.0f), 95.0f, point)
		+ wave(3.0f, glm::vec2(0.7f, 0.7f), 50.0f, point);

	// They need space: near the trails, the lagoon, the beach and the coast they become lower, until the ground is flat
	float space = glm::min(getTrailDistance(point) - 14.0f, toLagoon - 40.0f);
	space = glm::min(space, glm::min(45.0f - point.y, 220.0f - toCenter));
	float height = mountains * glm::smoothstep(0.0f, 65.0f, space);

	// Under the mountains the ground has the height of the trails, but around the lagoon it is as low as the camp
	height += glm::mix(CAMP_CENTER.y, getTrailHeight(point), glm::smoothstep(30.0f, 85.0f, toLagoon));

	// The water of the lagoon, of the beach in the south and of the sea all around
	height = glm::mix(-4.0f, height, glm::smoothstep(27.0f, 41.0f, toLagoon));
	height = glm::mix(height, -5.0f, glm::smoothstep(32.0f, 62.0f, point.y));
	return glm::mix(height, -5.0f, glm::smoothstep(200.0f, 255.0f, toCenter));
}

void calculateTerrain()
{
	for (int i = 0; i <= SQUARES; i++)
		for (int j = 0; j <= SQUARES; j++)
			heights[i][j] = calculateHeight(glm::vec2(i, j) * SQUARE - glm::vec2(BORDER));
}

std::unique_ptr<Mesh> createTerrain()
{
	std::vector<Vertex> vertices;

	for (int i = 0; i <= SQUARES; i++)
	{
		for (int j = 0; j <= SQUARES; j++)
		{
			float x = i * SQUARE - BORDER;
			float z = j * SQUARE - BORDER;

			// The normal comes from the slope between the neighbours. The shader needs the distance to the trail for the sand
			float slopeX = getTerrainHeight(x + 1.0f, z) - getTerrainHeight(x - 1.0f, z);
			float slopeZ = getTerrainHeight(x, z + 1.0f) - getTerrainHeight(x, z - 1.0f);
			vertices.push_back(Vertex(glm::vec3(x, heights[i][j], z), glm::normalize(glm::vec3(-slopeX, 2.0f, -slopeZ)),
				glm::vec2(getTrailDistance(glm::vec2(x, z)), 0.0f)));
		}
	}

	return std::make_unique<Mesh>(vertices, getGridIndices(SQUARES), std::vector<Texture>());
}

// The cut of each square goes from its first corner to the opposite one
std::vector<int> getGridIndices(int squares)
{
	std::vector<int> indices;

	for (int i = 0; i < squares; i++)
	{
		for (int j = 0; j < squares; j++)
		{
			int first = i * (squares + 1) + j;
			int next = first + squares + 1;		// the neighbour along Ox
			for (int index : { first, next + 1, next, first, first + 1, next + 1 })
				indices.push_back(index);
		}
	}

	return indices;
}

// The feet must be on the same triangles that are drawn, so this finds the right one and the height on it
float getTerrainHeight(float x, float z)
{
	// The number of the square, and the place inside it from 0 to 1
	float gridX = glm::clamp((x + BORDER) / SQUARE, 0.0f, SQUARES - 0.001f);
	float gridZ = glm::clamp((z + BORDER) / SQUARE, 0.0f, SQUARES - 0.001f);
	int i = (int)gridX;
	int j = (int)gridZ;
	float partX = gridX - i;
	float partZ = gridZ - j;

	// The third corner depends on the side of the cut
	float first = heights[i][j];
	float opposite = heights[i + 1][j + 1];
	if (partX > partZ)
		return first + partX * (heights[i + 1][j] - first) + partZ * (opposite - heights[i + 1][j]);

	return first + partZ * (heights[i][j + 1] - first) + partX * (opposite - heights[i][j + 1]);
}
