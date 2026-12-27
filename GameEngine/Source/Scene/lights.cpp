#include "lights.hpp"

#include <algorithm>

#include "../Game/game.hpp"

static const int MAX_LIGHTS = 16;			// the same number is in SimpleFragmentShader.frag
static const float DAY_LENGTH = 120.0f;		// seconds
static const float SUN_DISTANCE = 220.0f;

std::vector<PointLight> pointLights;

glm::vec3 ambientColor(0.4f);
glm::vec3 skyColor(0.45f, 0.75f, 0.95f);
bool isNight = false;

glm::vec3 spotPosition(0.0f);
glm::vec3 spotDirection(0.0f, -1.0f, 0.0f);
glm::vec3 spotColor(0.0f);

// The sun goes around the island. When it is below the horizon, the moon shines from the other side
void updateDayAndNight()
{
	float angle = glm::radians(50.0f + 360.0f * (float)(gameTime / DAY_LENGTH));
	float height = std::sin(angle) + 0.25f;			// + 0.25: the day is longer than the night
	float day = glm::smoothstep(-0.15f, 0.25f, height);		// 0 = night, 1 = day
	float sunset = std::max(0.0f, 1.0f - std::abs(height - 0.1f) / 0.35f);

	glm::vec3 sunDirection = glm::normalize(glm::vec3(std::cos(angle), height, 0.45f));
	isNight = height < 0.0f;
	if (isNight)
		sunDirection = glm::normalize(glm::vec3(-std::cos(angle), 0.8f, 0.45f));

	lightPos = sunDirection * SUN_DISTANCE;
	lightColor = glm::mix(glm::vec3(0.26f, 0.32f, 0.52f), glm::vec3(0.72f, 0.66f, 0.55f), day);
	ambientColor = glm::mix(glm::vec3(0.20f, 0.23f, 0.36f), glm::vec3(0.42f, 0.43f, 0.46f), day);

	skyColor = glm::mix(glm::vec3(0.03f, 0.05f, 0.14f), glm::vec3(0.45f, 0.75f, 0.95f), day);
	skyColor = glm::mix(skyColor, glm::vec3(0.95f, 0.55f, 0.32f), sunset * 0.7f);
}

// Fires are never still: two sines with different speeds look random
static float getFlicker(int number)
{
	return 0.85f + 0.15f * (float)(std::sin(gameTime * 11.0 + number) * std::sin(gameTime * 7.3 + 2.0 * number));
}

// Gives a shader all the lights of the scene
void sendLights(Shader& shader)
{
	glm::vec3 positions[MAX_LIGHTS];
	glm::vec3 colors[MAX_LIGHTS];
	int count = std::min((int)pointLights.size(), MAX_LIGHTS);

	for (int i = 0; i < count; i++)
	{
		positions[i] = pointLights[i].position;
		colors[i] = pointLights[i].color * (pointLights[i].flickers ? getFlicker(i) : 1.0f);
	}

	int id = shader.getId();
	glUniform3fv(glGetUniformLocation(id, "lightPos"), 1, glm::value_ptr(lightPos));
	glUniform3fv(glGetUniformLocation(id, "lightColor"), 1, glm::value_ptr(lightColor));
	glUniform3fv(glGetUniformLocation(id, "ambientColor"), 1, glm::value_ptr(ambientColor));
	glUniform3fv(glGetUniformLocation(id, "skyColor"), 1, glm::value_ptr(skyColor));

	glUniform1i(glGetUniformLocation(id, "pointCount"), count);
	if (count > 0)
	{
		glUniform3fv(glGetUniformLocation(id, "pointPositions"), count, glm::value_ptr(positions[0]));
		glUniform3fv(glGetUniformLocation(id, "pointColors"), count, glm::value_ptr(colors[0]));
	}

	glUniform3fv(glGetUniformLocation(id, "spotPosition"), 1, glm::value_ptr(spotPosition));
	glUniform3fv(glGetUniformLocation(id, "spotDirection"), 1, glm::value_ptr(spotDirection));
	glUniform3fv(glGetUniformLocation(id, "spotColor"), 1, glm::value_ptr(spotColor));
}
