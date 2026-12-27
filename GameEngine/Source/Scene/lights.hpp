#pragma once

#include <string>
#include <vector>

#include "../Globals/globals.hpp"
#include "node.hpp"

// A torch, a lamp or a fire
struct PointLight
{
	glm::vec3 position;
	glm::vec3 color;
	bool flickers;
	const Node* flame = nullptr;		// a fire gives light only while its flame is visible
};

extern std::vector<PointLight> pointLights;

// The sun is the light of Lab 9: lightPos and lightColor from the globals
extern glm::vec3 ambientColor;
extern glm::vec3 skyColor;
extern bool isNight;
extern float dayStrength;			// 0 = night, 1 = day
extern float fireStrength;		// 1 in the dark, less in the light of the day

// A lamp with a cone of light: the flashlight of the player or the lamp above the table
extern glm::vec3 spotPosition;
extern glm::vec3 spotDirection;
extern glm::vec3 spotColor;

// Objects that give light. The flame is their child
void addTorch(Node* parent, glm::vec3 position, bool isBlue = false);
void addCampfire(Node* parent, const std::string& name, glm::vec3 position, bool isBurning);

void updateDayAndNight();

// Chooses the lights around the camera, once for every frame, and then gives them to a shader
void findCloseLights();
void sendLights(Shader& shader);
