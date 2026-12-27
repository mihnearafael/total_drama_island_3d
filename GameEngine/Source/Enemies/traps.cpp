#include "traps.hpp"

#include <cmath>
#include <vector>

#include "../Game/game.hpp"
#include "../Player/player.hpp"
#include "../Scene/scene.hpp"
#include "../Scene/trails.hpp"

enum TrapType { SPIKES, STAKES, HIDDEN_SPIKES, SAW, STOMPER, FIRE, WRECKING_BALL, SPINNER, RAM, CRUSHER, CANNON, FALLING_ROCK, CRAB, GREASE };

// What every kind is made of. The base stands still, the part is its child: it moves and it hurts
struct TrapModel
{
	const char* name;
	const char* base;		// empty if there is only the part
	const char* part;
	Solid solid;			// can the player bump into the part?
	float height;			// of the part above the ground
	float size;				// of the part
	float width;			// of the space that one trap needs when more of them are side by side
	float cycle;			// seconds until the movement repeats
};

static const TrapModel MODELS[] =
{
	{ "Spikes", "", "spikes", SOLID, 0.0f, 1.0f, 3.0f, 1.0f },
	{ "Stakes", "", "stakes", SOLID, 0.0f, 1.0f, 2.8f, 1.0f },
	{ "HiddenSpikes", "spike_base", "spike_tips", WALK_THROUGH, 0.0f, 1.0f, 2.7f, 3.6f },
	{ "Saw", "saw_rail", "saw", MOVING, 0.9f, 2.2f, 0.0f, 3.2f },
	{ "Stomper", "stomper_frame", "stomper", MOVING, 0.0f, 1.0f, 3.6f, 3.0f },
	{ "Fire", "vent", "flame", WALK_THROUGH, 0.1f, 2.2f, 1.8f, 3.0f },
	{ "WreckingBall", "gallows", "wrecking_ball", MOVING, 7.0f, 1.0f, 0.0f, 3.2f },
	{ "Spinner", "", "spinner", MOVING, 0.0f, 0.9f, 5.2f, 5.0f },
	{ "Ram", "", "ram", MOVING, 0.8f, 1.5f, 0.0f, 3.5f },
	{ "Crusher", "", "crusher", MOVING, 0.0f, 1.0f, 0.0f, 4.0f },
	{ "Cannon", "cannon", "meatball", WALK_THROUGH, 0.95f, 1.6f, 0.0f, 2.4f },
	{ "FallingRock", "rubble", "rock", WALK_THROUGH, 0.8f, 1.2f, 2.7f, 3.0f },
	{ "Crab", "", "crab", WALK_THROUGH, 0.0f, 1.0f, 0.0f, 3.0f },
	{ "Grease", "", "grease", WALK_THROUGH, 0.0f, 1.4f, 3.0f, 1.0f }
};

// Equal traps side by side, across a trail
struct TrapRow
{
	TrapType type;
	int trail;
	float along, across;	// the middle of the row: meters from the start of the trail and to the right
	float turn;				// degrees. 0 = things come from the left side of the trail, 180 = from the right side
	int count;
	float phase;			// where in its cycle the first trap starts, from 0 to 1. The next one is half a cycle later
};

