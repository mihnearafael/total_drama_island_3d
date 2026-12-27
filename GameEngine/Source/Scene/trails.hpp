#pragma once

#include "scene.hpp"

// A straight part of a trail: x and z of its start and of its end, and the height of the ground at both ends
struct Trail
{
	float startX, startZ;
	float endX, endZ;
	float startHeight, endHeight;
};

// Barrel Alley and the mountain have three parts each, with a corner between them. The lagoon has only platforms and no ground.
// Lagoon and house are not real trails: their places are simply x and z
enum TrailNumber { ALLEY_1, ALLEY_2, ALLEY_3, MOUNTAIN_1, MOUNTAIN_2, MOUNTAIN_3, LAGOON_PATH, CAMP_ROAD_1, CAMP_ROAD_2, LAGOON, HOUSE };
extern const Trail TRAILS[];

const glm::vec3 CAMP_CENTER(0.0f, 1.2f, 14.0f);		// here the catapults throw the player

// A place on a trail: meters from its start and meters to the right of its middle
glm::vec3 getTrailPlace(int trail, float along, float across);

// Every trial has its own colors: wood in the alley, ice on the mountain, corals on the lagoon, steel in Chef's house.
// This is the name of the texture. Models that also have another shape end with _name
const char* getTrailTextures(int trail);

// The opposite: how many meters from the start of a trail a place is
float getPlaceOnTrail(int trail, glm::vec3 place);

// Degrees around Oy that turn the front of an object towards somebody who comes from the start
float getTrailTurn(int trail);

// Adds an object that stands on a trail and leans with its slope. turn = degrees more than towards the start.
// Without a file it is only a place for other objects
Node* addOnTrail(Node* parent, const std::string& name, const std::string& file, int trail, float along, float across, float turn = 0.0f);

// The height that the trails give to a place, and how far the closest trail is
float getTrailHeight(glm::vec2 point);
float getTrailDistance(glm::vec2 point);

// Walls, torches, campfires, flags, catapults, hearts and marshmallows of the three trials
void buildTrails();
