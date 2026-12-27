#pragma once

#include "../Physics/physics.hpp"
#include "../Scene/node.hpp"

struct Player
{
	Node* node = nullptr;				// its position is the point between the feet
	glm::vec3 velocity{ 0.0f };
	glm::vec3 safePosition{ 0.0f };		// the last dry place, the player returns here from the water
	bool onGround = true;
	bool canJumpAgain = true;			// one more jump in the air
	float hearts = 3.0f;
	float invulnerableTime = 0.0f;		// seconds in which nothing can hurt the player
	float stepPhase = 0.0f;				// where the walking animation is
};

extern Player player;

// Puts the chosen camper in the scene. The hearts are kept from the scene before
void createPlayer(glm::vec3 position, float turn);
void updatePlayer(float dt);
void jumpPlayer();

// A fast hit costs a whole heart, a slow one half a heart
float getDamage(float impactSpeed);
void hurtPlayer(float damage);

glm::vec3 getPlayerCenter();
