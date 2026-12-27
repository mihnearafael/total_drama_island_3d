#include "camp.hpp"

#include <algorithm>
#include <cmath>

#include "../Game/game.hpp"
#include "../Items/inventory.hpp"
#include "../Items/pickups.hpp"
#include "character.hpp"
#include "lights.hpp"
#include "platforms.hpp"
#include "scene.hpp"
#include "terrain.hpp"
#include "trails.hpp"

// One object that stands on the ground
struct Placement
{
	const char* name;
	const char* file;
	const char* textures;
	float x, z;
	float turn;			// degrees around Oy
	float size;
};

static const Placement OBJECTS[] =
{
	// The beach
	{ "Rock_Beach1", "rock", "camp", -7.0f, 39.0f, 20.0f, 1.3f },
	{ "Rock_Beach2", "rock", "camp", 8.0f, 40.0f, 75.0f, 1.0f },
	{ "Log_Beach", "log", "camp", -8.0f, 34.0f, 25.0f, 1.0f },
	{ "Gull_Beach", "gull", "camp", -5.0f, 37.0f, 40.0f, 1.0f },
	{ "Gull_Rock", "gull", "camp", 10.0f, 37.5f, -60.0f, 1.0f },

	// The middle of the camp
	{ "Signpost", "signpost", "sign", 3.2f, 20.0f, 0.0f, 1.0f },
	{ "Log_Fire1", "log", "camp", -3.6f, 3.0f, 90.0f, 1.0f },
	{ "Log_Fire2", "log", "camp", 3.6f, 3.0f, 90.0f, 1.0f },
	{ "Totem", "totem", "totem", -9.0f, 1.0f, 20.0f, 1.2f },
	{ "Cabin_Gophers", "cabin", "camp", -15.0f, 23.0f, 90.0f, 1.0f },
	{ "Cabin_Bass", "cabin", "camp", 15.0f, 23.0f, -90.0f, 1.0f },
	{ "Cabin_Chef", "chef_cabin", "camp", 15.0f, -5.0f, 0.0f, 1.0f },
};

// Torches give light at night: x, z
static const glm::vec2 TORCHES[] =
{
	glm::vec2(-3.0f, 33.0f), glm::vec2(3.0f, 33.0f), glm::vec2(-6.0f, 14.0f), glm::vec2(10.5f, -0.5f),
	glm::vec2(-16.0f, 14.5f), glm::vec2(-16.0f, 5.5f), glm::vec2(-5.5f, -12.0f), glm::vec2(5.5f, -12.0f)
};

// Things to pick up: x, z. The other ones are on the trails
static const glm::vec2 MARSHMALLOWS[] =
{
	glm::vec2(0.0f, 45.0f), glm::vec2(9.0f, 32.0f), glm::vec2(-10.0f, 27.0f), glm::vec2(20.0f, 24.0f), glm::vec2(5.0f, 3.0f)
};
static const glm::vec2 IDOL(-21.5f, 24.0f);		// hidden behind the cabin of the Gophers

// Adds an object from a table, standing on the ground
static Node* addOnGround(Node* parent, const std::string& name, const Placement& p)
{
	Node* node = addObject(parent, name, p.file, p.textures, glm::vec3(p.x, getTerrainHeight(p.x, p.z), p.z), p.turn, SOLID);
	node->scale = glm::vec3(p.size);
	return node;
}

static glm::vec3 getPlaceOnGround(glm::vec2 place, float height)
{
	return glm::vec3(place.x, getTerrainHeight(place.x, place.y) + height, place.y);
}

// Is this place free for a tree? Not in the water, not in the camp and not so close to a wall that somebody could jump over it
static bool isForest(float x, float z)
{
	glm::vec2 point(x, z);
	return getTerrainHeight(x, z) > 1.0f && glm::distance(point, glm::vec2(0.0f, 10.0f)) > 27.0f && getTrailDistance(point) > 17.0f;
}

// Trees in a spiral around the camp. The golden angle (137.5 degrees) spreads them evenly, like the seeds of a sunflower
static void addForest(Node* parent)
{
	static const char* FILES[] = { "pine", "pine", "tree", "pine", "bush" };

	for (int i = 0; i < 900; i++)
	{
		float radius = 8.2f * std::sqrt((float)i);
		float angle = glm::radians(137.5f * i);
		float x = radius * std::cos(angle);
		float z = radius * std::sin(angle);

		if (isForest(x, z))
		{
			const char* file = FILES[i % 5];
			float size = 1.2f + 0.2f * (i % 4);
			addOnGround(parent, file, { "", file, "camp", x, z, 40.0f * (i % 9), size });
		}
	}
}

