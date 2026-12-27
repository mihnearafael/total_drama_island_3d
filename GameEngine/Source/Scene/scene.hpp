#pragma once

#include "node.hpp"

// The root of the scene graph and its main branches
extern std::unique_ptr<Node> scene;
extern Node* environment;
extern Node* enemies;
extern Node* items;
extern Node* water;

extern int renderedObjects;

void createScene();
void deleteScene();

// Adds an object with a model. turn = degrees around Oy
Node* addObject(Node* parent, const std::string& name, const std::string& file, const std::string& textures,
	glm::vec3 position, float turn = 0.0f, Solid solid = WALK_THROUGH);

// The matrix that brings a point of the world to the screen
glm::mat4 getViewProjection();
void drawScene();
