#include "kitchen.hpp"

#include <cmath>

#include "../Game/game.hpp"
#include "../Items/inventory.hpp"
#include "../Items/pickups.hpp"
#include "lights.hpp"
#include "scene.hpp"

static const float PIECE = 3.0f;		// the walls are made of pieces of 3 m
static const float DEPTH = 18.0f;		// of every room, along Oz

struct Room
{
	const char* name;					// its textures are wall_name, floor_name and sign_name
	float x, z;							// the middle of the room
	float width;						// along Ox
};

// Chef's house is bigger on the inside. South is where the player comes in
static const Room ROOMS[] =
{
	{ "freezer", -25.5f, -18.0f, 27.0f }, { "boiler", 0.0f, -18.0f, 24.0f }, { "butchery", 25.5f, -18.0f, 27.0f },
	{ "mess", -25.5f, 0.0f, 27.0f }, { "kitchen", 0.0f, 0.0f, 24.0f }, { "pantry", 25.5f, 0.0f, 27.0f }
};

// Between two rooms. A sign that looks in the direction of turn names the room behind the wall, another one names this room
struct Doorway
{
	float x, z;
	float turn;
	const char* roomBehind;
	const char* thisRoom;
};

static const Doorway DOORWAYS[] =
{
	{ -34.5f, -9.0f, 0.0f, "freezer", "mess" }, { 1.5f, -9.0f, 0.0f, "boiler", "kitchen" }, { 34.5f, -9.0f, 0.0f, "butchery", "pantry" },
	{ -12.0f, -4.5f, 90.0f, "mess", "kitchen" }, { 12.0f, -4.5f, 90.0f, "kitchen", "pantry" },
	{ -12.0f, -22.5f, 90.0f, "freezer", "boiler" }, { 12.0f, -22.5f, 90.0f, "boiler", "butchery" }
};

// One piece of furniture
struct Furniture
{
	const char* name;
	const char* file;
	const char* textures;
	glm::vec3 position;
	float turn;			// degrees around Oy
};

