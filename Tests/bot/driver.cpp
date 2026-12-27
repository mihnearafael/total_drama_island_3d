#include "driver.hpp"
#include <cstring>
#include <condition_variable>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <mutex>
#include <set>
#include <thread>
#include <vector>
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"

int failures = 0;
bool drawing = getenv("DRAW_ALL") != nullptr;		// DRAW_ALL=1: draw and show every frame, like the real game
long frameCount = 0;
double simulatedTime = 1.0;
bool quitExpected = false;
bool ignoreQuit = false;
long ignoredQuits = 0;
int sceneDraws = 0;
int contextProfile = 0, contextFlags = 0;
static int draws = 0;
static const int DRAW_EVERY = getenv("DRAW_EVERY") ? atoi(getenv("DRAW_EVERY")) : 40;		// frames between two drawn ones, to save time

static double mouseX = 0, mouseY = 0;
static GLFWkeyfun keyCallback;
static GLFWmousebuttonfun buttonCallback;
static GLFWcursorposfun cursorCallback;
static GLFWframebuffersizefun sizeCallback;
static std::set<int> pressedKeys;
static std::string shotName;
static bool drawThisFrame = false;

// ---------- passing the control between the two threads

static std::mutex mutex_;
static std::condition_variable changed;
static bool testTurn = false, testDone = false;
static int testResult = 0;

static void giveTurn(bool toTest)
{
	std::unique_lock<std::mutex> lock(mutex_);
	testTurn = toTest;
	changed.notify_all();
	changed.wait(lock, [&] { return testTurn != toTest || (toTest && testDone); });
}

void frame(double seconds)
{
	simulatedTime += seconds;
	frameCount++;
	giveTurn(false);
}

void frames(int count, double seconds) { for (int i = 0; i < count; i++) frame(seconds); }

// ---------- the replaced functions

extern "C"
{
	void __real_glfwPollEvents();
	void __real_glfwSwapBuffers(GLFWwindow* w);
	void __real_glDrawElements(GLenum mode, GLsizei count, GLenum type, const void* indices);
	void __real_glClear(GLbitfield mask);

	double __wrap_glfwGetTime() { return simulatedTime; }
	void __wrap_glfwSwapInterval(int) {}

	void __real_glfwSetWindowShouldClose(GLFWwindow* w, int value);
	void __wrap_glfwSetWindowShouldClose(GLFWwindow* w, int value)
	{
		if (!ignoreQuit) { __real_glfwSetWindowShouldClose(w, value); return; }
		ignoredQuits++;
		check(isMouseOn("Quit"), "the game quits without a click on Quit");
	}
	void __wrap_glfwGetCursorPos(GLFWwindow*, double* x, double* y) { *x = mouseX; *y = mouseY; }

	void __wrap_glfwPollEvents()
	{
		if (testDone) return;
		if (keyCallback == nullptr)
		{
			GLFWwindow* w = window.getWindow();
			keyCallback = glfwSetKeyCallback(w, nullptr);              glfwSetKeyCallback(w, keyCallback);
			buttonCallback = glfwSetMouseButtonCallback(w, nullptr);   glfwSetMouseButtonCallback(w, buttonCallback);
			cursorCallback = glfwSetCursorPosCallback(w, nullptr);     glfwSetCursorPosCallback(w, cursorCallback);
			sizeCallback = glfwSetFramebufferSizeCallback(w, nullptr); glfwSetFramebufferSizeCallback(w, sizeCallback);
			ImGui::GetCurrentContext()->TestEngineHookItems = true;
			glGetIntegerv(GL_CONTEXT_PROFILE_MASK, &contextProfile);
			glGetIntegerv(GL_CONTEXT_FLAGS, &contextFlags);
			std::cout << "OpenGL " << glGetString(GL_VERSION) << std::endl;
		}
		giveTurn(true);
	}
	void __wrap_glfwWaitEvents() { __wrap_glfwPollEvents(); }

	void __wrap_glDrawElements(GLenum mode, GLsizei count, GLenum type, const void* indices)
	{
		draws++;
		if (drawing || drawThisFrame) __real_glDrawElements(mode, count, type, indices);
	}
	void __wrap_glClear(GLbitfield mask) { if (drawing || drawThisFrame) __real_glClear(mask); }

	void __wrap_glfwSwapBuffers(GLFWwindow* w)
	{
		if (!shotName.empty())
		{
			int width, height;
			glfwGetFramebufferSize(w, &width, &height);
			width = window.getWidth(); height = window.getHeight();
			std::vector<unsigned char> pixels(width * height * 3);
			glPixelStorei(GL_PACK_ALIGNMENT, 1);
			glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
			std::ofstream file(shotName + ".ppm", std::ios::binary);
			file << "P6\n" << width << " " << height << "\n255\n";
			for (int y = height - 1; y >= 0; y--) file.write((char*)&pixels[y * width * 3], width * 3);
			shotName.clear();
		}
		GLenum error;
		while ((error = glGetError()) != GL_NO_ERROR) check(false, "OpenGL error " + std::to_string(error));
		if (drawing) __real_glfwSwapBuffers(w);
		else if (drawThisFrame) glFinish();		// without this the renderer keeps the work of all these frames in memory
		drawThisFrame = false;
	}
}

