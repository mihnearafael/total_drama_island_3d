#include "player.hpp"

#include <cmath>

#include "../Game/game.hpp"
#include "../Globals/globals.hpp"
#include "../Scene/character.hpp"
#include "../Scene/lights.hpp"
#include "../Scene/scene.hpp"
#include "../Scene/terrain.hpp"

// The numbers of the 2D game, 5 times larger
static const float RUN_SPEED = 4.5f;
static const float SPRINT_SPEED = 6.75f;
static const float JUMP_SPEED = 10.0f;
static const float SECOND_JUMP_SPEED = 8.0f;
static const float HARD_HIT_SPEED = 5.0f;
static const float INVULNERABLE_TIME = 1.5f;

static const float TURN_SPEED = 720.0f;		// degrees in a second

Player player;

void createPlayer(glm::vec3 position, float turn)
{
	float hearts = player.hearts;
	player = Player();
	player.hearts = hearts;
	player.safePosition = position;

	player.node = scene->find("Player");
	player.node->position = position;
	player.node->rotation.y = turn;
	buildCharacter(player.node, character == GWEN ? "gwen" : "duncan", character == GWEN ? "hair_gwen" : "hair_duncan");

	Node* flashlight = player.node->addChild("Flashlight");
	flashlight->position = glm::vec3(0.0f, 1.3f, 0.3f);
}

glm::vec3 getPlayerCenter()
{
	return player.node->position + glm::vec3(0.0f, 0.9f, 0.0f);
}

void jumpPlayer()
{
	if (player.onGround)
	{
		player.velocity.y = JUMP_SPEED;
		player.onGround = false;
	}
	else if (player.canJumpAgain)
	{
		player.velocity.y = SECOND_JUMP_SPEED;
		player.canJumpAgain = false;
	}
}

float getDamage(float impactSpeed)
{
	return impactSpeed >= HARD_HIT_SPEED ? 1.0f : 0.5f;
}

void hurtPlayer(float damage)
{
	player.hearts -= damage;
	player.invulnerableTime = INVULNERABLE_TIME;
	player.velocity.y = JUMP_SPEED / 2.0f;		// a small hop out of the obstacle
}

// The direction of the pressed keys, on the ground and relative to the camera
static glm::vec3 readDirection()
{
	glm::vec3 front = glm::normalize(glm::vec3(camera.viewDirection.x, 0.0f, camera.viewDirection.z));
	glm::vec3 direction(0.0f);

	if (window.isPressed(GLFW_KEY_W))
		direction += front;
	if (window.isPressed(GLFW_KEY_S))
		direction -= front;
	if (window.isPressed(GLFW_KEY_D))
		direction += camera.right;
	if (window.isPressed(GLFW_KEY_A))
		direction -= camera.right;

	// Opposite keys cancel each other: a vector of length 0 cannot be normalized
	if (glm::length(direction) < 0.1f)
		return glm::vec3(0.0f);

	return glm::normalize(direction);
}

// Turns the player around Oy, on the shorter side, until it looks where it goes
static void turnPlayer(glm::vec3 direction, float dt)
{
	float target = glm::degrees(std::atan2(direction.x, direction.z));
	float difference = std::remainder(target - player.node->rotation.y, 360.0f);
	player.node->rotation.y += glm::clamp(difference, -TURN_SPEED * dt, TURN_SPEED * dt);
}

// The flashlight is a child of the player, so its matrix already follows every move and turn
static void updateFlashlight()
{
	glm::mat4 matrix = player.node->find("Flashlight")->getWorldMatrix();
	spotPosition = glm::vec3(matrix[3]);
	spotDirection = glm::normalize(glm::vec3(matrix * glm::vec4(0.0f, -0.25f, 1.0f, 0.0f)));
	spotColor = isNight ? glm::vec3(3.0f, 2.9f, 2.5f) : glm::vec3(0.0f);
}

void updatePlayer(float dt)
{
	glm::vec3 direction = readDirection();
	float speed = window.isPressed(GLFW_KEY_LEFT_SHIFT) ? SPRINT_SPEED : RUN_SPEED;

	player.velocity.x = direction.x * speed;
	player.velocity.z = direction.z * speed;
	moveBody(player.node->position, player.velocity, player.onGround, dt);

	bool moves = direction != glm::vec3(0.0f);
	if (moves)
	{
		turnPlayer(direction, dt);
		player.stepPhase += 2.2f * speed * dt;
	}
	animateWalk(player.node, player.stepPhase, moves ? 1.0f : 0.0f);

	if (player.onGround)
	{
		player.canJumpAgain = true;
		if (player.node->position.y > WATER_LEVEL)
			player.safePosition = player.node->position;
	}

	// Fell into the water: a whole heart, then back to the last dry place
	if (player.node->position.y < WATER_LEVEL - 0.6f)
	{
		hurtPlayer(1.0f);
		player.node->position = player.safePosition;
		player.velocity = glm::vec3(0.0f);
	}

	// After a hit the player blinks
	player.invulnerableTime = std::max(0.0f, player.invulnerableTime - dt);
	player.node->find("Body")->visible = std::fmod(player.invulnerableTime, 0.2f) < 0.12f;

	if (currentScene == CAMP)
		updateFlashlight();
}
