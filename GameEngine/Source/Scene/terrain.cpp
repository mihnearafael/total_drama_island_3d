#include "terrain.hpp"

#include <cmath>

#include "glm/glm.hpp"

// Lab 10: the wave formula y = 2A * ((sin(D . (x, z) * w) + 1) / 2)^2, where w = 2 * pi / L
// A = height of the wave, D = its direction, L = its length
static float wave(float A, glm::vec2 D, float L, glm::vec2 point)
{
	float w = 2.0f * 3.14159f / L;
	return 2.0f * A * std::pow((std::sin(glm::dot(D, point) * w) + 1.0f) / 2.0f, 2.0f);
}

float getTerrainHeight(float x, float z)
{
	glm::vec2 point(x, z);

	// Three waves added together: almost flat in the camp, high mountains around it
	float mountains = wave(10.0f, glm::vec2(1.0f, 0.0f), 60.0f, point)
		+ wave(8.0f, glm::vec2(0.0f, 1.0f), 45.0f, point)
		+ wave(5.0f, glm::vec2(0.7f, 0.7f), 25.0f, point);
	float height = mountains * glm::mix(0.02f, 1.0f, glm::smoothstep(62.0f, 105.0f, glm::length(point)));

	// The hill of the golden flag, the lagoon in the east and the sea in the south
	height += 11.0f * (1.0f - glm::smoothstep(6.0f, 42.0f, glm::distance(point, glm::vec2(0.0f, -60.0f))));
	height = glm::mix(height, -4.0f, 1.0f - glm::smoothstep(17.0f, 24.0f, glm::distance(point, glm::vec2(56.0f, 10.0f))));
	height = glm::mix(height, -5.0f, glm::smoothstep(40.0f, 55.0f, z));

	return height;
}
