#pragma once

#include <memory>
#include <string>
#include <vector>

#include "resources.hpp"

// What the player bumps into: nothing, the box of the model, only the trunk of a tree, or a wall nobody can jump over
enum Solid { WALK_THROUGH, WHOLE_MODEL, TRUNK, WALL };

// One object of the scene graph. Position, rotation and scale are relative to the parent
struct Node
{
	std::string name;
	glm::vec3 position{ 0.0f };
	glm::vec3 rotation{ 0.0f };		// degrees around Ox, Oy and Oz
	glm::vec3 scale{ 1.0f };
	glm::vec3 color{ 1.0f };		// multiplied with the texture
	bool visible = true;			// if false, its children are hidden too
	Solid solid = WALK_THROUGH;

	Model* model = nullptr;			// empty for a group of objects
	Shader* shader = nullptr;

	Node* parent = nullptr;
	std::vector<std::unique_ptr<Node>> children;

	Node* addChild(const std::string& childName);
	Node* find(const std::string& searchedName);

	glm::mat4 getLocalMatrix() const;
	glm::mat4 getWorldMatrix() const;
	glm::vec3 getWorldPosition() const;
};