void buildCamp()
{
	calculateTerrain();
	Node* ground = addObject(environment, "Ground", "terrain", "sand grass rock", glm::vec3(0.0f));
	ground->shader = mountainShader.get();
	ground->model->mesh = createTerrain();

	Node* sun = addObject(environment, "Sun", "sphere", "", lightPos);
	sun->shader = lightShader.get();
	sun->scale = lightScale * 2.0f;

	Node* buildings = environment->addChild("Objects");
	for (const Placement& p : OBJECTS)
		addOnGround(buildings, p.name, p);
	addCampfire(buildings, "Campfire", getPlaceOnGround(glm::vec2(0.0f, 3.0f), 0.0f), true);
	for (const glm::vec2& place : TORCHES)
		addTorch(buildings, getPlaceOnGround(place, 0.0f));

	Node* dock = addObject(buildings, "Dock", "dock", "camp", glm::vec3(0.0f, PLATFORM_LEVEL, 49.0f), 0.0f, SOLID);
	for (int i = 0; i < 5; i++)
		for (float x : { -2.0f, 2.0f })
			addObject(dock, "Post", "dock_post", "camp", glm::vec3(x, 0.0f, 8.4f - 3.6f * i), 0.0f, SOLID);
	addObject(buildings, "Boat", "boat", "camp", glm::vec3(4.5f, WATER_LEVEL - 0.1f, 50.0f), 80.0f, MOVING);

	buildTrails();
	createPlatforms();
	addForest(environment->addChild("Trees"));

	// The door of Chef's cabin turns around its left side. The key appears after the third flag
	Node* cabin = buildings->find("Cabin_Chef");
	addObject(cabin, "Door", "cabin_door", "camp", glm::vec3(-0.67f, 0.05f, 3.24f), 0.0f, MOVING);
	Node* key = addObject(items, ITEMS[KEY].name, ITEMS[KEY].file, ITEMS[KEY].textures, getPlaceOnGround(glm::vec2(-6.5f, 2.5f), 1.1f));
	key->shader = itemShader.get();
	key->visible = false;

	for (const glm::vec2& place : MARSHMALLOWS)
		addPickup("marshmallow", glm::vec3(place.x, std::max(getTerrainHeight(place.x, place.y), PLATFORM_LEVEL) + 0.8f, place.y));
	addPickup("idol", getPlaceOnGround(IDOL, 0.6f));

	// Chris watches from the beach with his megaphone
	Node* chris = environment->addChild("Chris");
	chris->position = glm::vec3(3.2f, getTerrainHeight(3.2f, 38.0f), 38.0f);
	chris->rotation.y = -20.0f;
	buildCharacter(chris, "chris", "hair_chris", SOLID);
	chris->find("RightArm")->rotation.x = -125.0f;
	Node* megaphone = addObject(chris->find("RightArm"), "Megaphone", "megaphone", "camp", glm::vec3(0.05f, -0.55f, 0.1f), 0.0f, SOLID);
	megaphone->rotation.x = 125.0f;

	Node* surface = addObject(water, "Sea", "plane", "", glm::vec3(0.0f, WATER_LEVEL, 0.0f));
	surface->shader = waterShader.get();
	surface->scale = glm::vec3(13.0f, 1.0f, 13.0f);
	surface->color = glm::vec3(0.09f, 0.55f, 0.65f);

	updateCamp();
}

void updateCamp()
{
	updateDayAndNight();

	Node* sun = environment->find("Sun");
	sun->position = lightPos;
	sun->color = isNight ? glm::vec3(0.85f, 0.90f, 1.0f) : glm::vec3(1.0f, 0.90f, 0.55f);

	// The boat rocks on the water
	Node* boat = environment->find("Boat");
	boat->position.y = WATER_LEVEL - 0.1f + 0.08f * (float)std::sin(gameTime * 1.3);
	boat->rotation.z = 4.0f * (float)std::sin(gameTime * 0.9);
}
