#include "gui.hpp"

#include <algorithm>

#include "imgui/imgui.h"
#include "imgui/imgui_impl_glfw.h"
#include "imgui/imgui_impl_opengl3.h"

#include "../Game/game.hpp"
#include "../Globals/globals.hpp"
#include "../Scene/scene.hpp"

static const ImVec4 GOLD(1.0f, 0.80f, 0.25f, 1.0f);

// Every size is chosen for a window of 1280 x 720 and then follows the real window
static float getScale()
{
	ImVec2 size = ImGui::GetMainViewport()->Size;
	return std::max(0.3f, std::min(size.x / 1280.0f, size.y / 720.0f));
}

// Dear ImGui has a part for the input (GLFW) and a part for drawing (OpenGL 3)
void startGui()
{
	ImGui::CreateContext();
	ImGui::GetIO().IniFilename = nullptr;		// do not write a settings file
	ImGui::GetIO().Fonts->AddFontFromFileTTF("Resources/Fonts/Lato-Heavy.ttf");
	ImGui_ImplGlfw_InitForOpenGL(window.getWindow(), true);
	ImGui_ImplOpenGL3_Init("#version 330 core");

	// Colors of a wooden sign
	ImGuiStyle& style = ImGui::GetStyle();
	style.FontSizeBase = 20.0f;
	style.WindowRounding = 8.0f;
	style.FrameRounding = 6.0f;
	style.WindowBorderSize = 2.0f;
	style.WindowPadding = ImVec2(16.0f, 14.0f);
	style.FramePadding = ImVec2(10.0f, 7.0f);
	style.ItemSpacing = ImVec2(10.0f, 9.0f);
	style.Colors[ImGuiCol_Text] = ImVec4(1.0f, 0.96f, 0.88f, 1.0f);
	style.Colors[ImGuiCol_WindowBg] = ImVec4(0.17f, 0.10f, 0.06f, 0.88f);
	style.Colors[ImGuiCol_Border] = ImVec4(0.72f, 0.45f, 0.20f, 1.0f);
	style.Colors[ImGuiCol_Button] = ImVec4(0.78f, 0.36f, 0.09f, 1.0f);
	style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.92f, 0.48f, 0.14f, 1.0f);
	style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.60f, 0.26f, 0.06f, 1.0f);
	style.Colors[ImGuiCol_FrameBg] = ImVec4(0.32f, 0.20f, 0.12f, 1.0f);
	style.Colors[ImGuiCol_CheckMark] = GOLD;
	style.Colors[ImGuiCol_PlotHistogram] = ImVec4(0.92f, 0.55f, 0.14f, 1.0f);
	style.Colors[ImGuiCol_Header] = ImVec4(0.45f, 0.27f, 0.13f, 1.0f);
	style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.60f, 0.36f, 0.17f, 1.0f);
}

void stopGui()
{
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();
}

void startGuiFrame()
{
	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplGlfw_NewFrame();
	ImGui::GetStyle().FontScaleMain = getScale();
	ImGui::NewFrame();
}

// Opens a window that cannot be moved. The pivot is the point of the window that sits at x, y (0 to 1)
static void beginWindow(const char* name, float x, float y, float width)
{
	ImVec2 screen = ImGui::GetMainViewport()->Size;
	ImVec2 margin(x == 0.5f ? 0.0f : (0.5f - x) * 24.0f, y == 0.5f ? 0.0f : (0.5f - y) * 24.0f);

	ImGui::SetNextWindowPos(ImVec2(screen.x * x + margin.x, screen.y * y + margin.y), ImGuiCond_Always, ImVec2(x, y));
	ImGui::SetNextWindowSize(ImVec2(width * getScale(), 0.0f));
	ImGui::Begin(name, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);
}

static void showTitle(const char* text, float size)
{
	ImGui::PushFont(nullptr, size);
	ImGui::PushStyleColor(ImGuiCol_Text, GOLD);
	ImGui::TextWrapped("%s", text);
	ImGui::PopStyleColor();
	ImGui::PopFont();
}

