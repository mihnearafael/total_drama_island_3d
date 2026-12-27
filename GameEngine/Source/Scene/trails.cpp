#include "trails.hpp"

#include <cmath>

#include "../Items/pickups.hpp"
#include "lights.hpp"
#include "terrain.hpp"

const Trail TRAILS[] =
{
	{ -18.0f, 10.0f, -110.0f, 10.0f, 1.2f, 4.0f },		// Barrel Alley goes west, then north, then west again
	{ -110.0f, 10.0f, -110.0f, -86.0f, 4.0f, 7.0f },
	{ -110.0f, -86.0f, -198.0f, -86.0f, 7.0f, 10.0f },
	{ 0.0f, -14.0f, 0.0f, -92.0f, 1.2f, 11.0f },		// the mountain trail goes north, then east, then north again
	{ 0.0f, -92.0f, 78.0f, -92.0f, 11.0f, 21.0f },
	{ 78.0f, -92.0f, 78.0f, -181.0f, 21.0f, 32.0f },
	{ 18.0f, 10.0f, 36.0f, 10.0f, 1.2f, 1.2f },			// from the camp to the lagoon
	{ -18.0f, 10.0f, 18.0f, 10.0f, 1.2f, 1.2f },		// the two roads of the camp
	{ 0.0f, 40.0f, 0.0f, -14.0f, 1.2f, 1.2f },
	{ 0.0f, 0.0f, 200.0f, 0.0f, 0.0f, 0.0f },			// the lagoon and the house start at 0, so their places are simply x and z
	{ 0.0f, 0.0f, 200.0f, 0.0f, 0.0f, 0.0f }
};

// The walls beside the trails go from corner to corner (x, z), always with the trail on their right side
static const std::vector<glm::vec2> ALLEY_WALL =
{
	glm::vec2(-18.0f, 15.5f), glm::vec2(-115.5f, 15.5f), glm::vec2(-115.5f, -80.5f), glm::vec2(-203.5f, -80.5f),
	glm::vec2(-203.5f, -91.5f), glm::vec2(-104.5f, -91.5f), glm::vec2(-104.5f, 4.5f), glm::vec2(-18.0f, 4.5f)
};
static const std::vector<glm::vec2> MOUNTAIN_WALL =
{
	glm::vec2(-6.6f, -14.0f), glm::vec2(-6.6f, -98.6f), glm::vec2(71.4f, -98.6f), glm::vec2(71.4f, -187.0f),
	glm::vec2(84.6f, -187.0f), glm::vec2(84.6f, -85.4f), glm::vec2(6.6f, -85.4f), glm::vec2(6.6f, -14.0f)
};
// These two end in the water, so nobody can walk around the closed gate
static const std::vector<glm::vec2> LAGOON_WALL_1 = { glm::vec2(42.0f, 15.5f), glm::vec2(18.0f, 15.5f) };
static const std::vector<glm::vec2> LAGOON_WALL_2 = { glm::vec2(18.0f, 4.5f), glm::vec2(42.0f, 4.5f) };
static const float WALL_LENGTH = 8.0f;		// of one piece

// Campfires at the corners and on the lagoon: trail, along, across
static const glm::vec3 CAMPFIRES[] =
{
	glm::vec3(ALLEY_2, -3.3f, -3.3f), glm::vec3(ALLEY_3, -3.3f, 3.3f),
	glm::vec3(MOUNTAIN_2, -3.3f, -3.3f), glm::vec3(MOUNTAIN_3, -3.3f, 3.3f),
	glm::vec3(LAGOON, 85.0f, 1.0f), glm::vec3(LAGOON, 141.0f, -9.0f)
};

// Things to pick up on the lagoon: x, z
static const glm::vec2 LAGOON_HEARTS[] = { glm::vec2(54.0f, 8.5f), glm::vec2(108.5f, -2.0f), glm::vec2(165.5f, -11.0f) };
static const glm::vec2 LAGOON_MARSHMALLOWS[] = { glm::vec2(58.5f, 6.0f), glm::vec2(98.5f, 0.0f), glm::vec2(131.0f, -6.0f), glm::vec2(174.0f, -11.5f) };

