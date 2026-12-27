#pragma once

#include <memory>

#include "../Model/mesh.hpp"

// The surface of the sea and of the lagoon as a grid. The waves are made by WaterVertexShader.vert
std::unique_ptr<Mesh> createSea();
