// The real game, driven by a test: the game runs in the main thread, the test in a second one.
// They never run at the same time: frame() lets the game run exactly one frame.
#pragma once
#include <string>

#include "Globals/globals.hpp"
#include "Game/game.hpp"
#include "Scene/scene.hpp"
#include "Scene/lights.hpp"
#include "Scene/terrain.hpp"

int gameMain(int, char* argv[]);

void frame(double seconds = 1.0 / 60.0);			// one frame of the game, with this much time passed
void frames(int count, double seconds = 1.0 / 60.0);
void key(int glfwKey, bool down);
void tap(int glfwKey);								// press, one frame, release
void releaseKeys();
void mouse(double x, double y);
void mouseButton(int button, bool down);
bool hasButton(const std::string& label);			// is there a button (or any widget) with this text on the screen?
bool click(const std::string& label);				// a real mouse click on it, false if there is none
bool isMouseOn(const std::string& label);
extern bool ignoreQuit;								// for random clicks: the game goes on after a click on "Quit"
extern long ignoredQuits;
extern bool quitExpected;							// set it before a click on "Quit", which ends the whole program
void resize(int width, int height);
void resizeWindow(int width, int height);
void shot(const std::string& name);					// one drawn frame, saved as <name>.ppm
void check(bool condition, const char* what);			// counts and prints the failures
void check(bool condition, const std::string& what);
extern int failures;
extern bool drawing;								// draw every frame (slow) or only the screenshots
extern long frameCount;
extern double simulatedTime;
extern int contextProfile, contextFlags;			// asked in the thread of the game, because OpenGL belongs to it
extern int sceneDraws;								// how many objects OpenGL really drew in the last scene

int runTest(int argc, char** argv);					// the test itself, in bot.cpp