static const Furniture FURNITURE[] =
{
	// The kitchen, north wall
	{ "Fridge", "fridge", "kitchen", glm::vec3(-11.1f, 0.0f, -8.35f), 0.0f },
	{ "Counter_1", "counter", "kitchen", glm::vec3(-9.4f, 0.0f, -8.35f), 0.0f },
	{ "Counter_2", "counter", "kitchen", glm::vec3(-7.3f, 0.0f, -8.35f), 0.0f },
	{ "Stove", "stove", "kitchen", glm::vec3(-5.2f, 0.0f, -8.35f), 0.0f },
	{ "Counter_3", "counter", "kitchen", glm::vec3(-3.1f, 0.0f, -8.35f), 0.0f },
	{ "Counter_4", "counter", "kitchen", glm::vec3(-1.0f, 0.0f, -8.35f), 0.0f },
	{ "Cupboard_1", "cupboard", "kitchen", glm::vec3(6.0f, 0.0f, -8.45f), 0.0f },
	{ "Cupboard_2", "cupboard", "kitchen", glm::vec3(7.8f, 0.0f, -8.45f), 0.0f },
	{ "Shelf_1", "shelf", "kitchen", glm::vec3(-2.0f, 2.1f, -8.65f), 0.0f },
	{ "Shelf_2", "shelf", "kitchen", glm::vec3(-8.4f, 2.1f, -8.65f), 0.0f },

	// Two rows of counters in the middle, with the big table between them
	{ "Table", "table", "kitchen", glm::vec3(0.0f, 0.0f, -1.5f), 0.0f },
	{ "Counter_5", "counter", "kitchen", glm::vec3(-6.5f, 0.0f, -3.1f), 90.0f },
	{ "Counter_6", "counter", "kitchen", glm::vec3(-6.5f, 0.0f, -1.0f), 90.0f },
	{ "Counter_7", "counter", "kitchen", glm::vec3(-6.5f, 0.0f, 1.1f), 90.0f },
	{ "Counter_8", "counter", "kitchen", glm::vec3(6.5f, 0.0f, -2.1f), -90.0f },
	{ "Counter_9", "counter", "kitchen", glm::vec3(6.5f, 0.0f, 0.0f), -90.0f },
	{ "Counter_10", "counter", "kitchen", glm::vec3(6.5f, 0.0f, 2.1f), -90.0f },

	// The other walls of the kitchen
	{ "Door", "cabin_door", "camp", glm::vec3(-0.67f, 0.0f, 8.8f), 0.0f },
	{ "Blackboard", "blackboard", "blackboard", glm::vec3(-11.8f, 2.2f, 0.0f), 90.0f },
	{ "Counter_11", "counter", "kitchen", glm::vec3(-11.3f, 0.0f, 5.0f), 90.0f },
	{ "Counter_12", "counter", "kitchen", glm::vec3(-11.3f, 0.0f, 7.1f), 90.0f },
	{ "Cupboard_3", "cupboard", "kitchen", glm::vec3(11.45f, 0.0f, -1.2f), -90.0f },
	{ "Shelf_3", "shelf", "kitchen", glm::vec3(11.65f, 1.8f, 5.0f), -90.0f },
	{ "Counter_13", "counter", "kitchen", glm::vec3(11.3f, 0.0f, 5.0f), -90.0f },
	{ "Sack_1", "sack", "kitchen", glm::vec3(10.9f, 0.0f, 8.0f), 20.0f },
	{ "Sack_2", "sack", "kitchen", glm::vec3(9.7f, 0.0f, 8.2f), 70.0f },
	{ "Barrel_Pickles", "barrel", "camp", glm::vec3(4.6f, 0.4f, 8.2f), 35.0f },
	{ "Stool", "stool", "kitchen", glm::vec3(-5.0f, 0.0f, 8.2f), 0.0f },
	{ "Chef_Flag", "flag", "flag_red", glm::vec3(-3.6f, 3.2f, 8.5f), 180.0f },
	{ "Window_1", "window", "kitchen", glm::vec3(6.0f, 2.7f, 8.8f), 180.0f },

	// The mess hall. In every other room a high row in the middle makes two lanes
	{ "Plates_1", "plate_rack", "kitchen", glm::vec3(-30.0f, 0.0f, 0.0f), 0.0f },
	{ "Plates_2", "plate_rack", "kitchen", glm::vec3(-24.0f, 0.0f, 0.0f), 0.0f },
	{ "Plates_3", "plate_rack", "kitchen", glm::vec3(-18.0f, 0.0f, 0.0f), 0.0f },
	{ "Mess_Table_1", "mess_table", "kitchen", glm::vec3(-24.0f, 0.0f, 6.0f), 0.0f },
	{ "Mess_Table_2", "mess_table", "kitchen", glm::vec3(-37.2f, 0.0f, 0.5f), 90.0f },
	{ "Mess_Counter", "counter", "kitchen", glm::vec3(-38.3f, 0.0f, 7.0f), 90.0f },
	{ "Mess_Crates_1", "crates", "kitchen", glm::vec3(-19.0f, 0.0f, 1.6f), 90.0f },
	{ "Mess_Crates_2", "crates", "kitchen", glm::vec3(-29.0f, 0.0f, 1.6f), 90.0f },
	{ "Mess_Window_1", "window", "kitchen", glm::vec3(-22.0f, 2.7f, 8.8f), 180.0f },
	{ "Mess_Window_2", "window", "kitchen", glm::vec3(-33.0f, 2.7f, 8.8f), 180.0f },
	{ "Mess_Flag_1", "flag", "flag_red", glm::vec3(-14.0f, 3.4f, 8.7f), 180.0f },
	{ "Mess_Flag_2", "flag", "flag_blue", glm::vec3(-36.0f, 3.4f, 8.7f), 180.0f },
	{ "Mess_Stool", "stool", "kitchen", glm::vec3(-13.0f, 0.0f, 8.0f), 0.0f },

	// The pantry
	{ "Rack_1", "rack", "kitchen", glm::vec3(18.0f, 0.0f, 0.0f), 0.0f },
	{ "Rack_2", "rack", "kitchen", glm::vec3(24.0f, 0.0f, 0.0f), 180.0f },
	{ "Rack_3", "rack", "kitchen", glm::vec3(30.0f, 0.0f, 0.0f), 0.0f },
	{ "Pantry_Crates_1", "crates", "kitchen", glm::vec3(19.0f, 0.0f, 1.6f), 90.0f },
	{ "Pantry_Crates_2", "crates", "kitchen", glm::vec3(29.0f, 0.0f, 1.6f), 90.0f },
	{ "Pantry_Crates_3", "crates", "kitchen", glm::vec3(24.0f, 0.0f, 8.0f), 0.0f },
	{ "Pantry_Crates_4", "crates", "kitchen", glm::vec3(38.0f, 0.0f, 0.0f), 90.0f },
	{ "Pantry_Sack_1", "sack", "kitchen", glm::vec3(38.0f, 0.0f, 3.0f), 40.0f },
	{ "Pantry_Sack_2", "sack", "kitchen", glm::vec3(37.8f, 0.0f, -3.4f), 100.0f },
	{ "Pantry_Sack_3", "sack", "kitchen", glm::vec3(13.0f, 0.0f, 8.0f), 0.0f },
	{ "Pantry_Barrel_1", "barrel", "camp", glm::vec3(13.2f, 0.4f, 1.0f), 20.0f },
	{ "Pantry_Barrel_2", "barrel", "camp", glm::vec3(13.0f, 0.4f, 2.4f), 70.0f },

	// The freezer
	{ "Ice_1", "ice_wall", "ice", glm::vec3(-31.5f, 0.0f, -18.0f), 0.0f },
	{ "Ice_2", "ice_wall", "ice", glm::vec3(-25.5f, 0.0f, -18.0f), 0.0f },
	{ "Ice_3", "ice_wall", "ice", glm::vec3(-19.5f, 0.0f, -18.0f), 0.0f },
	{ "Ice_Blocks_1", "ice_blocks", "ice", glm::vec3(-31.0f, 0.0f, -19.8f), 90.0f },
	{ "Ice_Blocks_2", "ice_blocks", "ice", glm::vec3(-18.0f, 0.0f, -19.8f), 90.0f },
	{ "Ice_Blocks_3", "ice_blocks", "ice", glm::vec3(-37.6f, 0.0f, -11.0f), 40.0f },
	{ "Ice_Shelf_1", "ice_shelf", "ice", glm::vec3(-38.2f, 0.0f, -17.0f), 90.0f },
	{ "Ice_Shelf_2", "ice_shelf", "ice", glm::vec3(-12.8f, 0.0f, -16.5f), -90.0f },
	{ "Ice_Blocks_4", "ice_blocks", "ice", glm::vec3(-13.4f, 0.0f, -26.0f), 10.0f },

	// The boiler room
	{ "Boiler_1", "boiler", "kitchen", glm::vec3(-3.0f, 0.0f, -18.0f), 0.0f },
	{ "Boiler_2", "boiler", "kitchen", glm::vec3(3.0f, 0.0f, -18.0f), 0.0f },
	{ "Furnace_1", "furnace", "kitchen", glm::vec3(-9.5f, 0.0f, -26.2f), 0.0f },
	{ "Furnace_2", "furnace", "kitchen", glm::vec3(9.5f, 0.0f, -26.2f), 0.0f },
	{ "Furnace_3", "furnace", "kitchen", glm::vec3(-11.2f, 0.0f, -14.0f), 90.0f },

	// The butchery
	{ "Meat_1", "meat_rack", "kitchen", glm::vec3(19.5f, 0.0f, -18.0f), 0.0f },
	{ "Meat_2", "meat_rack", "kitchen", glm::vec3(25.5f, 0.0f, -18.0f), 0.0f },
	{ "Meat_3", "meat_rack", "kitchen", glm::vec3(31.5f, 0.0f, -18.0f), 0.0f },
	{ "Butcher_Block_1", "butcher_block", "kitchen", glm::vec3(37.6f, 0.0f, -25.4f), 0.0f },
	{ "Butcher_Block_2", "butcher_block", "kitchen", glm::vec3(37.6f, 0.0f, -18.0f), 90.0f },
	{ "Butcher_Block_3", "butcher_block", "kitchen", glm::vec3(13.4f, 0.0f, -17.0f), 40.0f },
	{ "Ham_1", "ham", "kitchen", glm::vec3(36.5f, 3.8f, -21.5f), 0.0f },
	{ "Ham_2", "ham", "kitchen", glm::vec3(35.6f, 3.8f, -14.5f), 0.0f },
	{ "Ham_3", "ham", "kitchen", glm::vec3(14.4f, 3.8f, -20.0f), 0.0f }
};

