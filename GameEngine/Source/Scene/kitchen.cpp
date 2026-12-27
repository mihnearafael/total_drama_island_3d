#include "kitchen.hpp"

#include <cmath>

#include "../Game/game.hpp"
#include "../Items/inventory.hpp"
#include "../Items/pickups.hpp"
#include "lights.hpp"
#include "scene.hpp"

// One piece of furniture
struct Furniture
{
	const char* name;
	const char* file;
	const char* textures;
	glm::vec3 position;
	float turn;			// degrees around Oy
	Solid solid;
};

static const Furniture FURNITURE[] =
{
	// The room
	{ "Ground", "kitchen_floor", "kitchen_floor", glm::vec3(0.0f), 0.0f, WALK_THROUGH },
	{ "Ceiling", "kitchen_ceiling", "kitchen_ceiling", glm::vec3(0.0f), 0.0f, WHOLE_MODEL },
	{ "Wall_North", "wall_long", "kitchen_wall", glm::vec3(0.0f, 0.0f, -9.0f), 0.0f, WHOLE_MODEL },
	{ "Wall_South", "wall_long", "kitchen_wall", glm::vec3(0.0f, 0.0f, 9.0f), 180.0f, WHOLE_MODEL },
	{ "Wall_West", "wall_short", "kitchen_wall", glm::vec3(-12.0f, 0.0f, 0.0f), 90.0f, WHOLE_MODEL },
	{ "Wall_East", "wall_short", "kitchen_wall", glm::vec3(12.0f, 0.0f, 0.0f), -90.0f, WHOLE_MODEL },
	{ "Door", "cabin_door", "camp", glm::vec3(-0.67f, 0.0f, 8.95f), 0.0f, WALK_THROUGH },

	// The north wall
	{ "Fridge", "fridge", "kitchen", glm::vec3(-11.2f, 0.0f, -8.45f), 0.0f, WHOLE_MODEL },
	{ "Counter_1", "counter", "kitchen", glm::vec3(-9.4f, 0.0f, -8.45f), 0.0f, WHOLE_MODEL },
	{ "Counter_2", "counter", "kitchen", glm::vec3(-7.3f, 0.0f, -8.45f), 0.0f, WHOLE_MODEL },
	{ "Stove", "stove", "kitchen", glm::vec3(-5.2f, 0.0f, -8.45f), 0.0f, WHOLE_MODEL },
	{ "Counter_3", "counter", "kitchen", glm::vec3(-3.1f, 0.0f, -8.45f), 0.0f, WHOLE_MODEL },
	{ "Counter_4", "counter", "kitchen", glm::vec3(-1.0f, 0.0f, -8.45f), 0.0f, WHOLE_MODEL },
	{ "Cupboard_1", "cupboard", "kitchen", glm::vec3(6.0f, 0.0f, -8.6f), 0.0f, WHOLE_MODEL },
	{ "Cupboard_2", "cupboard", "kitchen", glm::vec3(7.8f, 0.0f, -8.6f), 0.0f, WHOLE_MODEL },
	{ "Shelf_1", "shelf", "kitchen", glm::vec3(-2.0f, 2.1f, -8.75f), 0.0f, WHOLE_MODEL },
	{ "Shelf_2", "shelf", "kitchen", glm::vec3(-8.4f, 2.1f, -8.75f), 0.0f, WHOLE_MODEL },
	{ "Window_1", "window", "kitchen", glm::vec3(2.6f, 2.6f, -8.95f), 0.0f, WALK_THROUGH },

	// Two rows of counters in the middle, with the big table between them
	{ "Table", "table", "kitchen", glm::vec3(0.0f, 0.0f, -1.5f), 0.0f, WHOLE_MODEL },
	{ "Stool_1", "stool", "kitchen", glm::vec3(-3.0f, 0.0f, -1.5f), 0.0f, WHOLE_MODEL },
	{ "Counter_5", "counter", "kitchen", glm::vec3(-6.5f, 0.0f, -3.1f), 90.0f, WHOLE_MODEL },
	{ "Counter_6", "counter", "kitchen", glm::vec3(-6.5f, 0.0f, -1.0f), 90.0f, WHOLE_MODEL },
	{ "Counter_7", "counter", "kitchen", glm::vec3(-6.5f, 0.0f, 1.1f), 90.0f, WHOLE_MODEL },
	{ "Counter_8", "counter", "kitchen", glm::vec3(6.5f, 0.0f, -2.1f), -90.0f, WHOLE_MODEL },
	{ "Counter_9", "counter", "kitchen", glm::vec3(6.5f, 0.0f, 0.0f), -90.0f, WHOLE_MODEL },
	{ "Counter_10", "counter", "kitchen", glm::vec3(6.5f, 0.0f, 2.1f), -90.0f, WHOLE_MODEL },

	// The other walls
	{ "Blackboard", "blackboard", "blackboard", glm::vec3(-11.9f, 2.2f, 0.0f), 90.0f, WALK_THROUGH },
	{ "Counter_11", "counter", "kitchen", glm::vec3(-11.4f, 0.0f, 5.0f), 90.0f, WHOLE_MODEL },
	{ "Counter_12", "counter", "kitchen", glm::vec3(-11.4f, 0.0f, 7.1f), 90.0f, WHOLE_MODEL },
	{ "Cupboard_3", "cupboard", "kitchen", glm::vec3(11.6f, 0.0f, -5.5f), -90.0f, WHOLE_MODEL },
	{ "Window_2", "window", "kitchen", glm::vec3(11.95f, 2.6f, 0.0f), -90.0f, WALK_THROUGH },
	{ "Shelf_3", "shelf", "kitchen", glm::vec3(11.75f, 1.8f, 5.0f), -90.0f, WHOLE_MODEL },
	{ "Counter_13", "counter", "kitchen", glm::vec3(11.4f, 0.0f, 5.0f), -90.0f, WHOLE_MODEL },
	{ "Sack_1", "sack", "kitchen", glm::vec3(10.9f, 0.0f, 8.2f), 20.0f, WHOLE_MODEL },
	{ "Sack_2", "sack", "kitchen", glm::vec3(9.7f, 0.0f, 8.4f), 70.0f, WHOLE_MODEL },
	{ "Barrel_Pickles", "barrel", "camp", glm::vec3(4.6f, 0.4f, 8.3f), 35.0f, WHOLE_MODEL },
	{ "Stool_2", "stool", "kitchen", glm::vec3(-5.0f, 0.0f, 8.3f), 0.0f, WHOLE_MODEL },
	{ "Chef_Flag", "flag", "flag_red", glm::vec3(-3.6f, 3.2f, 8.6f), 180.0f, WALK_THROUGH },
};

