#include "scenery.hpp"

#include <cmath>

#include "../Game/game.hpp"
#include "../Player/player.hpp"
#include "lights.hpp"
#include "scene.hpp"
#include "terrain.hpp"
#include "trails.hpp"

static const float SNOW_LEVEL = 12.0f;		// the vertex shader of the mountains paints snow around this height
static const float ISLAND_RADIUS = 260.0f;

// ---------- what grows where

enum Region { NOWHERE, MEADOW, GREEN_FOREST, AUTUMN_FOREST, SNOW, LAGOON_SHORE, SHALLOW_WATER };

struct Plant
{
	const char* file;
	const char* textures;		// the same tree looks different with the colors of another region
	Region region;
	float spacing;				// a larger number means fewer plants
	float space;				// the smallest distance to the middle of a trail. Nobody can jump from a tree over a wall
	float size;
	Solid solid;
};

static const Plant PLANTS[] =
{
	{ "grass_patch", "camp", MEADOW, 2.1f, 4.5f, 0.9f, WALK_THROUGH },
	{ "flowers", "camp", MEADOW, 3.6f, 5.0f, 0.9f, WALK_THROUGH },

	{ "pine", "camp", GREEN_FOREST, 7.5f, 17.0f, 1.5f, SOLID },
	{ "tree", "camp", GREEN_FOREST, 10.0f, 17.0f, 1.5f, SOLID },
	{ "bush", "camp", GREEN_FOREST, 14.0f, 17.0f, 1.3f, SOLID },
	{ "boulder", "rock", GREEN_FOREST, 24.0f, 17.0f, 1.6f, SOLID },
	{ "fern", "camp", GREEN_FOREST, 11.0f, 9.0f, 1.2f, WALK_THROUGH },
	{ "toadstools", "camp", GREEN_FOREST, 20.0f, 9.0f, 1.2f, WALK_THROUGH },

	{ "tree", "autumn", AUTUMN_FOREST, 7.0f, 17.0f, 1.6f, SOLID },
	{ "pine", "autumn", AUTUMN_FOREST, 15.0f, 17.0f, 1.5f, SOLID },
	{ "bush", "autumn", AUTUMN_FOREST, 12.0f, 17.0f, 1.4f, SOLID },
	{ "boulder", "rock", AUTUMN_FOREST, 24.0f, 17.0f, 1.6f, SOLID },
	{ "toadstools", "autumn", AUTUMN_FOREST, 18.0f, 9.0f, 1.4f, WALK_THROUGH },

	{ "pine", "ice", SNOW, 7.5f, 17.0f, 1.7f, SOLID },
	{ "bush", "ice", SNOW, 17.0f, 17.0f, 1.3f, SOLID },
	{ "crystals", "ice", SNOW, 20.0f, 17.0f, 1.8f, SOLID },
	{ "boulder", "rock", SNOW, 24.0f, 17.0f, 1.8f, SOLID },

	{ "palm", "sea", LAGOON_SHORE, 7.5f, 17.0f, 1.3f, SOLID },
	{ "fern", "sea", LAGOON_SHORE, 8.0f, 9.0f, 1.3f, WALK_THROUGH },
	{ "bush", "sea", LAGOON_SHORE, 15.0f, 17.0f, 1.2f, SOLID },
	{ "boulder", "rock", LAGOON_SHORE, 24.0f, 17.0f, 1.4f, SOLID },

	{ "reeds", "sea", SHALLOW_WATER, 6.5f, 9.0f, 1.2f, WALK_THROUGH },
	{ "lily_pads", "sea", SHALLOW_WATER, 8.0f, 9.0f, 1.2f, WALK_THROUGH }
};