static glm::vec2 getDirection(const Trail& trail)
{
	return glm::normalize(glm::vec2(trail.endX - trail.startX, trail.endZ - trail.startZ));
}

glm::vec3 getTrailPlace(int trail, float along, float across)
{
	// The vector (-z, x) is perpendicular to the direction (x, z) and points to the right
	glm::vec2 direction = getDirection(TRAILS[trail]);
	float x = TRAILS[trail].startX + direction.x * along - direction.y * across;
	float z = TRAILS[trail].startZ + direction.y * along + direction.x * across;
	float height = trail == HOUSE ? 0.0f : glm::max(getTerrainHeight(x, z), PLATFORM_LEVEL);
	return glm::vec3(x, height, z);
}

const char* getTrailTextures(int trail)
{
	if (trail == HOUSE)
		return "kitchen";
	if (trail == LAGOON || trail == LAGOON_PATH)
		return "sea";
	return trail >= MOUNTAIN_1 && trail <= MOUNTAIN_3 ? "ice" : "camp";
}

float getPlaceOnTrail(int trail, glm::vec3 place)
{
	// The dot product gives how far the place is in the direction of the trail
	return glm::dot(glm::vec2(place.x - TRAILS[trail].startX, place.z - TRAILS[trail].startZ), getDirection(TRAILS[trail]));
}

// atan2 gives the angle around Oy that turns something in the direction of the trail
float getTrailTurn(int trail)
{
	glm::vec2 direction = getDirection(TRAILS[trail]);
	return glm::degrees(std::atan2(-direction.x, -direction.y));
}

Node* addOnTrail(Node* parent, const std::string& name, const std::string& file, int trail, float along, float across, float turn)
{
	Node* node = file.empty() ? parent->addChild(name) : addObject(parent, name, file, getTrailTextures(trail), glm::vec3(0.0f), 0.0f, SOLID);
	node->position = getTrailPlace(trail, along, across);

	// How much the trail climbs on 2 meters gives the angle of the slope. An object that is turned to the side leans around its other axis
	float climb = getTrailPlace(trail, along + 1.0f, across).y - getTrailPlace(trail, along - 1.0f, across).y;
	float slope = glm::degrees(std::atan(climb / 2.0f));
	node->rotation = glm::vec3(slope * std::cos(glm::radians(turn)), getTrailTurn(trail) + turn, slope * std::sin(glm::radians(turn)));
	return node;
}

// Which part of a trail is closest to a point? 0 = its start, 1 = its end. The way to it is measured in distance
static float getClosestPart(const Trail& trail, glm::vec2 point, float& distance)
{
	glm::vec2 start(trail.startX, trail.startZ);
	glm::vec2 way = glm::vec2(trail.endX, trail.endZ) - start;
	float part = glm::clamp(glm::dot(point - start, way) / glm::dot(way, way), 0.0f, 1.0f);
	distance = glm::distance(point, start + way * part);
	return part;
}

float getTrailDistance(glm::vec2 point)
{
	float shortest = 1000.0f;
	float distance;

	for (int i = 0; i < LAGOON; i++)
	{
		getClosestPart(TRAILS[i], point, distance);
		shortest = glm::min(shortest, distance);
	}

	return shortest;
}

// The average of all trails, in which a close trail counts much more than a far one: 1 / distance^3
float getTrailHeight(glm::vec2 point)
{
	float sum = 0.0f;
	float weights = 0.0f;
	float distance;

	for (int i = 0; i < LAGOON; i++)
	{
		const Trail& trail = TRAILS[i];
		float part = getClosestPart(trail, point, distance);
		float weight = 1.0f / (std::pow(distance, 3.0f) + 0.01f);
		sum += weight * glm::mix(trail.startHeight, trail.endHeight, glm::smoothstep(0.0f, 1.0f, part));
		weights += weight;
	}

	return sum / weights;
}

