#include "lights.hpp"

#include <algorithm>

#include "../Game/game.hpp"
#include "scene.hpp"

static const int MAX_LIGHTS = 16;			// the same number is in SimpleFragmentShader.frag
static const float DAY_LENGTH = 120.0f;		// seconds
static const float SUN_DISTANCE = 400.0f;

std::vector<PointLight> pointLights;
static std::vector<PointLight> closeLights;		// at most MAX_LIGHTS of them, for the current frame

glm::vec3 ambientColor(0.4f);
glm::vec3 skyColor(0.45f, 0.75f, 0.95f);
bool isNight = false;
static float dayStrength = 1.0f;			// 0 = night, 1 = day
float fireStrength = 1.0f;

glm::vec3 spotPosition(0.0f);
glm::vec3 spotDirection(0.0f, -1.0f, 0.0f);
glm::vec3 spotColor(0.0f);

// The sun goes around the island. When it is below the horizon, the moon shines from the other side
void updateDayAndNight()
{
	float angle = glm::radians(50.0f + 360.0f * (float)(gameTime / DAY_LENGTH));		// the game starts in the morning, with the sun at 50 degrees
	float height = std::sin(angle) + 0.25f;			// + 0.25: the day is longer than the night
	dayStrength = glm::smoothstep(-0.15f, 0.25f, height);
	float sunset = std::max(0.0f, 1.0f - std::abs(height - 0.1f) / 0.35f);		// 1 = the sun is just above the horizon, 0 = it is far from there

	glm::vec3 sunDirection = glm::normalize(glm::vec3(std::cos(angle), height, 0.45f));
	isNight = height < 0.0f;
	if (isNight)
		sunDirection = glm::normalize(glm::vec3(-std::cos(angle), 0.8f, 0.45f));

	// The real sun is so far away that it seems to move with us, so its distance to the camera is always the same
	lightPos = camera.position + sunDirection * SUN_DISTANCE;
	fireStrength = glm::mix(1.0f, 0.35f, dayStrength);
	lightColor = glm::mix(glm::vec3(0.26f, 0.32f, 0.52f), glm::vec3(0.72f, 0.66f, 0.55f), dayStrength);
	ambientColor = glm::mix(glm::vec3(0.20f, 0.23f, 0.36f), glm::vec3(0.42f, 0.43f, 0.46f), dayStrength);

	skyColor = glm::mix(glm::vec3(0.03f, 0.05f, 0.14f), glm::vec3(0.45f, 0.75f, 0.95f), dayStrength);
	skyColor = glm::mix(skyColor, glm::vec3(0.95f, 0.55f, 0.32f), sunset * 0.7f);
}

static void addFlame(Node* parent, glm::vec3 position, float size, const char* texture, glm::vec3 color, bool isBurning)
{
	Node* flame = addObject(parent, "Flame", "flame", texture, position);
	flame->shader = flameShader.get();
	flame->scale = glm::vec3(size);
	flame->visible = isBurning;
	pointLights.push_back({ parent->getWorldPosition() + position + glm::vec3(0.0f, size, 0.0f), color, true, flame });
}

void addTorch(Node* parent, glm::vec3 position, bool isBlue)
{
	Node* torch = addObject(parent, "Torch", "torch", isBlue ? "ice" : "camp", position, 0.0f, SOLID);
	glm::vec3 color = isBlue ? glm::vec3(0.55f, 1.0f, 1.8f) : glm::vec3(1.6f, 0.95f, 0.45f);
	addFlame(torch, glm::vec3(0.0f, 2.1f, 0.0f), 0.7f, isBlue ? "fire_ice" : "fire", color, true);
}

void addCampfire(Node* parent, const std::string& name, glm::vec3 position, bool isBurning)
{
	Node* campfire = addObject(parent, name, "campfire", "camp", position, 0.0f, SOLID);
	addFlame(campfire, glm::vec3(0.0f, 0.2f, 0.0f), 1.7f, "fire", glm::vec3(2.4f, 1.3f, 0.5f), isBurning);
}

// Fires are never still: two sines with different speeds look random. The place makes every fire different
static float getFlicker(glm::vec3 place)
{
	return 0.85f + 0.15f * (float)(std::sin(gameTime * 11.0 + place.x) * std::sin(gameTime * 7.3 + place.z));
}

static bool isCloser(const PointLight& a, const PointLight& b)
{
	return glm::distance(a.position, camera.position) < glm::distance(b.position, camera.position);
}

void findCloseLights()
{
	closeLights.clear();
	for (const PointLight& light : pointLights)
		if (light.flame == nullptr || light.flame->visible)
			closeLights.push_back(light);

	std::sort(closeLights.begin(), closeLights.end(), isCloser);
	if (closeLights.size() > MAX_LIGHTS)
		closeLights.erase(closeLights.begin() + MAX_LIGHTS, closeLights.end());
}

void sendLights(Shader& shader)
{
	glm::vec3 positions[MAX_LIGHTS];
	glm::vec3 colors[MAX_LIGHTS];
	int count = (int)closeLights.size();

	for (int i = 0; i < count; i++)
	{
		positions[i] = closeLights[i].position;
		colors[i] = closeLights[i].color * (closeLights[i].flickers ? fireStrength * getFlicker(closeLights[i].position) : 1.0f);
	}

	int id = shader.getId();
	glUniform3fv(glGetUniformLocation(id, "lightPos"), 1, glm::value_ptr(lightPos));
	glUniform3fv(glGetUniformLocation(id, "lightColor"), 1, glm::value_ptr(lightColor));
	glUniform3fv(glGetUniformLocation(id, "ambientColor"), 1, glm::value_ptr(ambientColor));
	glUniform3fv(glGetUniformLocation(id, "skyColor"), 1, glm::value_ptr(skyColor));

	glUniform1f(glGetUniformLocation(id, "dayStrength"), dayStrength);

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
