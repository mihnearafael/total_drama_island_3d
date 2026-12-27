#include "physics.hpp"

#include "../Game/game.hpp"
#include "../Scene/scene.hpp"
#include "../Scene/terrain.hpp"

static const float GRAVITY = -20.0f;
static const float MAX_FALL_SPEED = -30.0f;
static const float BODY_HALF_WIDTH = 0.4f;
static const float BODY_HEIGHT = 1.8f;
static const float STEP_HEIGHT = 0.3f;		// lower things are climbed without a jump
static const float ISLAND_RADIUS = 68.0f;	// here the mountains are too steep to go on
static const float GAP = 0.001f;			// a body stops just before it touches an obstacle

std::vector<Box> obstacles;

// Two boxes overlap when they overlap on all three axes
bool overlaps(const Box& a, const Box& b)
{
	return a.min.x < b.max.x && a.max.x > b.min.x
		&& a.min.y < b.max.y && a.max.y > b.min.y
		&& a.min.z < b.max.z && a.max.z > b.min.z;
}

Box getBodyBox(glm::vec3 position)
{
	glm::vec3 half(BODY_HALF_WIDTH, 0.0f, BODY_HALF_WIDTH);
	return { position - half, position + half + glm::vec3(0.0f, BODY_HEIGHT, 0.0f), false };
}

float getGroundHeight(float x, float z)
{
	return currentScene == CAMP ? getTerrainHeight(x, z) : 0.0f;
}

// The smallest box around the model, after the object was moved, turned and scaled
static Box getObjectBox(const Node& node)
{
	glm::mat4 matrix = node.getWorldMatrix();
	Box box = { glm::vec3(1000000.0f), glm::vec3(-1000000.0f), false };

	for (const Vertex& vertex : node.model->mesh->vertices)
	{
		glm::vec3 point = glm::vec3(matrix * glm::vec4(vertex.pos, 1.0f));
		box.min = glm::min(box.min, point);
		box.max = glm::max(box.max, point);
	}

	return box;
}

static void addObstacles(const Node& node)
{
	if (!node.visible)
		return;

	if (node.solid != WALK_THROUGH && node.model != nullptr && node.model->mesh != nullptr)
	{
		Box box = getObjectBox(node);

		if (node.solid == TRUNK)
		{
			// Only the thin middle of a tree or a pole
			glm::vec3 center = node.getWorldPosition();
			box.min = glm::vec3(center.x - 0.3f, box.min.y, center.z - 0.3f);
			box.max = glm::vec3(center.x + 0.3f, box.max.y, center.z + 0.3f);
		}
		obstacles.push_back(box);

		if (node.solid == WALL)
			obstacles.push_back({ glm::vec3(box.min.x, box.max.y, box.min.z), box.max + glm::vec3(0.0f, 10.0f, 0.0f), true });
	}

	for (const std::unique_ptr<Node>& child : node.children)
		addObstacles(*child);
}

void findObstacles()
{
	obstacles.clear();
	addObstacles(*scene);
}

// Would the head hit something above it if the feet were here?
static bool hitsHead(glm::vec3 feet)
{
	for (const Box& obstacle : obstacles)
		if (obstacle.min.y > feet.y && overlaps(getBodyBox(feet), obstacle))
			return true;

	return false;
}

// Moves the body along one axis (0 = Ox, 1 = Oy, 2 = Oz) and puts it back in front of what it hits
static void moveAlongAxis(int axis, glm::vec3& position, glm::vec3& velocity, bool& onGround, float dt)
{
	glm::vec3 oldPosition = position;
	float oldHeight = position.y;
	position[axis] += velocity[axis] * dt;

	// The border of the island is a circle
	if (axis != 1 && glm::length(glm::vec2(position.x, position.z)) > ISLAND_RADIUS)
		position = oldPosition;

	for (const Box& obstacle : obstacles)
	{
		if (!overlaps(getBodyBox(position), obstacle))
			continue;

		// The top is below the feet, or so low that it can be climbed like a stair. A stair needs room for the head
		bool canStandOnIt = obstacle.max.y - oldHeight < STEP_HEIGHT;
		if (axis != 1 && canStandOnIt)
			canStandOnIt = !hitsHead(glm::vec3(position.x, obstacle.max.y, position.z));

		if (axis == 1 && canStandOnIt)
		{
			position.y = obstacle.max.y;
			velocity.y = glm::max(velocity.y, 0.0f);
			onGround = velocity.y == 0.0f;
		}
		else if (axis == 1 && velocity.y > 0.0f && oldHeight + BODY_HEIGHT <= obstacle.min.y)
		{
			position.y = obstacle.min.y - BODY_HEIGHT - GAP;	// the head hits something
			velocity.y = 0.0f;
		}
		else if (axis != 1 && !canStandOnIt && velocity[axis] > 0.0f)
		{
			position[axis] = obstacle.min[axis] - BODY_HALF_WIDTH - GAP;
		}
		else if (axis != 1 && !canStandOnIt && velocity[axis] < 0.0f)
		{
			position[axis] = obstacle.max[axis] + BODY_HALF_WIDTH + GAP;
		}
	}
}

// Like in the 2D game: first the horizontal axes, then the vertical one, each corrected alone
void moveBody(glm::vec3& position, glm::vec3& velocity, bool& onGround, float dt)
{
	bool wasOnGround = onGround;
	onGround = false;
	velocity.y = glm::max(velocity.y + GRAVITY * dt, MAX_FALL_SPEED);

	moveAlongAxis(0, position, velocity, onGround, dt);
	moveAlongAxis(2, position, velocity, onGround, dt);
	moveAlongAxis(1, position, velocity, onGround, dt);

	// The ground. When walking downhill the body stays on the slope instead of falling in small jumps
	float ground = getGroundHeight(position.x, position.z);
	bool walksDownhill = wasOnGround && !onGround && velocity.y <= 0.0f && position.y < ground + 0.1f;
	if (position.y <= ground || walksDownhill)
	{
		position.y = ground;
		velocity.y = 0.0f;
		onGround = true;
	}
}

// Moves a small box forward in short steps until it is inside something
float getFreeDistance(glm::vec3 start, glm::vec3 direction, float length, float halfSize)
{
	for (float distance = 0.0f; distance < length; distance += 0.1f)
	{
		glm::vec3 point = start + direction * distance;
		Box box = { point - glm::vec3(halfSize), point + glm::vec3(halfSize), false };

		if (box.min.y < glm::max(getGroundHeight(point.x, point.z), WATER_LEVEL))
			return distance;

		for (const Box& obstacle : obstacles)
			if (!obstacle.invisible && overlaps(box, obstacle))
				return distance;
	}

	return length;
}