static const TrapRow TRAPS[] =
{
	// Barrel Alley, first part: stakes between the lanes of the barrels, and rows of spikes to jump over
	{ STAKES, ALLEY_1, 14.0f, 0.0f, 90.0f, 3, 0.0f }, { SPIKES, ALLEY_1, 26.0f, 0.0f, 0.0f, 4, 0.0f }, { STAKES, ALLEY_1, 38.0f, 0.0f, 90.0f, 3, 0.0f },
	{ STAKES, ALLEY_1, 58.0f, 0.0f, 90.0f, 3, 0.0f }, { SPIKES, ALLEY_1, 68.0f, 0.0f, 0.0f, 4, 0.0f }, { STAKES, ALLEY_1, 78.0f, 0.0f, 90.0f, 3, 0.0f },

	// Second part: a chessboard of hidden spikes, then saws, rams and stompers
	{ HIDDEN_SPIKES, ALLEY_2, 13.0f, 0.0f, 0.0f, 4, 0.0f }, { HIDDEN_SPIKES, ALLEY_2, 15.7f, 0.0f, 0.0f, 4, 0.5f },
	{ HIDDEN_SPIKES, ALLEY_2, 18.4f, 0.0f, 0.0f, 4, 0.0f }, { HIDDEN_SPIKES, ALLEY_2, 21.1f, 0.0f, 0.0f, 4, 0.5f }, { HIDDEN_SPIKES, ALLEY_2, 23.8f, 0.0f, 0.0f, 4, 0.0f },
	{ SAW, ALLEY_2, 31.0f, 0.0f, 0.0f, 1, 0.0f }, { SAW, ALLEY_2, 39.0f, 0.0f, 0.0f, 1, 0.4f }, { SAW, ALLEY_2, 47.0f, 0.0f, 0.0f, 1, 0.7f },
	{ RAM, ALLEY_2, 56.0f, 0.0f, 0.0f, 1, 0.0f }, { RAM, ALLEY_2, 56.0f, 0.0f, 180.0f, 1, 0.5f },
	{ RAM, ALLEY_2, 64.0f, 0.0f, 0.0f, 1, 0.7f }, { RAM, ALLEY_2, 64.0f, 0.0f, 180.0f, 1, 0.2f },
	{ STOMPER, ALLEY_2, 73.0f, 0.0f, 0.0f, 3, 0.0f }, { STOMPER, ALLEY_2, 80.0f, 0.0f, 0.0f, 3, 0.5f }, { STOMPER, ALLEY_2, 87.0f, 0.0f, 0.0f, 3, 0.25f },

	// Third part: crushing walls, cannons, fire and spinning arms
	{ CRUSHER, ALLEY_3, 14.0f, 0.0f, 0.0f, 1, 0.0f }, { CRUSHER, ALLEY_3, 14.0f, 0.0f, 180.0f, 1, 0.0f },
	{ CRUSHER, ALLEY_3, 23.0f, 0.0f, 0.0f, 1, 0.5f }, { CRUSHER, ALLEY_3, 23.0f, 0.0f, 180.0f, 1, 0.5f },
	{ CRUSHER, ALLEY_3, 32.0f, 0.0f, 0.0f, 1, 0.8f }, { CRUSHER, ALLEY_3, 32.0f, 0.0f, 180.0f, 1, 0.8f },
	{ CANNON, ALLEY_3, 43.0f, -4.4f, 0.0f, 1, 0.0f }, { CANNON, ALLEY_3, 43.0f, 4.4f, 180.0f, 1, 0.5f },
	{ CANNON, ALLEY_3, 53.0f, -4.4f, 0.0f, 1, 0.75f }, { CANNON, ALLEY_3, 53.0f, 4.4f, 180.0f, 1, 0.25f },
	{ FIRE, ALLEY_3, 63.0f, 0.0f, 0.0f, 6, 0.0f }, { FIRE, ALLEY_3, 70.0f, 0.0f, 0.0f, 6, 0.3f },
	{ SPINNER, ALLEY_3, 77.5f, 0.0f, 0.0f, 2, 0.0f },

	// The mountain, first part: falling rocks, wrecking balls, and stakes with only one gap, where spikes hide
	{ FALLING_ROCK, MOUNTAIN_1, 13.0f, 0.0f, 0.0f, 4, 0.0f }, { FALLING_ROCK, MOUNTAIN_1, 21.0f, 0.0f, 180.0f, 4, 0.3f },
	{ WRECKING_BALL, MOUNTAIN_1, 31.0f, 0.0f, 0.0f, 1, 0.0f }, { WRECKING_BALL, MOUNTAIN_1, 40.0f, 0.0f, 0.0f, 1, 0.4f },
	{ STAKES, MOUNTAIN_1, 31.0f, -5.0f, 0.0f, 1, 0.0f }, { STAKES, MOUNTAIN_1, 31.0f, 5.0f, 0.0f, 1, 0.0f }, { STAKES, MOUNTAIN_1, 40.0f, -5.0f, 0.0f, 1, 0.0f }, { STAKES, MOUNTAIN_1, 40.0f, 5.0f, 0.0f, 1, 0.0f },
	{ STAKES, MOUNTAIN_1, 50.0f, -1.5f, 0.0f, 3, 0.0f }, { HIDDEN_SPIKES, MOUNTAIN_1, 50.0f, 4.1f, 0.0f, 1, 0.0f },
	{ STAKES, MOUNTAIN_1, 59.0f, 1.5f, 0.0f, 3, 0.0f }, { HIDDEN_SPIKES, MOUNTAIN_1, 59.0f, -4.1f, 0.0f, 1, 0.3f },
	{ STAKES, MOUNTAIN_1, 68.0f, -1.5f, 0.0f, 3, 0.0f }, { HIDDEN_SPIKES, MOUNTAIN_1, 68.0f, 4.1f, 0.0f, 1, 0.6f },

	// Second part, the cave: fire, saws, cannons and stompers
	{ FIRE, MOUNTAIN_2, 13.0f, 0.0f, 0.0f, 6, 0.0f }, { FIRE, MOUNTAIN_2, 20.0f, 0.0f, 0.0f, 6, 0.3f },
	{ SAW, MOUNTAIN_2, 28.0f, 0.0f, 0.0f, 1, 0.0f }, { SAW, MOUNTAIN_2, 36.0f, 0.0f, 0.0f, 1, 0.6f },
	{ CANNON, MOUNTAIN_2, 47.0f, 4.4f, 180.0f, 1, 0.0f }, { CANNON, MOUNTAIN_2, 47.0f, -4.4f, 0.0f, 1, 0.5f },
	{ STOMPER, MOUNTAIN_2, 60.0f, 0.0f, 0.0f, 3, 0.0f }, { STOMPER, MOUNTAIN_2, 67.0f, 0.0f, 0.0f, 3, 0.4f },

	// Third part: the fastest barrels between spikes and wrecking balls
	{ STAKES, MOUNTAIN_3, 18.0f, 0.0f, 90.0f, 3, 0.0f }, { SPIKES, MOUNTAIN_3, 34.0f, 0.0f, 0.0f, 4, 0.0f },
	{ STAKES, MOUNTAIN_3, 50.0f, 0.0f, 90.0f, 3, 0.0f }, { SPIKES, MOUNTAIN_3, 66.0f, 0.0f, 0.0f, 4, 0.0f },
	{ WRECKING_BALL, MOUNTAIN_3, 26.0f, 0.0f, 0.0f, 1, 0.0f }, { WRECKING_BALL, MOUNTAIN_3, 42.0f, 0.0f, 0.0f, 1, 0.4f }, { WRECKING_BALL, MOUNTAIN_3, 58.0f, 0.0f, 0.0f, 1, 0.8f },

	// On the platforms of the lagoon
	{ CRAB, LAGOON, 45.0f, 8.0f, 0.0f, 1, 0.0f }, { CRAB, LAGOON, 119.5f, -3.0f, 0.0f, 1, 0.5f },
	{ SPINNER, LAGOON, 69.0f, 6.0f, 0.0f, 1, 0.0f },
	{ CANNON, LAGOON, 112.0f, -6.4f, 0.0f, 1, 0.0f }, { CANNON, LAGOON, 116.0f, 2.4f, 180.0f, 1, 0.5f },
	{ FIRE, LAGOON, 125.5f, -4.0f, 0.0f, 3, 0.0f },
	{ HIDDEN_SPIKES, LAGOON, 164.15f, -11.0f, 0.0f, 2, 0.0f }, { HIDDEN_SPIKES, LAGOON, 166.85f, -11.0f, 0.0f, 2, 0.5f },

	// Chef's house. The mess hall: mixers, forks, rolling pins and spilled soup
	{ SPINNER, HOUSE, -18.5f, -4.5f, 0.0f, 2, 0.0f }, { HIDDEN_SPIKES, HOUSE, -25.0f, -4.5f, 0.0f, 4, 0.0f }, { HIDDEN_SPIKES, HOUSE, -27.0f, -4.5f, 0.0f, 4, 0.5f },
	{ RAM, HOUSE, -19.0f, 4.5f, 180.0f, 1, 0.0f }, { RAM, HOUSE, -29.0f, 4.5f, 180.0f, 1, 0.5f }, { GREASE, HOUSE, -33.5f, 3.5f, 0.0f, 1, 0.0f },

	// The pantry: pizza cutters, steak hammers and rolling pins
	{ SAW, HOUSE, 18.0f, -4.5f, 0.0f, 1, 0.0f }, { STOMPER, HOUSE, 25.0f, -4.5f, 0.0f, 3, 0.0f }, { SAW, HOUSE, 31.0f, -4.5f, 0.0f, 1, 0.5f },
	{ RAM, HOUSE, 19.0f, 4.5f, 180.0f, 1, 0.3f }, { RAM, HOUSE, 29.0f, 4.5f, 180.0f, 1, 0.8f }, { GREASE, HOUSE, 24.0f, 3.5f, 0.0f, 1, 0.0f },

	// The freezer
	{ HIDDEN_SPIKES, HOUSE, -28.0f, -13.5f, 0.0f, 4, 0.0f }, { HIDDEN_SPIKES, HOUSE, -26.0f, -13.5f, 0.0f, 4, 0.5f }, { SAW, HOUSE, -19.0f, -13.5f, 0.0f, 1, 0.0f },
	{ RAM, HOUSE, -31.0f, -22.5f, 0.0f, 1, 0.0f }, { STOMPER, HOUSE, -24.5f, -22.5f, 0.0f, 3, 0.3f }, { RAM, HOUSE, -18.0f, -22.5f, 0.0f, 1, 0.5f },

	// The boiler room is full of fire
	{ FIRE, HOUSE, -5.5f, -13.5f, 0.0f, 6, 0.0f }, { FIRE, HOUSE, 7.0f, -13.5f, 0.0f, 6, 0.3f },
	{ FIRE, HOUSE, -6.0f, -22.5f, 0.0f, 6, 0.6f }, { FIRE, HOUSE, 0.5f, -22.5f, 0.0f, 6, 0.0f }, { FIRE, HOUSE, 6.0f, -22.5f, 0.0f, 6, 0.4f },

	// The butchery
	{ STOMPER, HOUSE, 28.5f, -13.5f, 0.0f, 3, 0.0f }, { GREASE, HOUSE, 24.5f, -12.0f, 0.0f, 1, 0.0f }, { SAW, HOUSE, 20.0f, -13.5f, 0.0f, 1, 0.3f },
	{ SPINNER, HOUSE, 31.0f, -22.5f, 0.0f, 2, 0.0f }, { HIDDEN_SPIKES, HOUSE, 25.0f, -22.5f, 0.0f, 4, 0.0f }, { HIDDEN_SPIKES, HOUSE, 23.0f, -22.5f, 0.0f, 4, 0.5f }, { SAW, HOUSE, 17.0f, -22.5f, 0.0f, 1, 0.6f }
};

