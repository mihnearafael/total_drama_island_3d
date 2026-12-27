#include "camp.hpp"

#include <algorithm>
#include <cmath>

#include "../Game/game.hpp"
#include "../Items/inventory.hpp"
#include "../Items/pickups.hpp"
#include "character.hpp"
#include "lights.hpp"
#include "scene.hpp"
#include "terrain.hpp"

// One object that stands on the ground
struct Placement
{
	const char* name;
	const char* file;
	const char* textures;
	float x, z;
	float turn;			// degrees around Oy
	float size;
	Solid solid;
};

static const Placement OBJECTS[] =
{
	// The beach
	{ "Rock_Beach1", "rock", "camp", -7.0f, 39.0f, 20.0f, 1.3f, WHOLE_MODEL },
	{ "Rock_Beach2", "rock", "camp", 8.0f, 40.0f, 75.0f, 1.0f, WHOLE_MODEL },
	{ "Log_Beach", "log", "camp", -8.0f, 34.0f, 25.0f, 1.0f, WHOLE_MODEL },
	{ "Gull_Beach", "gull", "camp", -5.0f, 37.0f, 40.0f, 1.0f, TRUNK },
	{ "Gull_Rock", "gull", "camp", 10.0f, 37.5f, -60.0f, 1.0f, TRUNK },

	// The middle of the camp
	{ "Signpost", "signpost", "sign", 3.2f, 20.0f, 0.0f, 1.0f, TRUNK },
	{ "Campfire", "campfire", "camp", 0.0f, 3.0f, 0.0f, 1.0f, WHOLE_MODEL },
	{ "Log_Fire1", "log", "camp", -3.6f, 3.0f, 90.0f, 1.0f, WHOLE_MODEL },
	{ "Log_Fire2", "log", "camp", 3.6f, 3.0f, 90.0f, 1.0f, WHOLE_MODEL },
	{ "Totem", "totem", "totem", -9.0f, 1.0f, 20.0f, 1.2f, WHOLE_MODEL },
	{ "Cabin_Gophers", "cabin", "camp", -15.0f, 23.0f, 90.0f, 1.0f, WHOLE_MODEL },
	{ "Cabin_Bass", "cabin", "camp", 15.0f, 23.0f, -90.0f, 1.0f, WHOLE_MODEL },
	{ "Cabin_Chef", "chef_cabin", "camp", 15.0f, -5.0f, 0.0f, 1.0f, WHOLE_MODEL },

	// The rocks at the end of Barrel Alley
	{ "Rock_Alley1", "rock", "camp", -65.0f, 6.0f, 10.0f, 3.2f, WALL },
	{ "Rock_Alley2", "rock", "camp", -65.0f, 11.0f, 80.0f, 3.4f, WALL },
	{ "Rock_Alley3", "rock", "camp", -65.0f, 15.5f, 40.0f, 3.0f, WALL },

	// The rocks behind the golden flag
	{ "Rock_Top1", "rock", "camp", -4.5f, -62.0f, 10.0f, 2.8f, WALL },
	{ "Rock_Top2", "rock", "camp", 0.0f, -63.5f, 60.0f, 3.2f, WALL },
	{ "Rock_Top3", "rock", "camp", 4.5f, -62.0f, 130.0f, 2.8f, WALL },
};

// Torches give light at night: x, z
static const glm::vec2 TORCHES[] =
{
	glm::vec2(-3.0f, 33.0f), glm::vec2(3.0f, 33.0f), glm::vec2(-6.0f, 14.0f), glm::vec2(10.5f, -0.5f),
	glm::vec2(-19.0f, 3.8f), glm::vec2(-38.0f, 3.8f), glm::vec2(-57.0f, 3.8f),
	glm::vec2(18.0f, 16.2f), glm::vec2(33.0f, 16.2f),
	glm::vec2(-6.0f, -15.0f), glm::vec2(6.0f, -28.0f), glm::vec2(-6.0f, -41.0f), glm::vec2(5.0f, -55.0f)
};

// Platforms over the lagoon: x, z, size
static const glm::vec3 PLATFORMS[] =
{
	glm::vec3(38.5f, 10.0f, 1.0f), glm::vec3(43.0f, 7.0f, 1.0f), glm::vec3(49.5f, 9.0f, 2.0f),
	glm::vec3(55.5f, 12.5f, 1.0f), glm::vec3(60.5f, 10.0f, 1.3f)
};

