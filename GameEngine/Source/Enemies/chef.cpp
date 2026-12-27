#include "chef.hpp"

#include <algorithm>
#include <cmath>
#include <queue>

#include "../Game/game.hpp"
#include "../Player/player.hpp"
#include "../Scene/character.hpp"
#include "../Scene/scene.hpp"
#include "../Tasks/tasks.hpp"

static const float CHEF_SPEED = 3.0f;
static const float TOUCH_DISTANCE = 1.3f;	// large enough that the boxes of Chef and the player never overlap
static const float LADLE_HEIGHT = 2.0f;		// higher he cannot reach
static const float WAIT_TIME = 2.0f;
static const glm::vec3 PLACE_AT_TABLE(0.5f, 0.0f, -3.5f);	// here he waits for the recipe

// The floor of the kitchen as a grid of squares, 1 x 1 each
static const int COLUMNS = 24;
static const int ROWS = 18;
static bool isFree[COLUMNS][ROWS];
static const int UNREACHED = 1000;
static int steps[COLUMNS][ROWS];		// how many squares away from the goal

float chefWaitTime = 0.0f;

static Node* chef = nullptr;
static Node* nextPlace = nullptr;		// where he walks to now. An empty object, so it is saved with the scene
static float stepPhase = 0.0f;

static glm::vec3 getSquareCenter(int column, int row)
{
	return glm::vec3(column - COLUMNS / 2 + 0.5f, 0.0f, row - ROWS / 2 + 0.5f);
}

static float getGroundDistance(glm::vec3 a, glm::vec3 b)
{
	return glm::length(glm::vec2(a.x - b.x, a.z - b.z));
}

void createChef(glm::vec3 position)
{
	chef = enemies->addChild("Chef");
	chef->position = position;
	chef->scale = glm::vec3(1.2f);
	buildCharacter(chef, "chef", "hat_chef");
	addObject(chef->find("RightArm"), "Ladle", "ladle", "kitchen", glm::vec3(0.0f, -0.5f, 0.05f))->rotation.x = 90.0f;

	nextPlace = enemies->addChild("Chef_NextPlace");
	nextPlace->position = position;
	chefWaitTime = 0.0f;
}

// Nobody can walk through Chef, but he does not stop the camera
static Box getChefBox()
{
	Box box = getBodyBox(chef->position);
	box.invisible = true;
	return box;
}

void findFreeSquares()
{
	for (int column = 0; column < COLUMNS; column++)
	{
		for (int row = 0; row < ROWS; row++)
		{
			Box body = getBodyBox(getSquareCenter(column, row) + glm::vec3(0.0f, 0.05f, 0.0f));
			isFree[column][row] = true;
			for (const Box& obstacle : obstacles)
				if (overlaps(body, obstacle))
					isFree[column][row] = false;
		}
	}

	obstacles.push_back(getChefBox());		// always the last one
}

static bool canStandOn(int column, int row)
{
	return column >= 0 && column < COLUMNS && row >= 0 && row < ROWS && isFree[column][row];
}

// Diagonal steps need both corners free, so he does not walk through the corner of a table
static bool canStep(glm::ivec2 from, int column, int row)
{
	return canStandOn(column, row) && canStandOn(column, from.y) && canStandOn(from.x, row);
}

// The player can also stand between the squares, close to the furniture, so look for the closest free one
static glm::ivec2 getClosestFreeSquare(glm::vec3 place)
{
	glm::ivec2 closest(0, 0);
	float shortest = 1000.0f;

	for (int column = 0; column < COLUMNS; column++)
	{
		for (int row = 0; row < ROWS; row++)
		{
			float distance = getGroundDistance(getSquareCenter(column, row), place);
			if (isFree[column][row] && distance < shortest)
			{
				shortest = distance;
				closest = glm::ivec2(column, row);
			}
		}
	}

	return closest;
}