// The scene is drawn only sometimes, so that many games can be played in a short time
void __real__Z9drawScenev() __asm__("__real__Z9drawScenev");
void __wrap__Z9drawScenev() __asm__("__wrap__Z9drawScenev");
void __wrap__Z9drawScenev()
{
	draws = 0;
	if (drawing || drawThisFrame || frameCount % DRAW_EVERY == 0) __real__Z9drawScenev();
	sceneDraws = draws;
}
void __real_drawWindows(ImDrawData* data) __asm__("__real__Z32ImGui_ImplOpenGL3_RenderDrawDataP10ImDrawData");
void __wrap_drawWindows(ImDrawData* data) __asm__("__wrap__Z32ImGui_ImplOpenGL3_RenderDrawDataP10ImDrawData");
void __wrap_drawWindows(ImDrawData* data)
{
	if (drawing || drawThisFrame || frameCount % DRAW_EVERY == 0) __real_drawWindows(data);
}

// ---------- keyboard, mouse, window

void key(int k, bool down)
{
	if (down) pressedKeys.insert(k); else pressedKeys.erase(k);
	keyCallback(window.getWindow(), k, 0, down ? GLFW_PRESS : GLFW_RELEASE, 0);
}
void tap(int k) { key(k, true); frame(); key(k, false); frame(); }
void releaseKeys() { while (!pressedKeys.empty()) key(*pressedKeys.begin(), false); }
void mouse(double x, double y) { mouseX = x; mouseY = y; cursorCallback(window.getWindow(), x, y); }
void mouseButton(int b, bool down) { buttonCallback(window.getWindow(), b, down ? GLFW_PRESS : GLFW_RELEASE, 0); }
void resize(int width, int height) { sizeCallback(window.getWindow(), width, height); }

// Asks the system for another window size and waits until it has changed
void resizeWindow(int width, int height)
{
	glfwSetWindowSize(window.getWindow(), width, height);
	for (int i = 0; i < 100 && (window.getWidth() != width || window.getHeight() != height); i++)
		glfwWaitEventsTimeout(0.01);
	check(window.getWidth() == width && window.getHeight() == height, "the window did not take the size " + std::to_string(width) + " x " + std::to_string(height));
	bool before = drawing;
	drawing = true;		// the picture gets its new size when a frame is shown
	frames(3);
	drawing = before;
}

void shot(const std::string& name)
{
	shotName = name;
	drawThisFrame = true;
	frame(0.0001);
}

void check(bool condition, const char* what) { if (!condition) check(condition, std::string(what)); }
void check(bool condition, const std::string& what)
{
	if (condition) return;
	failures++;
	if (failures <= 40) std::cerr << "FAILED: " << what << "  (frame " << frameCount << ")" << std::endl;
}

// ---------- Dear ImGui tells us every widget it shows, with its text and its place

struct Widget { ImRect box; int frame; };
static std::map<ImGuiID, ImRect> boxes;
static std::map<std::string, Widget> widgets;

void ImGuiTestEngineHook_ItemAdd(ImGuiContext*, ImGuiID id, const ImRect& bb, const ImGuiLastItemData*) { boxes[id] = bb; }
void ImGuiTestEngineHook_ItemInfo(ImGuiContext* context, ImGuiID id, const char* label, ImGuiItemStatusFlags)
{
	if (boxes.count(id)) widgets[label] = { boxes[id], context->FrameCount };
	if (boxes.size() > 5000) boxes.clear();
}
void ImGuiTestEngineHook_Log(ImGuiContext*, const char*, ...) {}
const char* ImGuiTestEngine_FindItemDebugLabel(ImGuiContext*, ImGuiID) { return nullptr; }

bool hasButton(const std::string& label)
{
	return widgets.count(label) != 0 && widgets[label].frame >= ImGui::GetFrameCount() - 1;
}

// ImGui handles one event of the mouse in every frame, so its position can be older than mouseX and mouseY
bool isMouseOn(const std::string& label)
{
	return hasButton(label) && widgets[label].box.Contains(ImGui::GetIO().MousePos);
}

bool click(const std::string& label)
{
	// A new window needs a few frames to find its size, so wait until the button stands still under the mouse
	for (int i = 0; i < 10; i++)
	{
		if (!hasButton(label)) return false;
		ImVec2 center = widgets[label].box.GetCenter();
		mouse(center.x, center.y); frame();
		ImVec2 now = widgets[label].box.GetCenter();
		if (hasButton(label) && now.x == center.x && now.y == center.y) break;
	}
	mouseButton(GLFW_MOUSE_BUTTON_LEFT, true); frame();
	mouseButton(GLFW_MOUSE_BUTTON_LEFT, false); frame();
	return true;
}

// ---------- start

int main(int argc, char** argv)
{
	std::thread test([&]
	{
		{
			std::unique_lock<std::mutex> lock(mutex_);
			changed.wait(lock, [] { return testTurn; });
		}
		testResult = runTest(argc, argv);
		glfwSetWindowShouldClose(window.getWindow(), GLFW_TRUE);
		std::unique_lock<std::mutex> lock(mutex_);
		testDone = true;
		testTurn = false;
		changed.notify_all();
	});
	int code = gameMain(argc, argv);
	{
		std::unique_lock<std::mutex> lock(mutex_);
		if (!testDone && quitExpected && code == 0) { std::cout << "the game was closed by its Quit button" << std::endl; std::_Exit(failures == 0 ? 0 : 1); }
		if (!testDone) { std::cerr << "FAILED: the game stopped before the test, exit code " << code << std::endl; std::_Exit(3); }
	}
	test.join();
	std::cout.flush();
	return code != 0 ? 2 : testResult;
}
