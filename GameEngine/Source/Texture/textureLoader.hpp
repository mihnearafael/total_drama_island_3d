#pragma once
#include "glew/glew.h"
#include "glfw/glfw3.h"
#include <string>

GLuint LoadTexture(const char* imagepath);

// A skybox: the six sides of a cube, from the files name_right.bmp, name_left.bmp, name_top.bmp, name_bottom.bmp, name_front.bmp and name_back.bmp.
// It stays on the active texture unit
void LoadCubemap(const std::string& name);