static const float HOUSE_SIZE = 0.75f;	// of the traps in the house, because its lanes are not so wide as the trails
static const float SAW_RADIUS = 1.87f;
static const float GREASE_RADIUS = 1.3f;
static const float SHOT_SPEED = 14.0f;	// of the cannons, in meters per second
static const float SHOT_START = 0.4f;	// until this part of its cycle a cannon aims, then it shoots
static const float SHOT_RANGE = 12.0f;	// a cannon only shoots at a player who is closer
static const float CLOSE = 15.0f;		// farther traps cannot touch the player, so they only move

struct Trap
{
	TrapType type;
	Node* base;
	Node* part;
	float phase;
	int trail;
};
static std::vector<Trap> traps;

static void addTrap(const TrapRow& row, float across, float phase)
{
	const TrapModel& model = MODELS[row.type];

	// Every trial has its own design of the same traps
	std::string textures = getTrailTextures(row.trail);
	std::string ending = textures == "camp" ? "" : "_" + textures;
	std::string baseFile = *model.base == '\0' ? "" : model.base + ending;

	Node* base = addOnTrail(enemies, model.name, baseFile, row.trail, row.along, across, row.turn);
	base->scale = glm::vec3(row.trail == HOUSE ? HOUSE_SIZE : 1.0f);
	if (row.type == WRECKING_BALL)
		base->rotation.x = 0.0f;		// everything leans with the slope of the trail, but a rope hangs straight down
	if (row.type == CANNON)
		base->solid = MOVING;			// it turns

	Node* part = addObject(base, "Part", model.part + ending, row.type == FIRE ? "fire" + ending : textures, glm::vec3(0.0f, model.height, 0.0f), 0.0f, model.solid);
	part->scale = glm::vec3(model.size);
	part->visible = row.type != CANNON;		// a cannon loads its meatball when it sees the player
	if (row.type == FIRE)
		part->shader = flameShader.get();

	traps.push_back({ row.type, base, part, phase, row.trail });
}

