#include "character.hpp"

#include <cmath>

#include "scene.hpp"

static const float SWING_ANGLE = 45.0f;

void buildCharacter(Node* person, const std::string& texture, const std::string& hair, Solid solid)
{
	Node* body = addObject(person, "Body", "torso", texture, glm::vec3(0.0f, 0.75f, 0.0f), 0.0f, solid);
	Node* head = addObject(body, "Head", "head", texture, glm::vec3(0.0f, 0.62f, 0.0f), 0.0f, solid);
	addObject(head, "Hair", hair, texture, glm::vec3(0.0f), 0.0f, solid);

	// The arms turn around the shoulders and the legs around the hips
	addObject(body, "RightArm", "arm", texture, glm::vec3(-0.37f, 0.54f, 0.0f), 0.0f, solid);
	addObject(body, "LeftArm", "arm", texture, glm::vec3(0.37f, 0.54f, 0.0f), 0.0f, solid);
	addObject(person, "RightLeg", "leg", texture, glm::vec3(-0.14f, 0.75f, 0.0f), 0.0f, solid);
	addObject(person, "LeftLeg", "leg", texture, glm::vec3(0.14f, 0.75f, 0.0f), 0.0f, solid);
}

// An arm swings together with the leg on the other side
void animateWalk(Node* person, float phase, float strength)
{
	float angle = SWING_ANGLE * strength * std::sin(phase);

	person->find("RightLeg")->rotation.x = angle;
	person->find("LeftLeg")->rotation.x = -angle;
	person->find("RightArm")->rotation.x = -angle;
	person->find("LeftArm")->rotation.x = angle;
}
