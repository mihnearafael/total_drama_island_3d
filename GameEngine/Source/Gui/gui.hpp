#pragma once

void startGui();
void stopGui();

// Called at the start of a frame: Dear ImGui reads the mouse and the keyboard
void startGuiFrame();
// Called at the end of a frame: draws the windows of the current state
void drawGui();