static Region getRegion(float x, float z)
{
	float height = getTerrainHeight(x, z);

	if (height < WATER_LEVEL - 0.2f)
		return height > -2.2f ? SHALLOW_WATER : NOWHERE;
	if (height < 0.9f)
		return NOWHERE;				// the beach stays empty
	if (glm::distance(glm::vec2(x, z), glm::vec2(0.0f, 10.0f)) < 27.0f)
		return MEADOW;
	if (height > SNOW_LEVEL)
		return SNOW;
	if (x > 35.0f && z > -70.0f)
		return LAGOON_SHORE;
	return x < -35.0f ? AUTUMN_FOREST : GREEN_FOREST;
}

// Plants in a spiral around the camp. The golden angle (137.5 degrees) spreads them evenly, like the seeds of a sunflower
static void addPlants(Node* parent, const Plant& plant, float startAngle)
{
	for (int i = 1; plant.spacing * std::sqrt((float)i) < ISLAND_RADIUS; i++)
	{
		float radius = plant.spacing * std::sqrt((float)i);
		float angle = glm::radians(startAngle + 137.5f * i);
		float x = radius * std::cos(angle);
		float z = radius * std::sin(angle);

		if (getRegion(x, z) == plant.region && getTrailDistance(glm::vec2(x, z)) > plant.space)
		{
			float height = getTerrainHeight(x, z);
			if (std::string(plant.file) == "lily_pads")
				height = WATER_LEVEL;		// they float
			Node* node = addObject(parent, plant.file, plant.file, plant.textures, glm::vec3(x, height, z), 40.0f * (i % 9), plant.solid);
			node->scale = glm::vec3(plant.size * (0.8f + 0.1f * (i % 5)));
		}
	}
}

// ---------- landmarks

struct Landmark
{
	const char* file;
	const char* textures;
	float x, z;
	float height;			// above the ground
	float turn;				// degrees around Oy
	float size;
};

static const Landmark LANDMARKS[] =
{
	// The camp and its beach
	{ "tent", "camp", -20.0f, 32.0f, 0.0f, 120.0f, 1.2f }, { "tent_blue", "camp", -23.5f, 27.0f, 0.0f, 100.0f, 1.2f },
	{ "tent_blue", "camp", 21.0f, 31.0f, 0.0f, -130.0f, 1.2f },
	{ "picnic_table", "camp", -9.0f, 19.0f, 0.0f, 25.0f, 1.0f }, { "picnic_table", "camp", 9.0f, 17.5f, 0.0f, -15.0f, 1.0f },
	{ "confession_cabin", "camp", 11.0f, 30.0f, 0.0f, 200.0f, 1.0f }, { "loudspeaker", "camp", 6.0f, 6.5f, 0.0f, 0.0f, 1.0f },
	{ "gate_board", "sign_confession", 10.6f, 28.9f, 2.3f, 200.0f, 0.3f },
	{ "tv_camera", "camp", 6.0f, 36.0f, 0.0f, -80.0f, 1.0f }, { "tv_camera", "camp", -5.0f, -2.5f, 0.0f, 30.0f, 1.0f },
	{ "spotlight", "camp", -7.0f, 31.0f, 0.0f, 160.0f, 1.0f }, { "spotlight", "camp", 8.5f, -9.0f, 0.0f, -20.0f, 1.0f },
	{ "log_pile", "camp", 21.5f, -4.0f, 0.0f, 90.0f, 1.0f }, { "stump", "camp", 20.0f, -0.5f, 0.0f, 40.0f, 1.0f },
	{ "billboard", "poster", -9.5f, 35.5f, -0.3f, -150.0f, 0.8f }, { "canoe", "camp", 11.5f, 36.0f, 0.1f, 65.0f, 1.0f },
	{ "canoe", "camp", 13.5f, 35.0f, 0.1f, 50.0f, 1.0f }, { "umbrella", "sea", -12.5f, 38.5f, 0.0f, 20.0f, 1.0f },
	{ "umbrella", "sea", -17.0f, 37.0f, 0.0f, 100.0f, 1.0f }, { "sand_castle", "sea", -9.0f, 41.0f, 0.0f, 30.0f, 0.8f },
	{ "shipwreck", "camp", 34.0f, 60.0f, 3.0f, 150.0f, 1.3f },

	// Around Barrel Alley
	{ "watch_tower", "camp", -48.0f, 37.0f, 0.0f, 180.0f, 1.6f }, { "watch_tower", "camp", -140.0f, -35.0f, 0.0f, -90.0f, 1.6f },
	{ "watch_tower", "camp", -165.0f, -56.0f, 0.0f, 180.0f, 1.6f }, { "bear", "camp", -29.0f, 25.0f, 0.0f, 120.0f, 1.3f },
	{ "rock_arch", "rock", -34.0f, -12.0f, 0.0f, 40.0f, 1.4f },

	// Around the lagoon
	{ "lighthouse", "sea", 60.0f, 47.0f, 0.0f, 180.0f, 1.3f }, { "giant_skull", "camp", 97.0f, -38.0f, 1.6f, 10.0f, 2.0f },
	{ "giant_ribs", "camp", 115.0f, -40.0f, 0.4f, 15.0f, 1.5f }, { "treasure_chest", "camp", 101.5f, -33.5f, 0.0f, 20.0f, 1.3f },
	{ "rock_arch", "rock", 140.0f, 33.0f, -1.0f, 100.0f, 2.2f }, { "umbrella", "sea", 40.0f, 24.0f, 0.0f, 0.0f, 1.2f },

	// The mountain
	{ "deer", "camp", 21.0f, -24.0f, 0.0f, -100.0f, 1.2f }, { "deer", "camp", 24.0f, -29.0f, 0.0f, 20.0f, 1.0f },
	{ "igloo", "ice", 40.0f, -115.0f, 0.0f, 0.0f, 1.6f }, { "snowman", "camp", 46.0f, -111.0f, 0.0f, 20.0f, 1.5f },
	{ "penguin", "camp", 42.5f, -110.5f, 0.0f, -20.0f, 1.0f }, { "penguin", "camp", 43.8f, -109.6f, 0.0f, 30.0f, 0.8f }, { "penguin", "camp", 38.0f, -110.0f, 0.0f, 10.0f, 1.1f },
	{ "watch_tower", "ice", 109.0f, -140.0f, 0.0f, -90.0f, 1.6f }
};