void createTraps()
{
	traps.clear();
	for (const TrapRow& row : TRAPS)
	{
		bool isInHouse = row.trail == HOUSE;
		if (isInHouse != (currentScene == KITCHEN))
			continue;

		float width = MODELS[row.type].width * (isInHouse ? HOUSE_SIZE : 1.0f);
		for (int i = 0; i < row.count; i++)
			addTrap(row, row.across + (i - (row.count - 1) / 2.0f) * width, row.phase + 0.5f * i);
	}
}

// Goes from 0 to 1, waits there and comes back. All the moments are parts of the cycle, between 0 and 1
static float goAndReturn(float t, float leaves, float arrives, float turnsBack, float returns)
{
	return glm::smoothstep(leaves, arrives, t) - glm::smoothstep(turnsBack, returns, t);
}

// Turns a cannon to the place where the player will be when the meatball arrives. Whoever runs straight on is hit.
// Returns false if there is nobody to shoot at: the player is too far, or already behind the cannon
static bool aimCannon(Node& cannon, int trail)
{
	glm::vec3 way = player.node->position - cannon.position;
	float distance = glm::length(way);
	bool isPassed = getPlaceOnTrail(trail, player.node->position) > getPlaceOnTrail(trail, cannon.position) + 0.5f;
	if (distance > SHOT_RANGE || isPassed)
		return false;

	float time = distance / (SHOT_SPEED * getDifficulty());
	way.x += player.velocity.x * time;
	way.z += player.velocity.z * time;
	float up = glm::degrees(std::atan2(way.y, glm::length(glm::vec2(way.x, way.z))));
	cannon.rotation = glm::vec3(0.0f, glm::degrees(std::atan2(-way.z, way.x)), glm::clamp(up, -20.0f, 35.0f));
	return true;
}

