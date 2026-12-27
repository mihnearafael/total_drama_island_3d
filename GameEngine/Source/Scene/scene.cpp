#include "scene.hpp"

#include "../Game/game.hpp"
#include "../Player/player.hpp"
#include "lights.hpp"

std::unique_ptr<Node> scene;
Node* environment = nullptr;
Node* enemies = nullptr;
Node* items = nullptr;
Node* water = nullptr;

int renderedObjects = 0;

// Starts an empty scene. The water is the last branch because it is transparent: it must be drawn over the rest
void createScene()
{
	scene = std::make_unique<Node>();
	scene->name = "Scene";
	environment = scene->addChild("Environment");
	scene->addChild("Player");
	enemies = scene->addChild("Enemies");
	items = scene->addChild("Items");
	water = scene->addChild("Water");
}

// Frees the old scene and everything it has read from the disk
void deleteScene()
{
	scene.reset();
	environment = enemies = items = water = nullptr;
	pointLights.clear();
	spotColor = glm::vec3(0.0f);
	deleteModels();
}

Node* addObject(Node* parent, const std::string& name, const std::string& file, const std::string& textures,
	glm::vec3 position, float turn, Solid solid)
{
	Node* node = parent->addChild(name);
	node->model = getModel(file, textures);
	node->shader = simpleShader.get();
	node->position = position;
	node->rotation.y = turn;
	node->solid = solid;
	return node;
}

// Draws an object and then its children, which get the matrix of their parent
static void drawNode(Node& node, const glm::mat4& parentMatrix, const glm::mat4& viewProjection)
{
	if (!node.visible)
		return;

	glm::mat4 model = parentMatrix * node.getLocalMatrix();

	if (node.model != nullptr && node.model->mesh != nullptr)
	{
		glm::mat4 MVP = viewProjection * model;
		int id = node.shader->getId();

		node.shader->use();
		glUniformMatrix4fv(glGetUniformLocation(id, "MVP"), 1, GL_FALSE, glm::value_ptr(MVP));
		glUniformMatrix4fv(glGetUniformLocation(id, "model"), 1, GL_FALSE, glm::value_ptr(model));
		glUniform3fv(glGetUniformLocation(id, "color"), 1, glm::value_ptr(node.color));
		node.model->mesh->draw(*node.shader);
		renderedObjects++;
	}

	for (std::unique_ptr<Node>& child : node.children)
		drawNode(*child, model, viewProjection);
}

// Lab 6: perspective projection and a camera that looks along viewDirection
glm::mat4 getViewProjection()
{
	glm::mat4 projection = glm::perspective(60.0f, (float)window.getWidth() / window.getHeight(), 0.1f, 600.0f);
	glm::mat4 view = glm::lookAt(camera.position, camera.position + camera.viewDirection, camera.up);
	return projection * view;
}

void drawScene()
{
	renderedObjects = 0;

	// The values that are the same for every object
	for (Shader* shader : { simpleShader.get(), lightShader.get(), itemShader.get(), flameShader.get(),
		flagShader.get(), mountainShader.get(), waterShader.get() })
	{
		shader->use();
		glUniform1f(glGetUniformLocation(shader->getId(), "time"), (float)gameTime);
		glUniform3fv(glGetUniformLocation(shader->getId(), "viewPos"), 1, glm::value_ptr(camera.position));
		glUniform3fv(glGetUniformLocation(shader->getId(), "playerPos"), 1, glm::value_ptr(player.node->position));
		sendLights(*shader);
	}

	drawNode(*scene, glm::mat4(1.0f), getViewProjection());
}