// A button as wide as its window
static bool wideButton(const char* text)
{
	return ImGui::Button(text, ImVec2(-1.0f, 0.0f));
}

// The poster of the game fills the left side of the screen. The BMP is stored upside down, so v goes from 1 to 0
static void drawPoster()
{
	ImVec2 screen = ImGui::GetMainViewport()->Size;
	ImDrawList* background = ImGui::GetBackgroundDrawList();
	background->AddRectFilled(ImVec2(0.0f, 0.0f), screen, IM_COL32(24, 14, 22, 255));
	background->AddImage((ImTextureID)getTexture("poster"), ImVec2(0.0f, 0.0f), ImVec2(screen.y * 2.0f / 3.0f, screen.y),
		ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));
}

static void drawMenu()
{
	drawPoster();
	beginWindow("Menu", 0.93f, 0.5f, 600.0f);

	showTitle("TOTAL DRAMA ISLAND", 46.0f);
	ImGui::Text("The Final Challenge");
	ImGui::Separator();

	ImGui::Text("Choose your camper:");
	ImGui::RadioButton("Gwen (normal)", &character, GWEN);
	ImGui::SameLine();
	ImGui::RadioButton("Duncan (hard)", &character, DUNCAN);
	ImGui::Separator();

	if (wideButton("Scene 1: Camp Wawanakwa"))
		loadScene(CAMP);
	if (wideButton("Scene 2: Chef's kitchen"))
		loadScene(KITCHEN);
	if (wideButton("Quit"))
		glfwSetWindowShouldClose(window.getWindow(), GLFW_TRUE);

	ImGui::End();
}

static void drawLoadingScreen()
{
	drawPoster();
	beginWindow("Loading", 0.93f, 0.5f, 600.0f);
	showTitle(currentScene == CAMP ? "Camp Wawanakwa" : "Chef's kitchen", 38.0f);
	ImGui::ProgressBar(getLoadingProgress(), ImVec2(-1.0f, 0.0f));
	ImGui::End();
}

// Shows an object and its children as a tree
static void showNode(const Node& node)
{
	ImGuiTreeNodeFlags flags = node.children.empty() ? ImGuiTreeNodeFlags_Leaf : 0;

	if (ImGui::TreeNodeEx(&node, flags, "%s", node.name.c_str()))
	{
		for (const std::unique_ptr<Node>& child : node.children)
			showNode(*child);
		ImGui::TreePop();
	}
}

static void drawInfoWindow()
{
	ImGui::PushFont(nullptr, 15.0f);
	beginWindow("Info", 1.0f, 0.0f, 300.0f);
	ImGui::Text("Average: %.2f ms/frame (%.0f FPS)", 1000.0f / ImGui::GetIO().Framerate, ImGui::GetIO().Framerate);
	ImGui::Text("Rendered objects: %d", renderedObjects);
	ImGui::Text("Window size: %d x %d", window.getWidth(), window.getHeight());
	if (scene != nullptr)
		showNode(*scene);
	ImGui::End();
	ImGui::PopFont();
}

static void drawPauseWindow()
{
	beginWindow("Paused", 0.5f, 0.5f, 380.0f);
	showTitle("Paused", 38.0f);
	if (wideButton("Continue"))
		gameState = PLAYING;
	if (wideButton("Main menu"))
		gameState = MENU;
	if (wideButton("Quit"))
		glfwSetWindowShouldClose(window.getWindow(), GLFW_TRUE);
	ImGui::End();
}

void drawGui()
{
	if (gameState == MENU)
	{
		drawMenu();
	}
	else if (gameState == LOADING)
	{
		drawLoadingScreen();
	}
	else
	{
		drawInfoWindow();
		if (gameState == PAUSED)
			drawPauseWindow();
	}

	ImGui::Render();
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
