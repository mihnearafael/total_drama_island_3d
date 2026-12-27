#pragma once

// Chef rolls barrels on three tracks, one for each flag. Only the track of the current task is used
void createBarrels();
void updateBarrels(float dt);

// Hides all barrels, when a flag was taken
void stopBarrels();

// Seconds until the next row of barrels
extern float barrelTimer;
