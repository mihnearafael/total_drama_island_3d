#include "gui.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "imgui/imgui.h"
#include "imgui/imgui_impl_glfw.h"
#include "imgui/imgui_impl_opengl3.h"

#include "../Game/game.hpp"
#include "../Globals/globals.hpp"
#include "../Items/inventory.hpp"
#include "../Items/pickups.hpp"
#include "../Player/player.hpp"
#include "../Save/save.hpp"
#include "../Scene/scene.hpp"
#include "../Tasks/tasks.hpp"

static const ImVec4 GOLD(1.0f, 0.80f, 0.25f, 1.0f);
static const ImVec4 DARK_WOOD(0.20f, 0.10f, 0.04f, 1.0f);

static ImFont* signFont;		// the letters of the titles and of the wooden signs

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
	signFont = ImGui::GetIO().Fonts->AddFontFromFileTTF("Resources/Fonts/LuckiestGuy-Regular.ttf");
	ImGui_ImplGlfw_InitForOpenGL(window.getWindow(), true);
	glfwSetWindowSizeLimits(window.getWindow(), 640, 360, GLFW_DONT_CARE, GLFW_DONT_CARE);		// smaller letters cannot be read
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
static void beginWindow(const char* name, float x, float y, float width, ImGuiWindowFlags flags = 0)
{
	ImVec2 screen = ImGui::GetMainViewport()->Size;
	// 12 pixels away from the side of the screen where it is
	ImVec2 margin(x == 0.5f ? 0.0f : (0.5f - x) * 24.0f, y == 0.5f ? 0.0f : (0.5f - y) * 24.0f);

	ImGui::SetNextWindowPos(ImVec2(screen.x * x + margin.x, screen.y * y + margin.y), ImGuiCond_Always, ImVec2(x, y));
	ImGui::SetNextWindowSize(ImVec2(width * getScale(), 0.0f));
	ImGui::Begin(name, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | flags);
}

static void showTitle(const char* text, float size)
{
	ImGui::PushFont(signFont, size);
	ImGui::PushStyleColor(ImGuiCol_Text, GOLD);
	ImGui::TextWrapped("%s", text);
	ImGui::PopStyleColor();
	ImGui::PopFont();
}

// A button as wide as its window that looks like a wooden plank: a picture with an almost invisible button over it.
// The BMP files are stored upside down, so v goes from 1 to 0
static bool wideButton(const char* text)
{
	ImVec2 place = ImGui::GetCursorScreenPos();
	ImVec2 size(ImGui::GetContentRegionAvail().x, 2.0f * ImGui::GetFontSize());
	ImGui::GetWindowDrawList()->AddImageRounded((ImTextureID)getTexture("plank"), place, ImVec2(place.x + size.x, place.y + size.y),
		ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f), IM_COL32_WHITE, ImGui::GetStyle().FrameRounding);

	ImGui::PushFont(signFont, 22.0f);
	ImGui::PushStyleColor(ImGuiCol_Text, DARK_WOOD);
	ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.0f, 0.85f, 0.35f, 0.45f));
	ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.0f, 0.0f, 0.0f, 0.25f));
	bool clicked = ImGui::Button(text, size);
	ImGui::PopStyleColor(4);
	ImGui::PopFont();
	return clicked;
}

// The camp in the evening fills the whole screen. A narrow window shows only the left part of the picture
static void drawBackground()
{
	ImVec2 screen = ImGui::GetMainViewport()->Size;
	float width = std::max(screen.x, screen.y * 16.0f / 9.0f);
	ImGui::GetBackgroundDrawList()->AddImage((ImTextureID)getTexture("menu"), ImVec2(0.0f, 0.0f), ImVec2(width, width * 9.0f / 16.0f),
		ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));
}

static void showControls()
{
	ImGui::TextWrapped("W A S D - run, Shift - sprint, Space - jump, again in the air - double jump");
	ImGui::Text("Arrows or right mouse button - turn the camera");
	ImGui::Text("E - take or use, I - inventory, Esc - pause");
	ImGui::Text("F5 - save, F9 - load");
}

static void quitGame()
{
	glfwSetWindowShouldClose(window.getWindow(), GLFW_TRUE);
}