// ---------- beside the trails

struct Gate
{
	int trail;
	const char* sign;
};
static const Gate GATES[] = { { ALLEY_1, "sign_alley" }, { LAGOON_PATH, "sign_lagoon" }, { MOUNTAIN_1, "sign_mountain" } };

// Nobody bumps into these, because they are too high or too soft
static Node* addDecoration(Node* parent, const std::string& file, int trail, float along, float across, float height, float turn)
{
	Node* node = addOnTrail(parent, file, file, trail, along, across, turn);
	node->position.y += height;
	node->solid = WALK_THROUGH;
	return node;
}

// Shields, crystals or lifebuoys on the walls, and little flags between them
static void decorateTrail(Node* parent, int trail, float length)
{
	std::string textures = getTrailTextures(trail);
	std::string trophy = textures == "camp" ? "trophy" : "trophy_" + textures;
	float wall = textures == "ice" ? 5.9f : 5.3f;		// how far the walls are from the middle

	for (float along = 6.0f; along < length; along += 12.0f)
	{
		// They look towards the other wall
		addDecoration(parent, trophy, trail, along, -wall, 5.6f, 90.0f);
		addDecoration(parent, trophy, trail, along + 6.0f, wall, 5.6f, -90.0f);
	}
	for (float along = 12.0f; along < length; along += 24.0f)
		addDecoration(parent, "pennants", trail, along, 0.0f, 6.2f, 0.0f);
}

