#pragma once

#include "node.hpp"

// Builds a person from parts: body, head, arms and legs. They all follow the node of the person
void buildCharacter(Node* person, const std::string& texture, const std::string& hair, Solid solid = WALK_THROUGH);

// Swings the arms and legs. phase = where the step is, strength = 0 (stands) to 1 (runs)
void animateWalk(Node* person, float phase, float strength);
