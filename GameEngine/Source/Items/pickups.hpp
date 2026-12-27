#pragma once

#include <string>

#include "glm/glm.hpp"

// Things that are taken by touching them: marshmallows, hearts and immunity idols
extern int marshmallows;			// collected so far
extern int allMarshmallows;		// placed so far

void addPickup(const std::string& file, glm::vec3 position);
void updatePickups();

// A letter from C to S for the final screen
const char* getRank();