// The middle part of the mountain trail goes through a cave with glowing crystals
static void addCave(Node* parent)
{
	for (float along = 10.0f; along < 70.0f; along += 8.0f)
	{
		Node* roof = addOnTrail(parent, "CaveRoof", "cave_roof", MOUNTAIN_2, along, 0.0f, 90.0f);
		roof->model = getModel("cave_roof", "rock");
		roof->position.y += 7.3f;
	}
	for (float along : { 18.0f, 42.0f, 66.0f })
		pointLights.push_back({ getTrailPlace(MOUNTAIN_2, along, -4.5f) + glm::vec3(0.0f, 5.5f, 0.0f), glm::vec3(0.5f, 0.5f, 1.4f), false });
}

// ---------- everything that moves on a circle

struct Traveller
{
	const char* file;
	const char* textures;
	glm::vec3 center;
	float radius;
	float speed;			// degrees in a second
	float wave;				// how far it goes up and down
	float size;
};

static const Traveller TRAVELLERS[] =
{
	{ "flying_gull", "camp", glm::vec3(0.0f, 15.0f, 48.0f), 16.0f, 22.0f, 1.5f, 1.3f }, { "flying_gull", "camp", glm::vec3(5.0f, 18.0f, 44.0f), 22.0f, -17.0f, 1.0f, 1.3f },
	{ "flying_gull", "camp", glm::vec3(60.0f, 16.0f, 8.0f), 24.0f, 16.0f, 2.0f, 1.3f }, { "flying_gull", "camp", glm::vec3(125.0f, 14.0f, 0.0f), 26.0f, -15.0f, 2.0f, 1.3f },
	{ "shark", "sea", glm::vec3(62.0f, -0.95f, -10.0f), 8.0f, 24.0f, 0.12f, 1.2f }, { "shark", "sea", glm::vec3(90.0f, -0.95f, 17.0f), 8.0f, -26.0f, 0.12f, 1.3f },
	{ "shark", "sea", glm::vec3(118.0f, -0.95f, -20.0f), 8.0f, 25.0f, 0.12f, 1.2f }, { "shark", "sea", glm::vec3(152.0f, -0.95f, 8.0f), 9.0f, -22.0f, 0.12f, 1.4f },
	{ "balloon", "camp", glm::vec3(-20.0f, 56.0f, -35.0f), 62.0f, 1.5f, 2.0f, 1.6f }, { "balloon", "sea", glm::vec3(100.0f, 42.0f, 5.0f), 40.0f, -1.8f, 2.0f, 1.4f },
	{ "cloud", "camp", glm::vec3(0.0f, 95.0f, 0.0f), 60.0f, 0.5f, 1.0f, 1.8f }, { "cloud", "camp", glm::vec3(20.0f, 105.0f, -60.0f), 130.0f, 0.4f, 1.0f, 2.4f },
	{ "cloud", "camp", glm::vec3(-60.0f, 90.0f, -20.0f), 150.0f, -0.4f, 1.0f, 2.2f }, { "cloud", "camp", glm::vec3(60.0f, 100.0f, 40.0f), 120.0f, 0.45f, 1.0f, 2.0f },
	{ "cloud", "camp", glm::vec3(-30.0f, 110.0f, -100.0f), 90.0f, -0.5f, 1.0f, 2.5f }, { "cloud", "camp", glm::vec3(0.0f, 88.0f, -30.0f), 210.0f, 0.3f, 1.0f, 2.6f }
};

// ---------- the weather around the player

struct Weather
{
	const char* name;
	const char* file;
	const char* textures;
	glm::vec3 speed;		// meters in a second
};

static const Weather WEATHER[] =
{
	{ "Snow", "snowflakes", "ice", glm::vec3(0.6f, -1.6f, 0.3f) },
	{ "Leaves", "falling_leaves", "autumn", glm::vec3(0.9f, -0.9f, 0.4f) },
	{ "Fireflies", "sphere", "", glm::vec3(0.4f, 0.12f, 0.3f) }
};
static const int WEATHER_PIECES = 40;
static const float WEATHER_SIZE = 26.0f;		// the side of the cube around the player that they fill

