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
static int steps[COLUMNS][ROWS];		// how many squares away from the goal, -1 = cannot be reached

float chefWaitTime = 0.0f;

static Node* chef = nullptr;
static Node* nextPlace = nullptr;		// where he walks to now. An empty object, so it is saved with the scene
static float stepPhase = 0.0f;

static glm::vec3 getSquareCenter(int column, int row)
{
	return glm::vec3(column - COLUMNS / 2 + 0.5f, 0.0f, row - ROWS / 2 + 0.5f);
}

static glm::ivec2 getSquare(glm::vec3 place)
{
	int column = (int)std::floor(place.x) + COLUMNS / 2;
	int row = (int)std::floor(place.z) + ROWS / 2;
	return glm::ivec2(glm::clamp(column, 0, COLUMNS - 1), glm::clamp(row, 0, ROWS - 1));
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

// Breadth-first search: like a wave that starts at the goal, each square gets one step more than the square before it
static void countSteps(glm::ivec2 goal)
{
	for (int column = 0; column < COLUMNS; column++)
		for (int row = 0; row < ROWS; row++)
			steps[column][row] = -1;

	std::queue<glm::ivec2> wave;
	steps[goal.x][goal.y] = 0;
	wave.push(goal);

	while (!wave.empty())
	{
		glm::ivec2 square = wave.front();
		wave.pop();

		for (int x = -1; x <= 1; x++)
		{
			for (int z = -1; z <= 1; z++)
			{
				int column = square.x + x;
				int row = square.y + z;

				// Diagonal steps only if both corners are free, so he does not walk through the corner of a table
				bool cornersFree = canStandOn(column, square.y) && canStandOn(square.x, row);
				if (canStandOn(column, row) && steps[column][row] == -1 && (x == 0 || z == 0 || cornersFree))
				{
					steps[column][row] = steps[square.x][square.y] + 1;
					wave.push(glm::ivec2(column, row));
				}
			}
		}
	}
}

// The neighbour square that is closest to the goal
static glm::vec3 chooseNextPlace(glm::vec3 goal)
{
	countSteps(getSquare(goal));

	glm::ivec2 square = getSquare(chef->position);
	glm::vec3 best = getSquareCenter(square.x, square.y);
	int fewestSteps = steps[square.x][square.y] == -1 ? 1000 : steps[square.x][square.y];

	for (int x = -1; x <= 1; x++)
	{
		for (int z = -1; z <= 1; z++)
		{
			int column = square.x + x;
			int row = square.y + z;
			bool cornersFree = x == 0 || z == 0 || (canStandOn(column, square.y) && canStandOn(square.x, row));

			if (canStandOn(column, row) && cornersFree && steps[column][row] != -1 && steps[column][row] < fewestSteps)
			{
				fewestSteps = steps[column][row];
				best = getSquareCenter(column, row);
			}
		}
	}

	return best;
}

static float getGroundDistance(glm::vec3 a, glm::vec3 b)
{
	return glm::length(glm::vec2(a.x - b.x, a.z - b.z));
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
	if (getFreeDistance(chef->position + glm::vec3(0.0f, 0.6f, 0.0f), direction, distance) >= distance)
		nextPlace->position = goal;
	else if (getGroundDistance(chef->position, nextPlace->position) < 0.05f)
		nextPlace->position = chooseNextPlace(goal);

	walkTo(nextPlace->position, dt);
	obstacles.back() = getChefBox();
}
