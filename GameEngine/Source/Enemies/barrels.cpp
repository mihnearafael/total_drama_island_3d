#include "barrels.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <vector>

#include "../Game/game.hpp"
#include "../Player/player.hpp"
#include "../Scene/scene.hpp"
#include "../Scene/terrain.hpp"
#include "../Scene/trails.hpp"
#include "../Tasks/tasks.hpp"

static const float BARREL_RADIUS = 0.4f;
static const int BARREL_COUNT = 14;			// on each track. They are used again after they reach the end
static const int BARRELS_IN_ROW = 2;
static const float LANES[] = { -4.0f, -1.5f, 1.5f, 4.0f };
static const float CLOSE = 3.0f;			// farther barrels cannot touch the player
static const float HOP_LENGTH = 2.0f;		// the barrels jump over the rows of spikes: meters before the middle of the row
static const float HOP_HEIGHT = 1.4f;

// The barrels leave from a stage and break at a hurdle made of logs
struct Track
{
	int task;
	int trail;
	float stage, hurdle;		// meters from the start of the trail
	std::vector<float> spikes;	// the rows of spikes on the way
};

static const Track TRACKS[] =
{
	{ TASK_RED_FLAG, ALLEY_1, 46.0f, 6.0f, { 26.0f } }, { TASK_RED_FLAG, ALLEY_1, 85.0f, 51.0f, { 68.0f } },
	{ TASK_BLUE_FLAG, LAGOON_PATH, 16.0f, 1.0f, {} },
	{ TASK_GOLDEN_FLAG, MOUNTAIN_3, 76.0f, 8.0f, { 34.0f, 66.0f } }
};

// The three stages of the 2D game: each one is faster than the one before
static const float SPEEDS[] = { 3.75f, 4.75f, 5.75f };
static const float INTERVALS[] = { 3.0f, 2.5f, 2.0f };		// seconds between two rows

float barrelTimer = 0.0f;
static Node* barrels[std::size(TRACKS)];		// one group of barrels for each track

void createBarrels()
{
	barrelTimer = 2.0f;		// the first barrels come after 2 seconds, like in the 2D game

	for (size_t i = 0; i < std::size(TRACKS); i++)
	{
		const Track& track = TRACKS[i];
		addOnTrail(environment, "Stage", "barrel_stage", track.trail, track.stage, 0.0f);
		addOnTrail(environment, "Hurdle", "hurdle", track.trail, track.hurdle, 0.0f);

		barrels[i] = enemies->addChild("Barrels");
		for (int j = 0; j < BARREL_COUNT; j++)
			addObject(barrels[i], "Barrel", "barrel", getTrailTextures(track.trail), glm::vec3(0.0f))->visible = false;
	}
}

void stopBarrels()
{
	for (Node* group : barrels)
		for (std::unique_ptr<Node>& barrel : group->children)
			barrel->visible = false;
}

// Puts an unused barrel in front of the stage
static void addBarrel(const Track& track, Node& group, float lane)
{
	for (std::unique_ptr<Node>& barrel : group.children)
	{
		if (!barrel->visible)
		{
			barrel->position = getTrailPlace(track.trail, track.stage - 1.0f, lane);
			barrel->rotation = glm::vec3(0.0f, getTrailTurn(track.trail) + 90.0f, 0.0f);
			barrel->visible = true;
			return;
		}
	}
}

// Like in the 2D game: what counts is the speed of the barrel relative to the player.
// Running towards a barrel hurts more than being caught from behind
static void checkHit(Node& barrel, glm::vec3 velocity)
{
	glm::vec3 place;
	if (!canBeHurt() || glm::distance(barrel.position, player.node->position) > CLOSE || !touchesObject(player.node->position, barrel, place))
		return;

	glm::vec3 difference = velocity - player.velocity;
	hurtPlayer(getDamage(glm::length(glm::vec2(difference.x, difference.z))));
	barrel.visible = false;
}

// How high a barrel is above the ground: a parabola over every row of spikes
static float getHop(const Track& track, glm::vec3 place, glm::vec3 direction)
{
	float height = 0.0f;
	for (float along : track.spikes)
	{
		// The dot product with the direction is the distance to the row, measured along the way
		float distance = glm::dot(place - getTrailPlace(track.trail, along, 0.0f), direction) / HOP_LENGTH;
		height = std::max(height, HOP_HEIGHT * (1.0f - distance * distance));
	}
	return height;
}

// Lab 5: complex animation, the barrel moves forward and turns around its own axis at the same time
static void rollBarrel(const Track& track, Node& barrel, glm::vec3 velocity, float dt)
{
	barrel.position += velocity * dt;
	barrel.position.y = getTerrainHeight(barrel.position.x, barrel.position.z) + BARREL_RADIUS + getHop(track, barrel.position, glm::normalize(velocity));

	// A wheel that rolls over a distance d turns by d / r radians
	barrel.rotation.z = std::fmod(barrel.rotation.z + glm::degrees(glm::length(velocity) * dt / BARREL_RADIUS), 360.0f);
}

static void updateTrack(const Track& track, Node& group, bool addRow, float dt)
{
	if (addRow)
	{
		// Mixed lanes, so the row is different every time
		float lanes[] = { LANES[0], LANES[1], LANES[2], LANES[3] };
		std::shuffle(std::begin(lanes), std::end(lanes), randomNumbers);
		for (int i = 0; i < BARRELS_IN_ROW; i++)
			addBarrel(track, group, lanes[i]);
	}

	glm::vec3 end = getTrailPlace(track.trail, track.hurdle + 1.0f, 0.0f);
	glm::vec3 way = end - getTrailPlace(track.trail, track.stage, 0.0f);
	glm::vec3 velocity = glm::normalize(glm::vec3(way.x, 0.0f, way.z)) * SPEEDS[track.task] * getDifficulty();

	for (std::unique_ptr<Node>& barrel : group.children)
	{
		if (barrel->visible)
		{
			rollBarrel(track, *barrel, velocity, dt);
			checkHit(*barrel, velocity);

			// The dot product is positive when the barrel is behind the end
			if (glm::dot(barrel->position - end, velocity) > 0.0f)
				barrel->visible = false;
		}
	}
}

void updateBarrels(float dt)
{
	if (currentTask > TASK_GOLDEN_FLAG)
		return;

	barrelTimer -= dt;
	bool addRow = barrelTimer <= 0.0f;
	if (addRow)
		barrelTimer = INTERVALS[currentTask] * (character == DUNCAN ? 0.8f : 1.0f);		// like in the 2D game

	for (size_t i = 0; i < std::size(TRACKS); i++)
		if (TRACKS[i].task == currentTask)
			updateTrack(TRACKS[i], *barrels[i], addRow, dt);
}
