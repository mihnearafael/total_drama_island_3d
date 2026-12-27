#include "scene.hpp"

#include <algorithm>
#include <cmath>

#include "../Game/game.hpp"
#include "../Player/player.hpp"
#include "lights.hpp"

std::unique_ptr<Node> scene;
Node* environment = nullptr;
Node* enemies = nullptr;
Node* items = nullptr;
Node* water = nullptr;

int renderedObjects = 0;

static const float FOG_END = 420.0f;		// the same number is in the fragment shaders
static const float VIEW_ANGLE = 60.0f;		// degrees from the lower to the upper edge of the picture
static const float SMALLEST = 300.0f;		// an object that is this many times farther away than its radius is only a pixel or two
static float viewAngle = 0.0f;				// radians from the middle of the picture to its corners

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

// Can the camera see an object, or is it beside the picture, hidden by the fog or too small? The model is somewhere in a ball around its origin
static bool isInView(const Node& node, const glm::mat4& matrix)
{
	float size = std::max({ glm::length(matrix[0]), glm::length(matrix[1]), glm::length(matrix[2]) });
	float radius = node.model->radius * size;
	glm::vec3 way = glm::vec3(matrix[3]) - camera.position;
	float distance = glm::length(way);
	if (distance > FOG_END + radius || distance > SMALLEST * radius)
		return false;

	// A trap that the player has passed would hide the whole picture when it is right in front of the camera
	if (node.name == "Part" && distance + 2.0f < glm::distance(camera.position, player.node->position))
		return false;

	// The picture fits in a cone. The dot product is how far the object is in the direction of the camera, Pythagoras gives how far it is beside it
	float ahead = glm::dot(way, camera.viewDirection);
	float beside = std::sqrt(std::max(0.0f, distance * distance - ahead * ahead));
	return beside * std::cos(viewAngle) - ahead * std::sin(viewAngle) < radius;
}

// Draws an object and then its children, which get the matrix of their parent
static void drawNode(Node& node, const glm::mat4& parentMatrix, const glm::mat4& viewProjection)
{
	if (!node.visible)
		return;

	glm::mat4 model = parentMatrix * node.getLocalMatrix();

	if (node.model != nullptr && node.model->mesh != nullptr && isInView(node, model))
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
	glm::mat4 projection = glm::perspective(VIEW_ANGLE, (float)window.getWidth() / window.getHeight(), 0.1f, 1200.0f);
	glm::mat4 view = glm::lookAt(camera.position, camera.position + camera.viewDirection, camera.up);
	return projection * view;
}

void drawScene()
{
	renderedObjects = 0;
	findCloseLights();

	// Half of the height of the picture is the tangent of half the angle. Pythagoras again: from the middle to a corner
	float height = std::tan(glm::radians(VIEW_ANGLE / 2.0f));
	float width = height * window.getWidth() / window.getHeight();
	viewAngle = std::atan(std::sqrt(width * width + height * height));

	// The values that are the same for every object
	for (Shader* shader : { simpleShader.get(), lightShader.get(), itemShader.get(), flameShader.get(),
		flagShader.get(), mountainShader.get(), waterShader.get(), skyShader.get() })
	{
		shader->use();
		glUniform1f(glGetUniformLocation(shader->getId(), "time"), (float)gameTime);
		glUniform3fv(glGetUniformLocation(shader->getId(), "viewPos"), 1, glm::value_ptr(camera.position));
		glUniform3fv(glGetUniformLocation(shader->getId(), "playerPos"), 1, glm::value_ptr(player.node->position));
		sendLights(*shader);
	}

	drawNode(*scene, glm::mat4(1.0f), getViewProjection());
}