// Where the ingredients are, in the order of the table ITEMS
static const glm::vec3 INGREDIENTS[] =
{
	glm::vec3(-6.5f, 1.4f, 1.1f),		// tomato, on the middle counter of the kitchen
	glm::vec3(14.0f, 0.8f, -11.0f),		// cheese, in the south-west corner of the butchery
	glm::vec3(-14.0f, 0.8f, -11.0f),	// fish, in the south-east corner of the freezer
	glm::vec3(10.5f, 0.8f, -10.5f),		// egg, in the warmest corner of the boiler room
	glm::vec3(24.0f, 2.3f, 7.8f),		// carrot, on the crates of the pantry
	glm::vec3(-24.0f, 1.4f, 5.6f),		// bread, on a table of the mess hall
	glm::vec3(-38.1f, 1.4f, 7.0f),		// mushroom, on the counter of the mess hall
	glm::vec3(37.0f, 0.8f, 7.0f),		// pumpkin, in the last corner of the pantry
	glm::vec3(-37.0f, 0.8f, -25.0f),	// milk, in the coldest corner of the freezer
	glm::vec3(-2.8f, 0.8f, -25.6f)		// chili, between the fires of the boiler room
};

// The lamps give every room its own color
struct Lamp
{
	float x, z;
	glm::vec3 color;
};

