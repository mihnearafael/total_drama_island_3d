#include "barrels.hpp"

#include <algorithm>
#include <cmath>
#include <string>

#include "../Game/game.hpp"
#include "../Player/player.hpp"
#include "../Scene/scene.hpp"
#include "../Scene/terrain.hpp"
#include "../Tasks/tasks.hpp"

static const float BARREL_RADIUS = 0.4f;
static const int BARREL_COUNT = 20;			// barrels are used again after they reach the end

// A straight road. The barrels leave from 4 lanes around the start point
struct Track
{
	glm::vec3 start;
	glm::vec3 direction;
	float length;
	float speed;
	float interval;			// seconds between two rows
	int barrelsInRow;
};

// The three stages of the 2D game: each one is faster than the one before
static const Track TRACKS[] =
{
	{ glm::vec3(-61.0f, 0.0f, 10.0f), glm::vec3(1.0f, 0.0f, 0.0f), 43.0f, 3.75f, 3.0f, 2 },		// Barrel Alley
	{ glm::vec3(35.0f, 0.0f, 10.0f), glm::vec3(-1.0f, 0.0f, 0.0f), 18.0f, 4.75f, 2.5f, 2 },		// path to the lagoon
	{ glm::vec3(0.0f, 0.0f, -60.0f), glm::vec3(0.0f, 0.0f, 1.0f), 47.0f, 5.75f, 2.0f, 2 }		// mountain
};
static const float LANES[] = { -4.0f, -1.5f, 1.5f, 4.0f };

float barrelTimer = 0.0f;

void createBarrels()
{
	barrelTimer = 2.0f;		// the first barrels come after 2 seconds, like in the 2D game

	for (int i = 1; i <= BARREL_COUNT; i++)
		addObject(enemies, "Barrel_" + std::to_string(i), "barrel", "camp", glm::vec3(0.0f))->visible = false;
}

static bool isBarrel(const Node& node)
{
	return node.name.compare(0, 6, "Barrel") == 0;
}

void stopBarrels()
{
	for (std::unique_ptr<Node>& enemy : enemies->children)
		if (isBarrel(*enemy))
			enemy->visible = false;
}

// Puts an unused barrel at the start of a lane
static void addBarrel(const Track& track, float lane)
{
	for (std::unique_ptr<Node>& enemy : enemies->children)
	{
		if (isBarrel(*enemy) && !enemy->visible)
		{
			glm::vec3 side(track.direction.z, 0.0f, track.direction.x);		// perpendicular to the road
			enemy->position = track.start + side * lane;
			enemy->rotation = glm::vec3(0.0f, glm::degrees(std::atan2(track.direction.z, -track.direction.x)), 0.0f);
			enemy->visible = true;
			return;
		}
	}
}

// Like in the 2D game: what counts is the speed of the barrel relative to the player.
// Running towards a barrel hurts more than being caught from behind
static void checkHit(Node& barrel, glm::vec3 velocity)
{
	glm::vec3 half(BARREL_RADIUS * 0.8f);
	Box box = { barrel.position - half, barrel.position + half, false };

	if (player.invulnerableTime <= 0.0f && overlaps(box, getBodyBox(player.node->position)))
	{
		glm::vec3 difference = velocity - player.velocity;
		hurtPlayer(getDamage(glm::length(glm::vec2(difference.x, difference.z))));
		barrel.visible = false;
	}
}

// Lab 5: complex animation, the barrel moves forward and turns around its own axis at the same time
static void rollBarrel(Node& barrel, const Track& track, float speed, float dt)
{
	float distance = speed * dt;
	barrel.position += track.direction * distance;
	barrel.position.y = getTerrainHeight(barrel.position.x, barrel.position.z) + BARREL_RADIUS;

	// A wheel that rolls over a distance d turns by d / r radians
	barrel.rotation.z = std::fmod(barrel.rotation.z + glm::degrees(distance / BARREL_RADIUS), 360.0f);

	if (glm::dot(barrel.position - track.start, track.direction) > track.length)
		barrel.visible = false;
}

void updateBarrels(float dt)
{
	if (currentTask > TASK_GOLDEN_FLAG)
		return;

	const Track& track = TRACKS[currentTask];
	float speed = track.speed * getDifficulty();

	barrelTimer -= dt;
	if (barrelTimer <= 0.0f)
	{
		barrelTimer = character == DUNCAN ? track.interval * 0.8f : track.interval;

		// Mixed lanes, so the row is different every time
		float lanes[] = { LANES[0], LANES[1], LANES[2], LANES[3] };
		std::shuffle(std::begin(lanes), std::end(lanes), randomNumbers);
		for (int i = 0; i < track.barrelsInRow; i++)
			addBarrel(track, lanes[i]);
	}

	for (std::unique_ptr<Node>& enemy : enemies->children)
	{
		if (isBarrel(*enemy) && enemy->visible)
		{
			rollBarrel(*enemy, track, speed, dt);
			checkHit(*enemy, track.direction * speed);
		}
	}
}
