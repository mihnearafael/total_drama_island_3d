#pragma once

#include <memory>
#include <vector>

#include "../Model/mesh.hpp"

const float WATER_LEVEL = -0.6f;
const float PLATFORM_LEVEL = 0.2f;		// the top of the dock and of the platforms on the lagoon

// Calculates the height of the whole island, once for each scene
void calculateTerrain();

// The ground as a mesh, made of the calculated heights
std::unique_ptr<Mesh> createTerrain();

// Two triangles for each square of a grid whose vertices are stored line after line
std::vector<int> getGridIndices(int squares);

// Height of the ground at a place, exactly as it is drawn
float getTerrainHeight(float x, float z);