static const Lamp LAMPS[] =
{
	{ 0.0f, -1.5f, glm::vec3(0.75f, 0.68f, 0.52f) }, { -7.0f, 3.5f, glm::vec3(0.75f, 0.68f, 0.52f) }, { 7.0f, 3.5f, glm::vec3(0.75f, 0.68f, 0.52f) }, { 4.0f, -5.5f, glm::vec3(0.75f, 0.68f, 0.52f) },
	{ -16.0f, -4.5f, glm::vec3(0.95f, 0.65f, 0.40f) }, { -32.0f, -4.5f, glm::vec3(0.95f, 0.65f, 0.40f) }, { -24.0f, 4.5f, glm::vec3(0.95f, 0.65f, 0.40f) }, { -36.0f, 4.5f, glm::vec3(0.95f, 0.65f, 0.40f) },
	{ 15.0f, -4.5f, glm::vec3(0.80f, 0.75f, 0.45f) }, { 33.0f, -4.5f, glm::vec3(0.80f, 0.75f, 0.45f) }, { 24.0f, 4.5f, glm::vec3(0.80f, 0.75f, 0.45f) }, { 36.0f, 4.5f, glm::vec3(0.80f, 0.75f, 0.45f) },
	{ -35.0f, -13.5f, glm::vec3(0.40f, 0.70f, 1.10f) }, { -23.0f, -13.5f, glm::vec3(0.40f, 0.70f, 1.10f) }, { -35.0f, -22.5f, glm::vec3(0.40f, 0.70f, 1.10f) }, { -21.0f, -22.5f, glm::vec3(0.40f, 0.70f, 1.10f) },
	{ 1.5f, -12.5f, glm::vec3(1.30f, 0.55f, 0.25f) }, { -9.0f, -21.0f, glm::vec3(1.30f, 0.55f, 0.25f) }, { 9.0f, -21.0f, glm::vec3(1.30f, 0.55f, 0.25f) },
	{ 35.0f, -13.5f, glm::vec3(1.00f, 0.62f, 0.60f) }, { 24.0f, -13.5f, glm::vec3(1.00f, 0.62f, 0.60f) }, { 35.0f, -23.0f, glm::vec3(1.00f, 0.62f, 0.60f) }, { 20.5f, -22.5f, glm::vec3(1.00f, 0.62f, 0.60f) }
};
static const float LAMP_HEIGHT = 3.8f;

