#pragma once

#include <vector>

#include "../Globals/globals.hpp"
#include "../Shaders/shader.hpp"

// A torch, a lamp or a fire
struct PointLight
{
	glm::vec3 position;
	glm::vec3 color;
	bool flickers;
};

extern std::vector<PointLight> pointLights;

// The sun is the light of Lab 9: lightPos and lightColor from the globals
extern glm::vec3 ambientColor;
extern glm::vec3 skyColor;
extern bool isNight;

// A lamp with a cone of light: the flashlight of the player or the lamp above the table
extern glm::vec3 spotPosition;
extern glm::vec3 spotDirection;
extern glm::vec3 spotColor;

void updateDayAndNight();
void sendLights(Shader& shader);
