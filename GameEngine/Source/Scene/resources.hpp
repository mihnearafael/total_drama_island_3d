#pragma once

#include <memory>
#include <string>

#include "../Model/mesh.hpp"

// An OBJ file together with its textures. The mesh stays empty until the loading screen reads the file
struct Model
{
	std::string file;
	std::string textures;		// one name, or more names with spaces between them
	std::unique_ptr<Mesh> mesh;
	float radius = 0.0f;		// from the origin of the model to its farthest point
};

// Lab 9: a new pair of shaders for each kind of behaviour
extern std::unique_ptr<Shader> simpleShader;	// ordinary objects
extern std::unique_ptr<Shader> lightShader;		// sun, moon and lamps
extern std::unique_ptr<Shader> itemShader;		// things that float and turn
extern std::unique_ptr<Shader> flameShader;		// fire
extern std::unique_ptr<Shader> flagShader;		// waving cloth
extern std::unique_ptr<Shader> mountainShader;	// terrain
extern std::unique_ptr<Shader> waterShader;		// sea and lagoon
extern std::unique_ptr<Shader> skyShader;		// the skybox

void loadShaders();

// Gives the model made of this file and these textures. The files are read later, one by one
Model* getModel(const std::string& file, const std::string& textures);
unsigned int getTexture(const std::string& name);

// Reads the next missing model. Returns false when nothing is missing
bool loadNextModel();
float getLoadingProgress();

void deleteModels();
