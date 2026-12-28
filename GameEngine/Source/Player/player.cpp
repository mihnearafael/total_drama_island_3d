#include "player.hpp"

#include <algorithm>
#include <cmath>

#include "../Enemies/traps.hpp"
#include "../Game/game.hpp"
#include "../Globals/globals.hpp"
#include "../Items/inventory.hpp"
#include "../Scene/character.hpp"
#include "../Scene/lights.hpp"
#include "../Scene/scene.hpp"
#include "../Scene/terrain.hpp"
#include "../Scene/trails.hpp"
#include "../Tasks/tasks.hpp"
#include "followCamera.hpp"

// The numbers of the 2D game, 5 times larger
static const float RUN_SPEED = 4.5f;
static const float SPRINT_SPEED = 6.75f;
static const float JUMP_SPEED = 10.0f;
static const float SECOND_JUMP_SPEED = 6.0f;
static const float HARD_HIT_SPEED = 5.0f;
static const float INVULNERABLE_TIME = 1.5f;
static const float LONGEST_HELD_TIME = 1.0f;
static const float GREASE_GRIP = 1.5f;		// how fast the feet find hold on grease, 1 / seconds

static const float FLIGHT_TIME = 5.0f;
static const float FLIGHT_HEIGHT = 80.0f;	// higher than all the mountains

static const float TURN_SPEED = 720.0f;		// degrees in a second
static const float HOLDING_ANGLE = -65.0f;	// the arm is raised when it holds something

Player player;

void createPlayer(glm::vec3 position, float turn)
{
	float hearts = player.hearts;
	bool hasIdol = player.hasIdol;
	player = Player();
	player.hearts = hearts;
	player.hasIdol = hasIdol;
	player.safePosition = position;

	player.node = scene->find("Player");
	player.node->position = position;
	player.node->rotation.y = turn;
	buildCharacter(player.node, character == GWEN ? "gwen" : "duncan", character == GWEN ? "hair_gwen" : "hair_duncan");

	Node* flashlight = player.node->addChild("Flashlight");
	flashlight->position = glm::vec3(0.0f, 1.3f, 0.3f);

	// The hand is at the end of the right arm. It turns against the raised arm, so the item stands straight,
	// and half around, so a flag waves on the outside. The stick is only for the flags
	Node* hand = player.node->find("RightArm")->addChild("HeldItem");
	hand->position = glm::vec3(0.0f, -0.55f, 0.05f);
	hand->rotation = glm::vec3(HOLDING_ANGLE, 180.0f, 0.0f);
	addObject(hand, "Stick", "stick", "camp", glm::vec3(0.0f));
	holdItem(heldItem);
}

glm::vec3 getPlayerCenter()
{
	return player.node->position + glm::vec3(0.0f, 0.9f, 0.0f);
}

void jumpPlayer()
{
	if (player.flightTime > 0.0f)
		return;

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
	if (player.hasIdol)
	{
		player.hasIdol = false;
		showMessage("Chris", "The idol saved you! It only works once.");
	}
	else
	{
		player.hearts -= damage;
	}

	player.invulnerableTime = INVULNERABLE_TIME;
	player.velocity.y = JUMP_SPEED / 2.0f;		// a small hop out of the obstacle
}

bool canBeHurt()
{
	return player.invulnerableTime <= 0.0f && player.flightTime <= 0.0f;
}

void throwPlayer(glm::vec3 start)
{
	player.flightTime = FLIGHT_TIME;
	player.flightStart = start;
	player.node->rotation.y = glm::degrees(std::atan2(CAMP_CENTER.x - start.x, CAMP_CENTER.z - start.z));
	resetCamera(player.node->rotation.y);		// they look where the flight goes
	player.velocity = glm::vec3(0.0f);
}

// A parabola: from the straight way between the start and the end the player rises by 4h * t * (1 - t), so h is the top in the middle
static void fly(float dt)
{
	player.flightTime = std::max(0.0f, player.flightTime - dt);
	float t = 1.0f - player.flightTime / FLIGHT_TIME;

	player.node->position = glm::mix(player.flightStart, CAMP_CENTER, t);
	player.node->position.y += 4.0f * FLIGHT_HEIGHT * t * (1.0f - t);
	player.node->rotation.x = std::fmod(1440.0f * t, 360.0f);		// four somersaults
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
	float angle = player.node->rotation.y + glm::clamp(difference, -TURN_SPEED * dt, TURN_SPEED * dt);
	player.node->rotation.y = std::remainder(angle, 360.0f);		// always between -180 and 180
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
	// After a hit the player blinks
	player.invulnerableTime = std::max(0.0f, player.invulnerableTime - dt);
	for (const char* part : { "Body", "LeftLeg", "RightLeg" })
		player.node->find(part)->visible = std::fmod(player.invulnerableTime, 0.2f) < 0.12f;

	if (player.flightTime > 0.0f)
	{
		fly(dt);
		return;
	}

	glm::vec3 direction = readDirection();
	float speed = window.isPressed(GLFW_KEY_LEFT_SHIFT) ? SPRINT_SPEED : RUN_SPEED;

	// Normally the player has the wanted speed at once. On grease the velocity only changes a little in every step
	float grip = isOnGrease(player.node->position) ? std::min(1.0f, GREASE_GRIP * dt) : 1.0f;
	player.velocity.x = glm::mix(player.velocity.x, direction.x * speed, grip);
	player.velocity.z = glm::mix(player.velocity.z, direction.z * speed, grip);
	player.impactVelocity = player.velocity;
	moveBody(player.node->position, player.velocity, player.onGround, dt);

	bool moves = direction != glm::vec3(0.0f);
	if (moves)
	{
		turnPlayer(direction, dt);
		player.stepPhase += 2.2f * speed * dt;
	}
	animateWalk(player.node, player.stepPhase, moves ? 1.0f : 0.0f);

	// The arm with an item is raised and points to the side, so the item is visible from behind too
	Node* arm = player.node->find("RightArm");
	arm->rotation.y = heldItem == NO_ITEM ? 0.0f : -45.0f;
	if (heldItem != NO_ITEM)
		arm->rotation.x = HOLDING_ANGLE;

	bool isFree = getOverlap(player.node->position) < 0.001f;
	if (player.onGround)
	{
		player.canJumpAgain = true;
		if (isFree && player.node->position.y > WATER_LEVEL && isOnStillGround(player.node->position))
			player.safePosition = player.node->position;
	}

	// Things that stand close together can hold the player like a wedge, and small jumps on the spot do not help.
	// Then the last free place is the way out
	glm::vec3 way = player.node->position - player.heldPosition;
	if ((isFree && player.onGround) || glm::length(glm::vec2(way.x, way.z)) > 0.5f)
	{
		player.heldPosition = player.node->position;
		player.heldTime = 0.0f;
	}
	else if (moves && !isFree)
		player.heldTime += dt;

	if (player.heldTime > LONGEST_HELD_TIME)
		player.node->position = player.safePosition;

	// Fell into the water: a whole heart, then back to the last dry place
	if (player.node->position.y < WATER_LEVEL - 0.6f)
	{
		hurtPlayer(1.0f);
		player.node->position = player.safePosition;
		player.velocity = glm::vec3(0.0f);
	}

	if (currentScene == CAMP)
		updateFlashlight();
}
