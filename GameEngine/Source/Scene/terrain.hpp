#pragma once

const float WATER_LEVEL = -0.6f;

// Height of the island at a place. MountainVertexShader.vert has the same formula
float getTerrainHeight(float x, float z);