// Puts the part of a trap where it is at this moment. t = the part of the cycle that is over, from 0 to 1
static void moveTrap(const Trap& trap, float t)
{
	Node& part = *trap.part;
	float swing = std::sin(glm::radians(360.0f * t));		// from the middle to one side, back, and to the other side

	switch (trap.type)
	{
	case SPIKES:
	case STAKES:
	case GREASE:
		break;
	case HIDDEN_SPIKES:
		// First the points look out of the holes, then they shoot up
		part.position.y = -1.05f + 0.13f * goAndReturn(t, 0.40f, 0.42f, 0.98f, 1.0f) + 0.92f * goAndReturn(t, 0.54f, 0.57f, 0.88f, 0.94f);
		break;
	case SAW:			// rolls like a wheel, the angle is the way divided by the radius
		part.position.x = 4.3f * swing;
		part.rotation.z = -glm::degrees(part.position.x / SAW_RADIUS);
		break;
	case STOMPER:
		part.position.y = 3.0f - 0.3f * goAndReturn(t, 0.26f, 0.29f, 0.40f, 0.46f) - 3.0f * goAndReturn(t, 0.40f, 0.46f, 0.65f, 1.0f);
		break;
	case FIRE:
		part.scale.y = 3.6f * goAndReturn(t, 0.45f, 0.55f, 0.90f, 1.0f);
		part.visible = part.scale.y > 0.1f;
		break;
	case WRECKING_BALL:
		part.rotation.z = 50.0f * swing;
		break;
	case SPINNER:
		part.rotation.y = 360.0f * t;
		break;
	case RAM:			// first it looks out of the wall, then it shoots
		part.position.x = -10.7f + 0.8f * goAndReturn(t, 0.0f, 0.10f, 0.90f, 1.0f) + 6.8f * goAndReturn(t, 0.40f, 0.50f, 0.60f, 0.90f);
		break;
	case CRUSHER:
		part.position.x = -6.3f + 3.1f * goAndReturn(t, 0.45f, 0.55f, 0.62f, 0.90f);
		break;
	case CANNON:
		if (t < SHOT_START)
			part.visible = aimCannon(*trap.base, trap.trail);		// the meatball waits in the cannon
		part.position.x = 0.7f + SHOT_SPEED * MODELS[CANNON].cycle * glm::max(0.0f, t - SHOT_START);
		part.rotation.z = -720.0f * t;
		break;
	case CRAB:			// walks from side to side of its platform
		part.position.x = 0.95f * swing;
		part.position.y = 0.05f * std::abs(std::sin(glm::radians(360.0f * 8.0f * t)));
		break;
	case FALLING_ROCK:	// falls from the top of the cliff: sideways with the same speed, down faster and faster
	{
		float way = glm::min(t / 0.35f, 1.0f);
		part.position = glm::vec3(-4.0f * (1.0f - way), MODELS[FALLING_ROCK].height + 8.0f * (1.0f - way * way), 0.0f);
		part.rotation.z = -500.0f * way;
		part.visible = t < 0.75f;
		break;
	}
	}
}

