#include "resources.hpp"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <map>
#include <sstream>
#include <vector>

#include "../Model/objLoader.hpp"
#include "../Texture/textureLoader.hpp"

std::unique_ptr<Shader> simpleShader;
std::unique_ptr<Shader> lightShader;
std::unique_ptr<Shader> itemShader;
std::unique_ptr<Shader> flameShader;
std::unique_ptr<Shader> flagShader;
std::unique_ptr<Shader> mountainShader;
std::unique_ptr<Shader> waterShader;
std::unique_ptr<Shader> skyShader;

static std::map<std::string, Model> models;
static std::map<std::string, unsigned int> textureIds;

// The models that the current scene needs, and how many of them are ready
static std::vector<Model*> neededModels;
static size_t readyModels = 0;

// The skybox by day and by night. The two cubemaps have their own texture units, so they stay there as long as the program runs
static void loadSky()
{
	const int DAY_UNIT = 8;
	const int NIGHT_UNIT = 9;

	glActiveTexture(GL_TEXTURE0 + DAY_UNIT);
	LoadCubemap("Resources/Textures/sky_day");
	glActiveTexture(GL_TEXTURE0 + NIGHT_UNIT);
	LoadCubemap("Resources/Textures/sky_night");
	glActiveTexture(GL_TEXTURE0);

	skyShader->use();
	glUniform1i(glGetUniformLocation(skyShader->getId(), "daySky"), DAY_UNIT);
	glUniform1i(glGetUniformLocation(skyShader->getId(), "nightSky"), NIGHT_UNIT);
}

void loadShaders()
{
	simpleShader = std::make_unique<Shader>("SimpleVertexShader.vert", "SimpleFragmentShader.frag");
	lightShader = std::make_unique<Shader>("LightVertexShader.vert", "LightFragmentShader.frag");
	itemShader = std::make_unique<Shader>("ItemVertexShader.vert", "SimpleFragmentShader.frag");
	flameShader = std::make_unique<Shader>("FlameVertexShader.vert", "FlameFragmentShader.frag");
	flagShader = std::make_unique<Shader>("FlagVertexShader.vert", "SimpleFragmentShader.frag");
	mountainShader = std::make_unique<Shader>("MountainVertexShader.vert", "SimpleFragmentShader.frag");
	waterShader = std::make_unique<Shader>("WaterVertexShader.vert", "WaterFragmentShader.frag");
	skyShader = std::make_unique<Shader>("SkyVertexShader.vert", "SkyFragmentShader.frag");
	loadSky();
}

Model* getModel(const std::string& file, const std::string& textures)
{
	std::string key = file + " " + textures;

	if (models.count(key) == 0)
	{
		models[key].file = file;
		models[key].textures = textures;
		neededModels.push_back(&models[key]);
	}

	return &models[key];
}

// Every texture is read only once, no matter how many models use it
unsigned int getTexture(const std::string& name)
{
	if (textureIds.count(name) == 0)
		textureIds[name] = LoadTexture(("Resources/Textures/" + name + ".bmp").c_str());

	return textureIds[name];
}

bool loadNextModel()
{
	if (readyModels == neededModels.size())
		return false;

	Model* model = neededModels[readyModels];
	readyModels++;

	std::vector<Texture> textures;
	std::istringstream names(model->textures);
	std::string name;
	while (names >> name)
		textures.push_back({ getTexture(name), "texture_diffuse" });

	// The ground and the sea are not read from files. The game has calculated their meshes, so they only need their textures.
	// The loader of the engine stops the program if a file is missing, so check first
	std::string path = "Resources/Models/" + model->file + ".obj";
	if (model->mesh != nullptr)
		model->mesh->setTextures(textures);
	else if (std::filesystem::exists(path))
		model->mesh = std::make_unique<Mesh>(ObjLoader().loadObj(path, textures));
	else
		std::cout << "Missing model: " << path << std::endl;

	if (model->mesh != nullptr)
		for (const Vertex& vertex : model->mesh->vertices)
			model->radius = std::max(model->radius, glm::length(vertex.pos));
	return true;
}

// Part of the models that are ready, between 0 and 1
float getLoadingProgress()
{
	if (neededModels.empty())
		return 1.0f;

	return (float)readyModels / neededModels.size();
}

// Frees the models and textures of the old scene
void deleteModels()
{
	for (auto& texture : textureIds)
		glDeleteTextures(1, &texture.second);

	textureIds.clear();
	models.clear();
	neededModels.clear();
	readyModels = 0;
}
