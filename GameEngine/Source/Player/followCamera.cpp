#include "followCamera.hpp"

#include <algorithm>
#include <cmath>

#include "imgui/imgui.h"

#include "../Globals/globals.hpp"
#include "player.hpp"

static const float CAMERA_DISTANCE = 5.5f;
static const float KEY_SPEED = 110.0f;		// degrees in a second
static const float MOUSE_SPEED = 0.25f;		// degrees for each pixel
static const float LOWEST_ANGLE = -60.0f;	// looks down at the player
static const float HIGHEST_ANGLE = 25.0f;	// looks up at the sky

static double lastMouseX = 0.0;
static double lastMouseY = 0.0;

// Lab 6: rotation around Ox, but never so far that the camera is upside down
static void tiltCamera(float angle)
{
	float current = glm::degrees(std::asin(glm::clamp(camera.viewDirection.y, -1.0f, 1.0f)));
	camera.rotateOx(glm::clamp(angle, LOWEST_ANGLE - current, HIGHEST_ANGLE - current));
}

void resetCamera(float turn)
{
	float angle = glm::radians(turn);
	camera.viewDirection = glm::vec3(std::sin(angle), 0.0f, std::cos(angle));
	camera.up = glm::vec3(0.0f, 1.0f, 0.0f);
	camera.right = glm::cross(camera.viewDirection, camera.up);
	tiltCamera(-15.0f);
}

// The arrow keys, or the mouse while its right button is pressed
static void rotateCamera()
{
	float angle = KEY_SPEED * std::min((float)deltaTime, 0.1f);
	if (window.isPressed(GLFW_KEY_LEFT))
		camera.rotateOy(angle);
	if (window.isPressed(GLFW_KEY_RIGHT))
		camera.rotateOy(-angle);
	if (window.isPressed(GLFW_KEY_UP))
		tiltCamera(angle);
	if (window.isPressed(GLFW_KEY_DOWN))
		tiltCamera(-angle);

	double mouseX, mouseY;
	window.getMousePos(mouseX, mouseY);
	static bool wasPressed = false;
	bool isPressed = window.isMousePressed(GLFW_MOUSE_BUTTON_RIGHT);
	if (isPressed && wasPressed)
	{
		camera.rotateOy(MOUSE_SPEED * (float)(lastMouseX - mouseX));
		tiltCamera(MOUSE_SPEED * (float)(lastMouseY - mouseY));
	}
	wasPressed = isPressed;
	lastMouseX = mouseX;
	lastMouseY = mouseY;
}

void updateCamera()
{
	rotateCamera();

	// Go back from the head of the player until something is in the way, so the camera never enters a wall
	glm::vec3 head = player.node->position + glm::vec3(0.0f, 1.5f, 0.0f);
	float distance = getFreeDistance(head, -camera.viewDirection, CAMERA_DISTANCE, 0.25f);
	camera.position = head - camera.viewDirection * distance;

	// getFreeDistance() measures the way to the ground straight down. On a steep slope the ground is closer than that
	camera.position.y = std::max(camera.position.y, getGroundHeight(camera.position.x, camera.position.z) + 0.15f);

	// Too close: the player is hidden, otherwise we would see it from the inside
	player.node->visible = distance > 1.5f;
}
