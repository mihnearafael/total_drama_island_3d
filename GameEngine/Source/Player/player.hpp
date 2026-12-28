#pragma once

#include "../Physics/physics.hpp"
#include "../Scene/node.hpp"

struct Player
{
	Node* node = nullptr;				// its position is the point between the feet
	glm::vec3 velocity{ 0.0f };
	glm::vec3 impactVelocity{ 0.0f };	// the velocity before something stopped the player, for the damage of the traps
	glm::vec3 safePosition{ 0.0f };		// the last dry place where nothing touched the player, who returns here from the water or when something holds them
	float heldTime = 0.0f;				// for how many seconds something holds a player who wants to move
	glm::vec3 heldPosition{ 0.0f };		// where this began
	bool onGround = true;
	bool canJumpAgain = true;			// one more jump in the air
	float hearts = 3.0f;
	float invulnerableTime = 0.0f;		// seconds in which nothing can hurt the player
	bool hasIdol = false;				// the immunity idol stops the next hit
	float flightTime = 0.0f;			// seconds until a player who was thrown by a catapult lands
	glm::vec3 flightStart{ 0.0f };
	float stepPhase = 0.0f;				// where the walking animation is
};

extern Player player;

// Puts the chosen camper in the scene. The hearts and the idol are kept from the scene before
void createPlayer(glm::vec3 position, float turn);
void updatePlayer(float dt);
void jumpPlayer();

// A fast hit costs a whole heart, a slow one half a heart
float getDamage(float impactSpeed);
void hurtPlayer(float damage);
bool canBeHurt();

// A catapult throws the player over the island, back to the camp
void throwPlayer(glm::vec3 start);

glm::vec3 getPlayerCenter();
