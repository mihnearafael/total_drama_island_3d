#pragma once

// Chef rolls barrels down the trails. Only the tracks of the current task are used
void createBarrels();
void updateBarrels(float dt);

// Hides all barrels, when a flag was taken
void stopBarrels();

// Seconds until the next row of barrels
extern float barrelTimer;