// Things to pick up: x, z
static const glm::vec2 MARSHMALLOWS[] =
{
	glm::vec2(0.0f, 45.0f), glm::vec2(9.0f, 32.0f), glm::vec2(-10.0f, 27.0f), glm::vec2(20.0f, 24.0f), glm::vec2(5.0f, 3.0f),
	glm::vec2(-28.0f, 13.0f), glm::vec2(-40.0f, 6.5f), glm::vec2(-52.0f, 12.0f),
	glm::vec2(27.0f, 7.0f), glm::vec2(4.0f, -19.0f), glm::vec2(-4.0f, -35.0f), glm::vec2(4.0f, -48.0f)
};
static const glm::vec2 HEARTS[] = { glm::vec2(-24.0f, 13.5f), glm::vec2(22.0f, 13.5f), glm::vec2(-4.5f, -15.0f) };
static const glm::vec2 IDOL(-21.5f, 24.0f);		// hidden behind the cabin of the Gophers

static const float WATER_OBJECTS_Y = 0.2f;		// height of the dock and of the platforms

// Adds an object from a table, standing on the ground
static Node* addOnGround(Node* parent, const std::string& name, const Placement& p)
{
	Node* node = addObject(parent, name, p.file, p.textures, glm::vec3(p.x, getTerrainHeight(p.x, p.z), p.z), p.turn, p.solid);
	node->scale = glm::vec3(p.size);
	return node;
}

static void addTorch(Node* parent, const std::string& name, glm::vec2 place)
{
	Node* torch = addOnGround(parent, name, { "", "torch", "camp", place.x, place.y, 0.0f, 1.0f, TRUNK });
	Node* flame = addObject(torch, "Flame", "flame", "", glm::vec3(0.0f, 2.1f, 0.0f));
	flame->shader = flameShader.get();
	flame->scale = glm::vec3(0.7f);
	pointLights.push_back({ torch->position + glm::vec3(0.0f, 2.6f, 0.0f), glm::vec3(1.6f, 0.95f, 0.45f), true });
}

// A pole with a waving cloth. The tasks look for these names
static void addFlag(const std::string& name, const std::string& texture, float x, float y, float z, float turn)
{
	Node* pole = addObject(environment, "Flagpole", "flagpole", "camp", glm::vec3(x, y, z), turn, TRUNK);
	Node* cloth = addObject(pole, name, "flag", texture, glm::vec3(0.05f, 2.7f, 0.0f));
	cloth->shader = flagShader.get();
}

// Fences or rocks on both sides of a track. Nobody can jump over them, so the barrels cannot be avoided
static void addTrackSides(Node* parent)
{
	for (int i = 0; i < 10; i++)
	{
		float x = -21.0f - 4.0f * i;
		addOnGround(parent, "Fence", { "", "fence", "camp", x, 4.5f, 0.0f, 1.0f, WALL });
		addOnGround(parent, "Fence", { "", "fence", "camp", x, 15.5f, 180.0f, 1.0f, WALL });
	}

	for (int i = 0; i < 4; i++)
	{
		float x = 20.0f + 4.0f * i;
		addOnGround(parent, "Fence", { "", "fence", "camp", x, 4.5f, 0.0f, 1.0f, WALL });
		addOnGround(parent, "Fence", { "", "fence", "camp", x, 15.5f, 180.0f, 1.0f, WALL });
	}

	for (int i = 0; i < 12; i++)
	{
		float z = -16.0f - 4.0f * i;
		addOnGround(parent, "Rock", { "", "rock", "camp", -7.5f, z, 50.0f * i, 2.3f, WALL });
		addOnGround(parent, "Rock", { "", "rock", "camp", 7.5f, z, 70.0f * i, 2.3f, WALL });
	}
}

// Is this place free for a tree? Not in the water, on the tracks or between the cabins
static bool isForest(float x, float z)
{
	bool water = getTerrainHeight(x, z) < 0.0f || z > 34.0f || glm::distance(glm::vec2(x, z), glm::vec2(56.0f, 10.0f)) < 28.0f;
	bool alley = x < 0.0f && z > 1.0f && z < 19.0f;
	bool mountain = std::abs(x) < 12.0f && z < 0.0f;
	bool camp = glm::length(glm::vec2(x, z - 10.0f)) < 27.0f;
	return !water && !alley && !mountain && !camp;
}

// Trees in a spiral around the camp. The golden angle (137.5 degrees) spreads them evenly, like the seeds of a sunflower
static void addForest(Node* parent)
{
	static const char* FILES[] = { "pine", "pine", "tree", "pine", "bush" };

	for (int i = 0; i < 230; i++)
	{
		float radius = 4.6f * std::sqrt((float)i);
		float angle = glm::radians(137.5f * i);
		float x = radius * std::cos(angle);
		float z = radius * std::sin(angle);

		if (isForest(x, z))
		{
			const char* file = FILES[i % 5];
			float size = 1.1f + 0.15f * (i % 4);
			addOnGround(parent, file, { "", file, "camp", x, z, 40.0f * (i % 9), size, TRUNK });
		}
	}
}