// The picture and the name of a camper. The chosen one has a golden frame
static void drawCamper(const char* name, const char* picture, int camper, float width)
{
	ImVec2 place = ImGui::GetCursorScreenPos();
	float frame = 5.0f * getScale();
	ImVec2 corner(place.x + width, place.y + 1.2f * width);
	bool chosen = character == camper;

	ImGui::PushFont(signFont, 20.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.5f, 0.98f));
	ImGui::PushStyleColor(ImGuiCol_Button, chosen ? GOLD : ImVec4(0.55f, 0.36f, 0.19f, 1.0f));
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.95f, 0.65f, 0.25f, 1.0f));
	ImGui::PushStyleColor(ImGuiCol_Text, DARK_WOOD);
	if (ImGui::Button(name, ImVec2(width, 1.2f * width)))
		character = camper;
	ImGui::PopStyleColor(3);
	ImGui::PopStyleVar();
	ImGui::PopFont();

	ImGui::GetWindowDrawList()->AddImage((ImTextureID)getTexture(picture), ImVec2(place.x + frame, place.y + frame),
		ImVec2(corner.x - frame, place.y + width - frame), ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));
}

static void drawMenu()
{
	drawBackground();

	// A signpost: a wooden post, with the campers and the buttons nailed to it
	beginWindow("Menu", 0.95f, 0.5f, 442.0f, ImGuiWindowFlags_NoBackground);
	ImVec2 place = ImGui::GetWindowPos();
	float middle = place.x + ImGui::GetWindowWidth() / 2.0f;
	float half = 14.0f * getScale();
	ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(middle - half, place.y), ImVec2(middle + half, ImGui::GetMainViewport()->Size.y), IM_COL32(84, 54, 32, 255));

	float width = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2.0f;		// two pictures side by side
	drawCamper("Gwen (normal)", "card_gwen", GWEN, width);
	ImGui::SameLine();
	drawCamper("Duncan (hard)", "card_duncan", DUNCAN, width);

	if (wideButton("Scene 1: Camp Wawanakwa"))
		startNewGame(CAMP);
	if (wideButton("Scene 2: Chef's kitchen"))
		startNewGame(KITCHEN);
	if (wideButton("Load game"))
		loadGame();
	if (wideButton("Quit"))
		quitGame();

	ImGui::PushFont(nullptr, 15.0f);
	ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetStyleColorVec4(ImGuiCol_WindowBg));
	ImGui::BeginChild("Controls", ImVec2(0.0f, 0.0f), ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_AutoResizeY);
	ImGui::TextWrapped("With Duncan the traps, the barrels and Chef are 20%% faster.");
	showControls();
	ImGui::EndChild();
	ImGui::PopStyleColor();
	ImGui::PopFont();
	ImGui::End();
}

static void drawLoadingScreen()
{
	drawBackground();
	beginWindow("Loading", 0.5f, 1.0f, 720.0f);
	showTitle(currentScene == CAMP ? "Loading: Camp Wawanakwa" : "Loading: Chef's kitchen", 34.0f);
	ImGui::ProgressBar(getLoadingProgress(), ImVec2(-1.0f, 0.0f));
	ImGui::End();
}

// The beginning of each scene tells its part of the story
static void drawStory()
{
	beginWindow("Story", 0.5f, 0.5f, 760.0f);

	if (currentScene == CAMP)
	{
		showTitle("Chris McLean", 34.0f);
		ImGui::TextWrapped("Welcome back to Camp Wawanakwa!\n\n"
			"You survived my obstacle races on the beach and earned immunity. The flags you found there only decide how soft your bed is tonight. "
			"Now the final competition begins!\n\n"
			"I have hidden three special flags in different parts of the island, and Chef is rolling his barrels again. "
			"The trails are long, and he has built traps everywhere. Rest at the campfires, they fill your hearts.\n\n"
			"Bring me all three flags, and I will show you the key to Chef's cabin. He is waiting inside with one last surprise.\n\n"
			"Win, and you are the Total Drama Island Champion. Lose your three hearts, and the Boat of Losers takes you home!");
	}
	else
	{
		showTitle("Chef Hatchet", 34.0f);
		ImGui::TextWrapped("Welcome to MY house, maggot! Yes, it is bigger on the inside.\n\n"
			"Nobody leaves before the final dish is ready. My list has ten ingredients, and they are all over the place: "
			"in the kitchen, the mess hall, the pantry, the freezer, the boiler room and the butchery. "
			"My tools work without me, so watch your head. And your feet.\n\n"
			"Find them all, if you can. And I will be right behind you. The whole time.");
	}

	if (wideButton("Let's go! (Enter)"))
		gameState = PLAYING;
	ImGui::End();
}

