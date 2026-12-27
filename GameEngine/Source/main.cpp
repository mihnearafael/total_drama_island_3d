// Standard headers
#include <filesystem>
#include <iostream>

// Global variables
#include "Globals/globals.hpp"

// The game
#include "Game/game.hpp"
#include "Gui/gui.hpp"
#include "Scene/scene.hpp"

int main(int, char* argv[])
{
	// The shaders and the resources are in the folder of the program, wherever it was started from
	std::error_code error;
	std::filesystem::current_path(std::filesystem::path(argv[0]).parent_path(), error);

	if (!std::filesystem::exists("Resources") || !std::filesystem::exists("SimpleVertexShader.vert"))
	{
		std::cout << "The Resources folder and the shaders must be next to the program." << std::endl;
		return 1;
	}

	glfwSwapInterval(1);		// wait for the screen, so the game does not draw more frames than it can show
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	loadShaders();
	startGui();

	while (!window.shouldClose())
	{
		window.pollEvents();

		// A minimised window has no size, so there is nothing to draw on
		if (window.getWidth() == 0 || window.getHeight() == 0)
		{
			glfwWaitEvents();
			continue;
		}

		double currentFrame = glfwGetTime();
		deltaTime = currentFrame - lastFrame;
		lastFrame = currentFrame;

		startGuiFrame();
		updateGame();
		drawGame();
		window.present();
	}

	// Everything made with OpenGL is deleted while the window still exists
	deleteScene();
	stopGui();
	return 0;
}