// Things to pick up: x, z
static const glm::vec2 HEARTS[] = { glm::vec2(10.5f, 2.0f), glm::vec2(-35.0f, 4.0f), glm::vec2(34.5f, 3.0f), glm::vec2(-36.0f, -21.0f), glm::vec2(35.0f, -20.0f) };
static const glm::vec2 MARSHMALLOWS[] =
{
	glm::vec2(-9.0f, 4.0f), glm::vec2(9.0f, -6.0f), glm::vec2(-22.0f, -4.5f), glm::vec2(-13.5f, 5.0f), glm::vec2(22.5f, -4.5f),
	glm::vec2(24.0f, 4.0f), glm::vec2(-23.0f, -13.5f), glm::vec2(-28.0f, -22.5f), glm::vec2(-9.0f, -12.0f), glm::vec2(2.8f, -25.5f), glm::vec2(24.0f, -13.5f), glm::vec2(20.0f, -22.5f)
};

static bool isDoorway(glm::vec3 place)
{
	for (const Doorway& doorway : DOORWAYS)
		if (glm::distance(place, glm::vec3(doorway.x, 0.0f, doorway.z)) < 0.5f)
			return true;

	return false;
}

// One side of a room: pieces from a corner in the direction of way, which look into the room
static void addWall(const Room& room, glm::vec3 corner, glm::vec3 way, float length, float turn)
{
	for (float along = PIECE / 2.0f; along < length; along += PIECE)
	{
		glm::vec3 place = corner + way * along;
		addObject(environment, "Wall", isDoorway(place) ? "wall_door" : "wall_piece", std::string("wall_") + room.name, place, turn, SOLID);
	}
}

static void addRoom(const Room& room)
{
	glm::vec3 middle(room.x, 0.0f, room.z);
	glm::vec3 corner(room.width / 2.0f, 0.0f, DEPTH / 2.0f);
	glm::vec3 x(1.0f, 0.0f, 0.0f);
	glm::vec3 z(0.0f, 0.0f, 1.0f);

	std::string size = std::to_string((int)room.width);
	addObject(environment, "Ground", "floor_" + size, std::string("floor_") + room.name, middle);
	addObject(environment, "Ceiling", "ceiling_" + size, "ceiling", middle, 0.0f, SOLID);

	addWall(room, middle - corner, x, room.width, 0.0f);		// north
	addWall(room, middle + corner, -x, room.width, 180.0f);		// south
	addWall(room, middle - corner, z, DEPTH, 90.0f);			// west
	addWall(room, middle + corner, -z, DEPTH, -90.0f);			// east
}

// One sign on each side of the wall. The sine and the cosine of the angle give the direction in which a sign looks
static void addSigns(const Doorway& doorway)
{
	float angle = glm::radians(doorway.turn);
	glm::vec3 front = glm::vec3(std::sin(angle), 0.0f, std::cos(angle)) * 0.22f;
	glm::vec3 place(doorway.x, 3.6f, doorway.z);
	addObject(environment, "Sign", "room_sign", std::string("sign_") + doorway.roomBehind, place + front, doorway.turn);
	addObject(environment, "Sign", "room_sign", std::string("sign_") + doorway.thisRoom, place - front, doorway.turn + 180.0f);
}