// Hurts the player if they touch a trap. before = the matrix of the trap one step earlier.
// Like in the 2D game: walking into spikes is a small hit, falling on them is a hard one
static void checkTrap(const Node& part, const glm::mat4& before, float dt)
{
	glm::vec3 place;
	if (!canBeHurt() || !part.visible || !touchesObject(player.node->position, part, place))
		return;

	// Where was this point of the trap one step earlier? The way between the two places gives its velocity
	glm::vec3 oldPlace = glm::vec3(before * glm::inverse(part.getWorldMatrix()) * glm::vec4(place, 1.0f));
	glm::vec3 velocity = (place - oldPlace) / dt;
	hurtPlayer(getDamage(glm::length(velocity - player.impactVelocity)));
}

void updateTraps(float dt)
{
	for (const Trap& trap : traps)
	{
		float t = (float)std::fmod(gameTime * getDifficulty() / MODELS[trap.type].cycle + trap.phase, 1.0);

		if (glm::distance(trap.base->position, player.node->position) > CLOSE)
		{
			moveTrap(trap, t);
			continue;
		}

		glm::mat4 before = trap.part->getWorldMatrix();
		moveTrap(trap, t);
		if (trap.type != GREASE)
			checkTrap(*trap.part, before, dt);
	}
}

bool isOnGrease(glm::vec3 position)
{
	for (const Trap& trap : traps)
		if (trap.type == GREASE && glm::distance(trap.base->position, position) < GREASE_RADIUS)
			return true;

	return false;
}
