#pragma once

#include <string>
#include <vector>

#include "../Scene/node.hpp"

// The six tasks, always in this order
enum Task { TASK_RED_FLAG, TASK_BLUE_FLAG, TASK_GOLDEN_FLAG, TASK_CABIN, TASK_INGREDIENTS, TASK_RECIPE, TASKS_DONE };

extern int currentTask;
extern bool doorOpen;
extern std::vector<int> recipe;		// the ingredients in the order in which Chef wants them
extern int placedIngredients;		// how many of them are already on the table

// What somebody says at the bottom of the screen
extern std::string messageSpeaker;
extern std::string messageText;
extern float messageTime;
void showMessage(const std::string& speaker, const std::string& text);

// Prepares the first task of a scene
void startTasks(int sceneNumber);
void updateTasks(float dt);

// Texts for the screen
const char* getTaskTitle();
std::string getTaskText();
std::string getHint();				// what the player can do right here, empty if nothing

// The place of the current task, or nullptr if it must be searched
Node* getTaskTarget();

// The keys and buttons: E = take what is near or use what is in the hand
void interact();
void useItem(int item);