// A heart from two circles and a triangle, like in the 2D game. Only its left part is drawn: 0.5 = half of it, 1 = all
static void drawHeartPart(ImVec2 p, float s, float part, ImU32 color)
{
	ImDrawList* list = ImGui::GetWindowDrawList();
	list->PushClipRect(p, ImVec2(p.x + s * part, p.y + s), true);
	list->AddCircleFilled(ImVec2(p.x + 0.27f * s, p.y + 0.30f * s), 0.26f * s, color);
	list->AddCircleFilled(ImVec2(p.x + 0.73f * s, p.y + 0.30f * s), 0.26f * s, color);
	list->AddTriangleFilled(ImVec2(p.x + 0.04f * s, p.y + 0.42f * s), ImVec2(p.x + 0.96f * s, p.y + 0.42f * s), ImVec2(p.x + 0.5f * s, p.y + 0.96f * s), color);
	list->PopClipRect();
}

// First the whole heart in grey, then the full part of it in red
static void drawHeart(float fill)
{
	ImVec2 p = ImGui::GetCursorScreenPos();
	float s = 1.4f * ImGui::GetFontSize();
	drawHeartPart(p, s, 1.0f, IM_COL32(102, 76, 87, 255));
	drawHeartPart(p, s, fill, IM_COL32(235, 33, 56, 255));

	ImGui::Dummy(ImVec2(s, s));
	ImGui::SameLine();
}

// Hearts, the current task and the button of the inventory
static void drawTaskWindow()
{
	beginWindow("Task", 0.0f, 0.0f, 390.0f);

	for (int i = 0; i < 3; i++)
		drawHeart(glm::clamp(player.hearts - i, 0.0f, 1.0f));
	ImGui::Text("  Marshmallows: %d", marshmallows);
	if (player.hasIdol)
		ImGui::Text("Immunity idol: the next hit does not hurt");

	ImGui::Separator();
	showTitle(getTaskTitle(), 22.0f);
	ImGui::TextWrapped("%s", getTaskText().c_str());

	if (wideButton("Inventory (I)") && gameState == PLAYING)
		gameState = INVENTORY;
	ImGui::End();
}

// What Chris or Chef says
static void drawMessage()
{
	if (messageTime > 0.0f)
	{
		if (gameState == INVENTORY || gameState == MENU)
			beginWindow("Message", 0.0f, 1.0f, 360.0f);		// at the left, beside the inventory or the menu
		else
			beginWindow("Message", 0.5f, 1.0f, 720.0f);
		showTitle(messageSpeaker.c_str(), 22.0f);
		ImGui::TextWrapped("%s", messageText.c_str());
		ImGui::End();
	}
}

// What the player can do here
static void drawHint()
{
	std::string hint = getHint();
	if (!hint.empty())
	{
		beginWindow("Hint", 0.5f, 0.78f, 520.0f);
		ImGui::TextWrapped("%s", hint.c_str());
		ImGui::End();
	}
}