// Breadth-first search: like a wave that starts at the goal, each square gets one step more than the square before it
static void countSteps(glm::ivec2 goal)
{
	for (int column = 0; column < COLUMNS; column++)
		for (int row = 0; row < ROWS; row++)
			steps[column][row] = UNREACHED;

	std::queue<glm::ivec2> wave;
	steps[goal.x][goal.y] = 0;
	wave.push(goal);

	while (!wave.empty())
	{
		glm::ivec2 square = wave.front();
		wave.pop();

		for (int column = square.x - 1; column <= square.x + 1; column++)
		{
			for (int row = square.y - 1; row <= square.y + 1; row++)
			{
				if (canStep(square, column, row) && steps[column][row] == UNREACHED)
				{
					steps[column][row] = steps[square.x][square.y] + 1;
					wave.push(glm::ivec2(column, row));
				}
			}
		}
	}
}

// First the middle of his own square, then the neighbour square that is closest to the goal
static glm::vec3 chooseNextPlace(glm::vec3 goal)
{
	countSteps(getClosestFreeSquare(goal));

	glm::ivec2 square = getClosestFreeSquare(chef->position);
	glm::vec3 best = getSquareCenter(square.x, square.y);
	if (getGroundDistance(chef->position, best) > 0.05f)
		return best;

	int fewestSteps = steps[square.x][square.y];
	for (int column = square.x - 1; column <= square.x + 1; column++)
	{
		for (int row = square.y - 1; row <= square.y + 1; row++)
		{
			if (canStep(square, column, row) && steps[column][row] < fewestSteps)
			{
				fewestSteps = steps[column][row];
				best = getSquareCenter(column, row);
			}
		}
	}

	return best;
}

static void walkTo(glm::vec3 place, float dt)
{
	glm::vec3 way = place - chef->position;
	float distance = glm::length(way);
	float step = CHEF_SPEED * getDifficulty() * dt;

	if (distance > 0.001f)
	{
		chef->position += way / distance * std::min(step, distance);
		chef->rotation.y = glm::degrees(std::atan2(way.x, way.z));
	}

	stepPhase += 6.0f * dt;
	animateWalk(chef, stepPhase, 0.8f);
}

// Stands still. Right after a hit the ladle is up in the air
static void standStill()
{
	animateWalk(chef, 0.0f, 0.0f);
	if (chefWaitTime > WAIT_TIME - 0.5f)
		chef->find("RightArm")->rotation.x = -150.0f;
}

void updateChef(float dt)
{
	chefWaitTime = std::max(0.0f, chefWaitTime - dt);

	// He stops in front of the player and hits with the ladle. In the last task he only waits for the recipe
	bool waitsForRecipe = currentTask == TASK_RECIPE;
	glm::vec3 place = player.node->position;
	bool isClose = place.y < LADLE_HEIGHT && getGroundDistance(chef->position, place) < TOUCH_DISTANCE;

	if (isClose && !waitsForRecipe && player.invulnerableTime <= 0.0f)
	{
		hurtPlayer(0.5f);
		chefWaitTime = WAIT_TIME;
	}

	glm::vec3 goal = waitsForRecipe ? PLACE_AT_TABLE : glm::vec3(place.x, 0.0f, place.z);
	float distance = getGroundDistance(chef->position, goal);

	if (isClose || chefWaitTime > 0.0f || distance < 0.05f)
	{
		standStill();
		return;
	}

	// If nothing is between him and the goal he goes straight to it, otherwise from square to square
	glm::vec3 direction = (goal - chef->position) / distance;
	if (getFreeDistance(chef->position + glm::vec3(0.0f, 0.6f, 0.0f), direction, distance, 0.4f) >= distance)
		nextPlace->position = goal;
	else if (getGroundDistance(chef->position, nextPlace->position) < 0.05f)
		nextPlace->position = chooseNextPlace(goal);

	walkTo(nextPlace->position, dt);
	obstacles.back() = getChefBox();
}