static void addWall(Node* parent, const std::vector<glm::vec2>& corners, const char* file, const char* texture)
{
	for (size_t i = 0; i + 1 < corners.size(); i++)
	{
		glm::vec2 way = corners[i + 1] - corners[i];
		int count = (int)std::round(glm::length(way) / WALL_LENGTH);
		float turn = glm::degrees(std::atan2(-way.y, way.x));

		for (int j = 0; j < count; j++)
		{
			glm::vec2 place = corners[i] + way * ((j + 0.5f) / count);
			Node* piece = addObject(parent, "Wall", file, texture, glm::vec3(place.x, getTerrainHeight(place.x, place.y), place.y), turn, SOLID);
			piece->scale.x = glm::length(way) / (count * WALL_LENGTH);		// a little longer or shorter, so that they fill the whole way
		}
	}
}

// A pole with a waving cloth. The tasks look for these names. Beside it is the catapult that throws the player back to the camp
static void addFlag(const std::string& name, const std::string& texture, const std::string& catapultName, int trail, float along, float across)
{
	Node* pole = addOnTrail(environment, "Flagpole", "flagpole", trail, along, across);
	Node* cloth = addObject(pole, name, "flag", texture, glm::vec3(0.05f, 2.7f, 0.0f));
	cloth->shader = flagShader.get();

	// It throws along its own x axis, so this axis is turned to the camp
	Node* catapult = addOnTrail(environment, catapultName, "catapult", trail, along, across + 2.6f);
	glm::vec3 way = CAMP_CENTER - catapult->position;
	catapult->rotation.y = glm::degrees(std::atan2(-way.z, way.x));
}

void buildTrails()
{
	Node* walls = environment->addChild("Walls");
	addWall(walls, ALLEY_WALL, "palisade", "camp");
	addWall(walls, MOUNTAIN_WALL, "cliff", "rock");
	addWall(walls, LAGOON_WALL_1, "palisade", "sea");
	addWall(walls, LAGOON_WALL_2, "palisade", "sea");

	// Every part of the long trails has the same gates of torches, with a heart near the middle
	Node* torches = environment->addChild("Torches");
	for (int trail = ALLEY_1; trail <= MOUNTAIN_3; trail++)
	{
		for (float along : { 10.0f, 30.0f, 50.0f, 70.0f })
		{
			addTorch(torches, getTrailPlace(trail, along, -4.9f), trail >= MOUNTAIN_1);
			addTorch(torches, getTrailPlace(trail, along, 4.9f), trail >= MOUNTAIN_1);
		}
		addPickup("heart", getTrailPlace(trail, 54.0f, 0.0f) + glm::vec3(0.0f, 1.0f, 0.0f));
		addPickup("marshmallow", getTrailPlace(trail, 30.0f, -3.0f) + glm::vec3(0.0f, 0.8f, 0.0f));
		addPickup("marshmallow", getTrailPlace(trail, 70.0f, 3.0f) + glm::vec3(0.0f, 0.8f, 0.0f));
	}
	addTorch(torches, getTrailPlace(LAGOON_PATH, 8.0f, -4.9f));
	addTorch(torches, getTrailPlace(LAGOON_PATH, 8.0f, 4.9f));

	for (const glm::vec2& place : LAGOON_HEARTS)
		addPickup("heart", getTrailPlace(LAGOON, place.x, place.y) + glm::vec3(0.0f, 1.0f, 0.0f));
	for (const glm::vec2& place : LAGOON_MARSHMALLOWS)
		addPickup("marshmallow", getTrailPlace(LAGOON, place.x, place.y) + glm::vec3(0.0f, 0.8f, 0.0f));

	Node* checkpoints = environment->addChild("Checkpoints");
	for (const glm::vec3& c : CAMPFIRES)
		addCampfire(checkpoints, "Checkpoint", getTrailPlace((int)c.x, c.y, c.z), false);

	addFlag("Red flag", "flag_red", "Catapult 1", ALLEY_3, 84.0f, 0.0f);
	addFlag("Blue flag", "flag_blue", "Catapult 2", LAGOON, 181.0f, -14.5f);
	addFlag("Golden flag", "flag_gold", "Catapult 3", MOUNTAIN_3, 86.0f, 0.0f);
}