// An arrow above the place of the current task. If the place is not on the screen, the arrow is at the side to turn to
static void drawMarker()
{
	Node* target = getTaskTarget();
	if (target == nullptr)
		return;

	glm::vec3 place = target->getWorldPosition();
	if (glm::distance(place, player.node->position) < 3.0f)
		return;
	glm::vec4 point = getViewProjection() * glm::vec4(place + glm::vec3(0.0f, 0.8f, 0.0f), 1.0f);

	// Division by w gives the place on the screen, between -1 and 1. A negative w means behind the camera
	float x = point.x / std::max(point.w, 0.1f);
	float y = glm::clamp(point.y / std::max(point.w, 0.1f), -0.5f, 0.25f);
	if (point.w < 0.0f || std::abs(x) > 0.92f)
	{
		x = point.x > 0.0f ? 0.92f : -0.92f;
		y = 0.0f;
	}

	ImVec2 screen = ImGui::GetMainViewport()->Size;
	ImVec2 p((x + 1.0f) / 2.0f * screen.x, (1.0f - y) / 2.0f * screen.y);
	float s = 12.0f * getScale();
	std::string text = std::to_string((int)glm::distance(place, player.node->position)) + " m";

	ImDrawList* list = ImGui::GetBackgroundDrawList();
	ImVec2 size = ImGui::CalcTextSize(text.c_str());
	ImVec2 corner(p.x - size.x / 2.0f, p.y - 1.3f * s - size.y);
	list->AddTriangleFilled(ImVec2(p.x - s, p.y - s), ImVec2(p.x + s, p.y - s), ImVec2(p.x, p.y + 0.6f * s), ImGui::GetColorU32(GOLD));
	list->AddRectFilled(ImVec2(corner.x - 0.6f * s, corner.y), ImVec2(corner.x + size.x + 0.6f * s, corner.y + size.y), ImGui::GetColorU32(ImGuiCol_WindowBg), 0.5f * s);
	list->AddText(corner, ImGui::GetColorU32(GOLD), text.c_str());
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
	beginWindow("Info", 1.0f, 0.0f, 290.0f);
	ImGui::Text("Application average %.2f ms/frame", 1000.0f / ImGui::GetIO().Framerate);
	ImGui::Text("Rendered objects: %d", renderedObjects);
	ImGui::Text("Window size: %d x %d", window.getWidth(), window.getHeight());

	// The tree can be longer than the screen, so it has its own scroll bar
	ImGui::SetNextWindowSizeConstraints(ImVec2(0.0f, 0.0f), ImVec2(10000.0f, 0.75f * ImGui::GetMainViewport()->Size.y));
	ImGui::BeginChild("Tree", ImVec2(0.0f, 0.0f), ImGuiChildFlags_AutoResizeY);
	showNode(*scene);
	ImGui::EndChild();
	ImGui::End();
	ImGui::PopFont();
}

// An empty square that is filled later with a 3D model
static void addItemView(std::vector<ItemView>& views, int item)
{
	ImVec2 place = ImGui::GetItemRectMin();
	ImVec2 size = ImGui::GetItemRectSize();
	float pixels = ImGui::GetIO().DisplayFramebufferScale.x;		// 2 on some Mac screens, else 1
	views.push_back({ item, place.x * pixels, place.y * pixels, size.x * pixels });
}

// The left side has all the items, the right side has the chosen one to look at, to hold and to use
static void drawInventory(std::vector<ItemView>& views)
{
	static int chosen = NO_ITEM;
	if (!hasItem(chosen))
		chosen = inventory.empty() ? NO_ITEM : inventory.front();

	beginWindow("Inventory", 1.0f, 1.0f, 870.0f);		// beside the task, because it shows the recipe
	showTitle("Inventory", 34.0f);
	float slot = 92.0f * getScale();
	float space = ImGui::GetStyle().ItemSpacing.x;

	ImGui::BeginChild("Items", ImVec2(5.0f * slot + 5.0f * space, 4.7f * slot));
	if (inventory.empty())
		ImGui::TextWrapped("Empty. The things you find on the island will be here.");
	for (size_t i = 0; i < inventory.size(); i++)
	{
		int item = inventory[i];
		if (i % 5 != 0)
			ImGui::SameLine();
		ImGui::PushStyleColor(ImGuiCol_Button, item == chosen ? ImVec4(0.55f, 0.38f, 0.16f, 1.0f) : ImVec4(0.30f, 0.19f, 0.12f, 1.0f));
		if (ImGui::Button((std::string("##") + ITEMS[item].name).c_str(), ImVec2(slot, slot)))
			chosen = item;
		addItemView(views, item);
		ImGui::PopStyleColor();
	}
	ImGui::EndChild();
	ImGui::SameLine();

	ImGui::BeginChild("Chosen", ImVec2(0.0f, 4.7f * slot));
	if (chosen != NO_ITEM)
	{
		float size = std::min(2.4f * slot, ImGui::GetContentRegionAvail().x);
		ImGui::Dummy(ImVec2(size, size));
		addItemView(views, chosen);
		showTitle(ITEMS[chosen].name, 26.0f);
		ImGui::TextWrapped("%s", ITEMS[chosen].description);

		float half = (ImGui::GetContentRegionAvail().x - space) / 2.0f;
		if (ImGui::Button(heldItem == chosen ? "Put away" : "Hold", ImVec2(half, 0.0f)))
			holdItem(heldItem == chosen ? NO_ITEM : chosen);
		ImGui::SameLine();
		if (ImGui::Button("Use", ImVec2(half, 0.0f)))
		{
			gameState = currentTask == TASK_RECIPE ? INVENTORY : PLAYING;		// first, because the last ingredient changes the state again
			useItem(chosen);
		}
	}
	ImGui::EndChild();

	if (wideButton("Close (I)"))
		gameState = PLAYING;
	ImGui::End();
}

