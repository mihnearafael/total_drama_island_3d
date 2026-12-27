#include "inventory.hpp"

#include <algorithm>

#include "../Globals/globals.hpp"
#include "../Player/player.hpp"
#include "../Scene/resources.hpp"

const Item ITEMS[] =
{
	{ "Red flag", "flag", "flag_red", 1.5f, "The flag of the Killer Bass, from Barrel Alley. A trophy, it proves that you were there." },
	{ "Blue flag", "flag", "flag_blue", 1.5f, "The flag of the Screaming Gophers, from the lagoon. Still a little wet." },
	{ "Golden flag", "flag", "flag_gold", 1.5f, "Chris's own flag, from the top of the mountain. Do not lose it." },
	{ "Key", "key", "camp", 0.9f, "The key to Chef's cabin. Use it at the door of the cabin." },
	{ "Tomato", "tomato", "kitchen", 0.5f, "A ripe tomato. Use it at the big table." },
	{ "Cheese", "cheese", "kitchen", 0.6f, "Cheese with holes. Something has already tasted it. Use it at the big table." },
	{ "Fish", "fish", "kitchen", 0.9f, "Caught in the lagoon this morning. Or last week. Use it at the big table." },
	{ "Egg", "egg", "kitchen", 0.45f, "A fresh egg. Do not drop it. Use it at the big table." },
	{ "Carrot", "carrot", "kitchen", 0.8f, "The only healthy thing in this house. Use it at the big table." },
	{ "Bread", "bread", "kitchen", 0.75f, "Baked last summer. You could build a cabin with it. Use it at the big table." },
	{ "Mushroom", "mushroom", "kitchen", 0.6f, "Red with white dots. Chef says that it is safe. Probably. Use it at the big table." },
	{ "Pumpkin", "pumpkin", "kitchen", 0.65f, "Heavier than it looks. Use it at the big table." },
	{ "Milk", "milk", "kitchen", 0.7f, "Ice cold, straight from the freezer. Use it at the big table." },
	{ "Chili", "chili", "kitchen", 0.85f, "Hotter than the boiler room. Use it at the big table." }
};

std::vector<int> inventory;
int heldItem = NO_ITEM;

bool hasItem(int item)
{
	return std::find(inventory.begin(), inventory.end(), item) != inventory.end();
}

// A new item also goes into the hand
void addItem(int item)
{
	inventory.push_back(item);
	holdItem(item);
}

void removeItem(int item)
{
	inventory.erase(std::remove(inventory.begin(), inventory.end(), item), inventory.end());

	if (heldItem == item)
		holdItem(NO_ITEM);
}

static Shader* getItemShader(int item)
{
	return item <= GOLDEN_FLAG ? flagShader.get() : simpleShader.get();
}

// The held item is a child of the right arm in the scene graph, so it follows every move of the player
void holdItem(int item)
{
	heldItem = item;

	Node* hand = player.node->find("HeldItem");
	hand->visible = item != NO_ITEM;
	if (item == NO_ITEM)
		return;

	bool isFlag = item <= GOLDEN_FLAG;
	hand->model = getModel(ITEMS[item].file, ITEMS[item].textures);
	hand->shader = getItemShader(item);
	hand->scale = glm::vec3(isFlag ? 0.6f : 1.0f);
	hand->find("Stick")->visible = isFlag;
}

// Draws one item in the middle of its own small viewport, with its own camera and light
static void drawItem(const ItemView& view)
{
	const Item& item = ITEMS[view.item];
	Model* itemModel = getModel(item.file, item.textures);
	if (itemModel->mesh == nullptr)
		return;

	// OpenGL counts the pixels from the bottom of the window
	int size = (int)view.size;
	int x = (int)view.x;
	int y = window.getHeight() - (int)view.y - size;
	glViewport(x, y, size, size);
	glScissor(x, y, size, size);
	glClear(GL_DEPTH_BUFFER_BIT);

	glm::vec3 eye(0.0f, 0.5f, 2.0f);
	glm::mat4 model = glm::rotate(glm::mat4(1.0f), 60.0f * (float)glfwGetTime(), glm::vec3(0.0f, 1.0f, 0.0f));
	model = glm::scale(model, glm::vec3(1.0f / item.length));
	if (view.item <= GOLDEN_FLAG)
		model = glm::translate(model, glm::vec3(-0.75f, 0.0f, 0.0f));		// a flag starts at its pole
	glm::mat4 MVP = glm::perspective(35.0f, 1.0f, 0.1f, 10.0f) * glm::lookAt(eye, glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f)) * model;

	Shader* shader = getItemShader(view.item);
	int id = shader->getId();
	shader->use();
	glUniformMatrix4fv(glGetUniformLocation(id, "MVP"), 1, GL_FALSE, glm::value_ptr(MVP));
	glUniformMatrix4fv(glGetUniformLocation(id, "model"), 1, GL_FALSE, glm::value_ptr(model));
	glUniform3f(glGetUniformLocation(id, "color"), 1.0f, 1.0f, 1.0f);
	glUniform3fv(glGetUniformLocation(id, "viewPos"), 1, glm::value_ptr(eye));
	glUniform3f(glGetUniformLocation(id, "playerPos"), 0.0f, -100.0f, 0.0f);
	glUniform3f(glGetUniformLocation(id, "lightPos"), 3.0f, 4.0f, 5.0f);
	glUniform3f(glGetUniformLocation(id, "lightColor"), 0.7f, 0.7f, 0.7f);
	glUniform3f(glGetUniformLocation(id, "ambientColor"), 0.5f, 0.5f, 0.5f);
	glUniform3f(glGetUniformLocation(id, "spotColor"), 0.0f, 0.0f, 0.0f);
	glUniform1i(glGetUniformLocation(id, "pointCount"), 0);
	itemModel->mesh->draw(*shader);
}

void drawItems(const std::vector<ItemView>& views)
{
	glEnable(GL_SCISSOR_TEST);		// only the depth of the small square is cleared
	for (const ItemView& view : views)
		drawItem(view);
	glDisable(GL_SCISSOR_TEST);

	glViewport(0, 0, window.getWidth(), window.getHeight());
}