// The ingredients are in different corners of the kitchen
static const glm::vec3 INGREDIENTS[] =
{
	glm::vec3(-11.2f, 1.4f, 7.1f),		// tomato, on the counter in the south-west
	glm::vec3(6.5f, 1.4f, 2.1f),		// cheese, on the eastern row
	glm::vec3(-9.4f, 1.4f, -8.3f),		// fish, beside the fridge
	glm::vec3(10.6f, 0.8f, -8.0f),		// egg, on the floor of the north-east corner
	glm::vec3(-6.5f, 1.4f, -3.1f)		// carrot, on the western row
};

static const glm::vec3 LAMPS[] = { glm::vec3(-7.0f, 3.8f, 3.5f), glm::vec3(7.0f, 3.8f, 3.5f), glm::vec3(4.0f, 3.8f, -5.5f), glm::vec3(0.0f, 3.8f, -1.5f) };

static void addStoveFire()
{
	Node* stove = environment->find("Stove");
	addObject(stove, "Pot", "pot", "kitchen", glm::vec3(0.45f, 1.05f, 0.1f), 0.0f, WHOLE_MODEL);

	for (float x : { -0.6f, -0.35f })
	{
		Node* flame = addObject(stove, "Flame", "flame", "", glm::vec3(x, 1.0f, 0.1f));
		flame->shader = flameShader.get();
		flame->scale = glm::vec3(0.6f);
	}

	pointLights.push_back({ stove->position + glm::vec3(-0.5f, 1.6f, 0.6f), glm::vec3(1.5f, 0.75f, 0.3f), true });
}

static void addLamps()
{
	for (const glm::vec3& place : LAMPS)
	{
		Node* lamp = addObject(environment, "Lamp", "lamp", "kitchen", place, 0.0f, WHOLE_MODEL);
		Node* bulb = addObject(lamp, "Bulb", "sphere", "", glm::vec3(0.0f, 0.02f, 0.0f));
		bulb->shader = lightShader.get();
		bulb->scale = glm::vec3(0.007f);
		bulb->color = glm::vec3(1.0f, 0.95f, 0.75f);
		pointLights.push_back({ place - glm::vec3(0.0f, 0.3f, 0.0f), glm::vec3(0.75f, 0.68f, 0.52f), false });
	}

	// The lamp above the table is also a spotlight
	spotPosition = LAMPS[3];
	spotDirection = glm::vec3(0.0f, -1.0f, 0.0f);
	spotColor = glm::vec3(1.6f, 1.5f, 1.2f);
}

void buildKitchen()
{
	for (const Furniture& f : FURNITURE)
		addObject(environment, f.name, f.file, f.textures, f.position, f.turn, f.solid);
	environment->find("Chef_Flag")->shader = flagShader.get();

	addStoveFire();
	addLamps();

	// No sun in here: a weak light from the ceiling
	lightPos = glm::vec3(0.0f, 4.8f, 4.0f);
	lightColor = glm::vec3(0.22f, 0.21f, 0.20f);
	ambientColor = glm::vec3(0.42f, 0.40f, 0.38f);
	skyColor = glm::vec3(0.10f, 0.08f, 0.07f);
	isNight = false;

	for (int i = 0; i < 5; i++)
	{
		const Item& item = ITEMS[TOMATO + i];
		Node* ingredient = addObject(items, item.name, item.file, item.textures, INGREDIENTS[i]);
		ingredient->shader = itemShader.get();
		ingredient->scale = glm::vec3(1.4f);
	}

	addPickup("heart", glm::vec3(10.5f, 1.0f, 2.0f));
	for (float x : { -9.0f, -2.0f, 3.0f, 9.0f })
		addPickup("marshmallow", glm::vec3(x, 0.8f, x < 0.0f ? 4.0f : -6.0f));

	updateKitchen();
}

// The lamps swing a little
void updateKitchen()
{
	for (std::unique_ptr<Node>& object : environment->children)
		if (object->name == "Lamp")
			object->rotation.z = 5.0f * (float)std::sin(1.4 * gameTime + object->position.x);
}