void buildCamp()
{
	Node* ground = addObject(environment, "Ground", "plane1", "sand grass rock", glm::vec3(0.0f));
	ground->shader = mountainShader.get();
	ground->scale = glm::vec3(0.4f, 1.0f, 0.4f);		// the grid is 600 long, the island 240

	Node* sun = addObject(environment, "Sun", "sphere", "", lightPos);
	sun->shader = lightShader.get();
	sun->scale = lightScale;

	Node* buildings = environment->addChild("Objects");
	for (const Placement& p : OBJECTS)
		addOnGround(buildings, p.name, p);

	Node* dock = addObject(buildings, "Dock", "dock", "camp", glm::vec3(0.0f, WATER_OBJECTS_Y, 49.0f), 0.0f, WHOLE_MODEL);
	for (int i = 0; i < 5; i++)
		for (float x : { -2.0f, 2.0f })
			addObject(dock, "Post", "dock_post", "camp", glm::vec3(x, 0.0f, 8.4f - 3.6f * i), 0.0f, TRUNK);
	addObject(buildings, "Boat", "boat", "camp", glm::vec3(4.5f, WATER_LEVEL - 0.1f, 50.0f), 80.0f, WHOLE_MODEL);

	Node* fire = addObject(buildings->find("Campfire"), "Flame", "flame", "", glm::vec3(0.0f, 0.2f, 0.0f));
	fire->shader = flameShader.get();
	fire->scale = glm::vec3(1.7f);
	pointLights.push_back({ glm::vec3(0.0f, 1.8f, 3.0f), glm::vec3(2.4f, 1.3f, 0.5f), true });

	Node* torches = environment->addChild("Torches");
	for (const glm::vec2& place : TORCHES)
		addTorch(torches, "Torch", place);

	Node* platforms = environment->addChild("Platforms");
	for (const glm::vec3& p : PLATFORMS)
	{
		Node* platform = addObject(platforms, "Platform", "platform", "camp", glm::vec3(p.x, WATER_OBJECTS_Y, p.y), 0.0f, WHOLE_MODEL);
		platform->scale = glm::vec3(p.z, 1.0f, p.z);
	}

	addTrackSides(environment->addChild("Tracks"));
	addForest(environment->addChild("Trees"));

	addFlag("Red flag", "flag_red", -59.0f, getTerrainHeight(-59.0f, 10.0f), 10.0f, 90.0f);
	addFlag("Blue flag", "flag_blue", 60.5f, WATER_OBJECTS_Y, 10.0f, 90.0f);
	addFlag("Golden flag", "flag_gold", 0.0f, getTerrainHeight(0.0f, -57.0f), -57.0f, 0.0f);

	// The door of Chef's cabin turns around its left side. The key appears after the third flag
	Node* cabin = buildings->find("Cabin_Chef");
	addObject(cabin, "Door", "cabin_door", "camp", glm::vec3(-0.67f, 0.05f, 3.24f));
	Node* key = addObject(items, ITEMS[KEY].name, ITEMS[KEY].file, ITEMS[KEY].textures, glm::vec3(-6.5f, getTerrainHeight(-6.5f, 2.5f) + 1.1f, 2.5f));
	key->shader = itemShader.get();
	key->visible = false;

	for (const glm::vec2& place : MARSHMALLOWS)
		addPickup("marshmallow", glm::vec3(place.x, std::max(getTerrainHeight(place.x, place.y), 0.2f) + 0.8f, place.y));
	for (const glm::vec2& place : HEARTS)
		addPickup("heart", glm::vec3(place.x, getTerrainHeight(place.x, place.y) + 1.0f, place.y));
	addPickup("idol", glm::vec3(IDOL.x, getTerrainHeight(IDOL.x, IDOL.y) + 0.6f, IDOL.y));

	// Chris watches from the beach with his megaphone
	Node* chris = environment->addChild("Chris");
	chris->position = glm::vec3(3.2f, getTerrainHeight(3.2f, 38.0f), 38.0f);
	chris->rotation.y = -20.0f;
	buildCharacter(chris, "chris", "hair_chris");
	chris->find("Body")->solid = TRUNK;
	chris->find("RightArm")->rotation.x = -125.0f;
	Node* megaphone = addObject(chris->find("RightArm"), "Megaphone", "megaphone", "camp", glm::vec3(0.05f, -0.55f, 0.1f));
	megaphone->rotation.x = 125.0f;

	Node* surface = addObject(water, "Sea", "plane", "", glm::vec3(0.0f, WATER_LEVEL, 0.0f));
	surface->shader = waterShader.get();
	surface->scale = glm::vec3(4.0f, 1.0f, 4.0f);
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
