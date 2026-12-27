#pragma once

#include <vector>

// Everything that can be carried, in the order of the table ITEMS
enum ItemType { RED_FLAG, BLUE_FLAG, GOLDEN_FLAG, KEY, TOMATO, CHEESE, FISH, EGG, CARROT,
	BREAD, MUSHROOM, PUMPKIN, MILK, CHILI, NO_ITEM };
const int FIRST_INGREDIENT = TOMATO;
const int LAST_INGREDIENT = CHILI;
const int INGREDIENT_COUNT = LAST_INGREDIENT - FIRST_INGREDIENT + 1;

struct Item
{
	const char* name;			// also the name of its node in the scene
	const char* file;
	const char* textures;
	float length;				// of the model, so that every item gets the same size in the inventory
	const char* description;
};

extern const Item ITEMS[];

extern std::vector<int> inventory;		// what the player has, in the order in which it was found
extern int heldItem;					// what the player has in the hand

bool hasItem(int item);
void addItem(int item);
void removeItem(int item);
void holdItem(int item);

// A square on the screen (pixels, from the top left corner) in which an item is shown as a 3D model
struct ItemView
{
	int item;
	float x, y, size;
};

void drawItems(const std::vector<ItemView>& views);