void buildScenery()
{
	Node* plants = environment->addChild("Plants");
	float startAngle = 0.0f;
	for (const Plant& plant : PLANTS)
	{
		addPlants(plants, plant, startAngle);
		startAngle += 50.0f;
	}

	Node* landmarks = environment->addChild("Landmarks");
	for (const Landmark& l : LANDMARKS)
		addObject(landmarks, l.file, l.file, l.textures, glm::vec3(l.x, getTerrainHeight(l.x, l.z) + l.height, l.z), l.turn, SOLID)->scale = glm::vec3(l.size);

	Node* decorations = environment->addChild("Decorations");
	for (int trail = ALLEY_1; trail <= MOUNTAIN_3; trail++)
		decorateTrail(decorations, trail, 78.0f);
	decorateTrail(decorations, LAGOON_PATH, 14.0f);
	for (const Gate& gate : GATES)
	{
		Node* posts = addOnTrail(decorations, "Gate", "gate", gate.trail, 0.5f, 0.0f);
		addObject(posts, "Board", "gate_board", gate.sign, glm::vec3(0.0f, 5.6f, 0.0f));
	}
	addCave(decorations);

	Node* travellers = environment->addChild("Travellers");
	for (const Traveller& t : TRAVELLERS)
		addObject(travellers, t.file, t.file, t.textures, t.center)->scale = glm::vec3(t.size);

	for (const Weather& weather : WEATHER)
	{
		Node* group = environment->addChild(weather.name);
		for (int i = 0; i < WEATHER_PIECES; i++)
			addObject(group, "Piece", weather.file, weather.textures, glm::vec3(0.0f));
	}

	// Snow and fireflies are not darker on one side, so they have the simple shader of the lamps
	for (std::unique_ptr<Node>& flake : environment->find("Snow")->children)
		flake->shader = lightShader.get();
	for (std::unique_ptr<Node>& firefly : environment->find("Fireflies")->children)
	{
		firefly->shader = lightShader.get();
		firefly->scale = glm::vec3(0.002f);
		firefly->color = glm::vec3(0.95f, 1.0f, 0.45f);
	}
}

// Every traveller goes around its center: the cosine and the sine of an angle give the place on a circle
static void moveTravellers()
{
	int i = 0;
	for (std::unique_ptr<Node>& node : environment->find("Travellers")->children)
	{
		const Traveller& t = TRAVELLERS[i];
		float degrees = 70.0f * i + t.speed * (float)gameTime;
		float angle = glm::radians(degrees);
		node->position = t.center + glm::vec3(t.radius * std::cos(angle), t.wave * std::sin(3.0f * angle), t.radius * std::sin(angle));
		node->rotation.y = -degrees + (t.speed < 0.0f ? 180.0f : 0.0f);		// it looks where it goes
		i++;
	}
}

// The pieces fill a cube around the player. A piece that leaves the cube on one side comes back on the other side
static void moveWeather(const Weather& weather, bool isVisible)
{
	Node* group = environment->find(weather.name);
	group->visible = isVisible;
	if (!isVisible)
		return;

	int i = 0;
	for (std::unique_ptr<Node>& piece : group->children)
	{
		glm::vec3 place = glm::vec3(97.3f, 31.7f, 57.1f) * (float)i + weather.speed * (float)gameTime;
		glm::vec3 half(WEATHER_SIZE / 2.0f);
		piece->position = player.node->position - half + glm::mod(place - player.node->position, glm::vec3(WEATHER_SIZE));
		piece->rotation.y = 40.0f * i + 25.0f * (float)gameTime;
		i++;
	}
}

void updateScenery()
{
	moveTravellers();

	glm::vec3 place = player.node->position;
	bool isInSnow = place.y > SNOW_LEVEL - 4.0f && place.z < -70.0f && place.x > -40.0f;
	bool isInAutumn = place.x < -30.0f;
	moveWeather(WEATHER[0], isInSnow);
	moveWeather(WEATHER[1], isInAutumn && !isInSnow);
	moveWeather(WEATHER[2], isNight && !isInSnow && !isInAutumn);
}
