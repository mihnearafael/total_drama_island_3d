#pragma once

// The gates of the trials. Two of them are closed at first
void buildGates();

// Everything that moves on a circle: animals and balloons
void buildTravellers();

// Everything that is only there to look good: landmarks, plants and the decorations of the trails
void buildScenery();

// Moves the animals and the balloons
void updateScenery();