static void addStoveFire()
{
	Node* stove = environment->find("Stove");
	addObject(stove, "Pot", "pot", "kitchen", glm::vec3(0.45f, 1.05f, 0.1f), 0.0f, SOLID);

	for (float x : { -0.6f, -0.35f })
	{
		Node* flame = addObject(stove, "Flame", "flame", "fire", glm::vec3(x, 1.0f, 0.1f));
		flame->shader = flameShader.get();
		flame->scale = glm::vec3(0.6f);
	}

	pointLights.push_back({ stove->position + glm::vec3(-0.5f, 1.6f, 0.6f), glm::vec3(1.5f, 0.75f, 0.3f), true });
}

static void addLamps()
{
	for (const Lamp& l : LAMPS)
	{
		glm::vec3 place(l.x, LAMP_HEIGHT, l.z);
		Node* lamp = addObject(environment, "Lamp", "lamp", "kitchen", place, 0.0f, MOVING);
		Node* bulb = addObject(lamp, "Bulb", "sphere", "", glm::vec3(0.0f, 0.02f, 0.0f));
		bulb->shader = lightShader.get();
		bulb->scale = glm::vec3(0.007f);		// the sphere of the engine has a radius of 20
		bulb->color = glm::vec3(0.4f) + 0.6f * l.color;
		pointLights.push_back({ place - glm::vec3(0.0f, 0.3f, 0.0f), l.color, false });
	}

	// The first lamp, above the table, is also a spotlight
	spotPosition = glm::vec3(LAMPS[0].x, LAMP_HEIGHT, LAMPS[0].z);
	spotDirection = glm::vec3(0.0f, -1.0f, 0.0f);
	spotColor = glm::vec3(1.6f, 1.5f, 1.2f);
}

void buildKitchen()
{
	for (const Room& room : ROOMS)
		addRoom(room);
	for (const Doorway& doorway : DOORWAYS)
		addSigns(doorway);

	for (const Furniture& f : FURNITURE)
	{
		Node* object = addObject(environment, f.name, f.file, f.textures, f.position, f.turn, SOLID);
		if (std::string(f.file) == "flag")
		{
			object->shader = flagShader.get();
			object->solid = WALK_THROUGH;		// nobody bumps into a cloth
		}
	}

	addStoveFire();
	addLamps();

	// No sun in here: a weak light from the ceiling
	lightPos = glm::vec3(0.0f, 4.8f, 4.0f);
	lightColor = glm::vec3(0.22f, 0.21f, 0.20f);
	ambientColor = glm::vec3(0.42f, 0.40f, 0.38f);
	skyColor = glm::vec3(0.10f, 0.08f, 0.07f);
	isNight = false;
	fireStrength = 1.0f;

	for (int i = FIRST_INGREDIENT; i <= LAST_INGREDIENT; i++)
	{
		Node* ingredient = addObject(items, ITEMS[i].name, ITEMS[i].file, ITEMS[i].textures, INGREDIENTS[i - FIRST_INGREDIENT]);
		ingredient->shader = itemShader.get();
		ingredient->scale = glm::vec3(1.4f);
	}

	for (const glm::vec2& place : HEARTS)
		addPickup("heart", glm::vec3(place.x, 1.0f, place.y));
	for (const glm::vec2& place : MARSHMALLOWS)
		addPickup("marshmallow", glm::vec3(place.x, 0.8f, place.y));

	updateKitchen();
}

// The lamps swing a little
void updateKitchen()
{
	for (std::unique_ptr<Node>& object : environment->children)
		if (object->name == "Lamp")
			object->rotation.z = 5.0f * (float)std::sin(1.4 * gameTime + object->position.x);
}