static void drawPauseWindow()
{
	beginWindow("Paused", 0.5f, 0.5f, 620.0f);
	showTitle("Paused", 38.0f);
	if (wideButton("Continue"))
		gameState = PLAYING;
	if (wideButton("Back to the last checkpoint"))
		loadCheckpoint();
	if (wideButton("Save game"))
		saveGame();
	if (wideButton("Load game"))
		loadGame();
	if (wideButton("Main menu"))
		gameState = MENU;
	if (wideButton("Quit"))
		quitGame();
	ImGui::Separator();
	showControls();
	ImGui::End();
}

static void drawLostWindow()
{
	beginWindow("Lost", 0.5f, 0.5f, 620.0f);
	showTitle("ELIMINATED!", 44.0f);
	ImGui::TextWrapped("You have no hearts left. The Boat of Losers is waiting for you at the dock.");
	if (wideButton("Try again from the last checkpoint"))
		loadCheckpoint();
	if (wideButton("Load game"))
		loadGame();
	if (wideButton("Main menu (Enter)"))
		gameState = MENU;
	ImGui::End();
}

static void drawWonWindow()
{
	beginWindow("Won", 0.5f, 0.5f, 760.0f);
	showTitle("TOTAL DRAMA ISLAND CHAMPION!", 40.0f);
	ImGui::TextWrapped("Chef tastes the dish. He looks for something to complain about... and finds nothing. \"Not bad, maggot. You pass.\"\n\n"
		"Then Chris jumps in, as dramatic as always:\n"
		"\"Well, well, well! You survived the beach, collected the flags, made it through Chef's obstacles, and somehow even managed to impress him! "
		"I guess there's only one thing left to say... %s, you are the Total Drama Island Champion!\"", character == GWEN ? "Gwen" : "Duncan");
	ImGui::Separator();
	ImGui::Text("Time: %d:%02d", (int)gameTime / 60, (int)gameTime % 60);
	ImGui::Text("Marshmallows: %d of %d", marshmallows, allMarshmallows);
	showTitle((std::string("Rank: ") + getRank()).c_str(), 34.0f);
	if (wideButton("Main menu (Enter)"))
		gameState = MENU;
	ImGui::End();
}

void drawGui()
{
	std::vector<ItemView> itemViews;

	switch (gameState)
	{
	case MENU:
		drawMenu();
		drawMessage();
		break;
	case LOADING:
		drawLoadingScreen();
		break;
	case STORY:
		drawInfoWindow();
		drawStory();
		drawMessage();
		break;
	case PLAYING:
		drawMarker();
		drawInfoWindow();
		drawTaskWindow();
		drawHint();
		drawMessage();
		break;
	case INVENTORY:
		drawInfoWindow();
		drawTaskWindow();
		drawInventory(itemViews);
		drawMessage();
		break;
	case PAUSED:
		drawInfoWindow();
		drawPauseWindow();
		drawMessage();
		break;
	case LOST:
		drawInfoWindow();
		drawLostWindow();
		drawMessage();
		break;
	case WON:
		drawInfoWindow();
		drawWonWindow();
		break;
	}

	ImGui::Render();
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
	drawItems(itemViews);
}
