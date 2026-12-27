#include "physics.hpp"

#include <cmath>
#include <memory>

#include "../Game/game.hpp"
#include "../Scene/scene.hpp"
#include "../Scene/terrain.hpp"
#include "octree.hpp"

static const float GRAVITY = -20.0f;
static const float MAX_FALL_SPEED = -30.0f;
static const float BODY_HEIGHT = 1.8f;
static const float BODY_RADIUS = 0.4f;
static const float STEP_HEIGHT = 0.3f;		// lower things are climbed without a jump
static const float FOOT_LENGTH = 0.15f;
static const float STEEP_NORMAL = 0.57f;	// if the normal of a surface points up less than this (over 55 degrees), nobody can stand on it
static const float SMALL_OVERLAP = 0.02f;	// so small that nobody can see it
static const float LONGEST_PUSH = 0.2f;		// how far a moving object can push the body in one step

// The body is made of three balls. These are the heights of their centers: the lowest ball ends where a step ends, the highest at the top of the head
static const float BALLS[] = { 0.7f, 1.05f, 1.4f };

static const Box WORLD = { glm::vec3(-320.0f), glm::vec3(320.0f) };

static std::unique_ptr<Octree> octree;				// the triangles of everything that stands still
static std::vector<const Node*> movingObjects;		// the triangles of these are different in every step

static void collectObstacles(const Node& node, std::vector<Triangle>& triangles)
{
	if (!node.visible)
		return;

	if (node.solid == SOLID)
		addTriangles(node, WORLD, triangles);
	else if (node.solid == MOVING)
		movingObjects.push_back(&node);

	for (const std::unique_ptr<Node>& child : node.children)
		collectObstacles(*child, triangles);
}

void findObstacles()
{
	std::vector<Triangle> triangles;
	movingObjects.clear();
	collectObstacles(*scene, triangles);
	octree.reset();		// first free the old one
	octree = std::make_unique<Octree>(WORLD, triangles);
}

float getGroundHeight(float x, float z)
{
	return currentScene == CAMP ? getTerrainHeight(x, z) : 0.0f;
}

static Box getBoxAround(glm::vec3 center, float radius)
{
	return { center - glm::vec3(radius), center + glm::vec3(radius) };
}

// The space that a body can reach in one step
static Box getBodyBox(glm::vec3 position)
{
	return { position - glm::vec3(0.8f, 0.5f, 0.8f), position + glm::vec3(0.8f, BODY_HEIGHT + 0.5f, 0.8f) };
}

// How deep the balls of the body are inside things that stand still
static float getOverlap(glm::vec3 position, const std::vector<Triangle>& triangles)
{
	float overlap = 0.0f;

	for (float height : BALLS)
	{
		glm::vec3 center = position + glm::vec3(0.0f, height, 0.0f);
		for (const Triangle& triangle : triangles)
			if (!triangle.isMoving && overlaps(triangle.box, getBoxAround(center, BODY_RADIUS)))
				overlap = glm::max(overlap, BODY_RADIUS - glm::distance(center, getClosestPoint(triangle, center)));
	}

	return overlap;
}

float getOverlap(glm::vec3 position)
{
	std::vector<Triangle> triangles;
	octree->find(getBodyBox(position), triangles);
	return getOverlap(position, triangles);
}

// Moves the body sideways, away from a triangle that one of its balls touches. Returns false if none of them touches it
static bool pushAway(glm::vec3& position, const Triangle& triangle)
{
	bool wasPushed = false;

	for (float height : BALLS)
	{
		glm::vec3 center = position + glm::vec3(0.0f, height, 0.0f);
		if (!overlaps(triangle.box, getBoxAround(center, BODY_RADIUS)))
			continue;

		glm::vec3 difference = center - getClosestPoint(triangle, center);
		float sideways = glm::length(glm::vec2(difference.x, difference.z));
		if (glm::length(difference) >= BODY_RADIUS || sideways < 0.0001f)
			continue;

		// Something flat that just touches the top of the ball does not push it to the side
		if (-difference.y > BODY_RADIUS - SMALL_OVERLAP)
			continue;

		// Pythagoras: if the closest point is this much higher or lower than the center, the ball needs less space sideways
		float needed = std::sqrt(BODY_RADIUS * BODY_RADIUS - difference.y * difference.y) + 0.0001f;
		position.x += difference.x / sideways * (needed - sideways);
		position.z += difference.z / sideways * (needed - sideways);
		wasPushed = true;
	}

	return wasPushed;
}

// The way out of one triangle can end in another one, for example in a corner, so this looks at all of them up to 4 times
static void pushOut(glm::vec3& position, const std::vector<Triangle>& triangles)
{
	bool wasPushed = true;
	for (int round = 0; round < 4 && wasPushed; round++)
	{
		wasPushed = false;
		for (const Triangle& triangle : triangles)
			if (pushAway(position, triangle))
				wasPushed = true;
	}
}

// The highest surface at x, z on which somebody can stand and which is not above the limit
static float getSurface(float x, float z, float limit, const std::vector<Triangle>& triangles)
{
	float surface = getGroundHeight(x, z);
	float height;

	for (const Triangle& triangle : triangles)
		if (std::abs(triangle.normal.y) > STEEP_NORMAL && getHeightAt(triangle, x, z, height) && height < limit)
			surface = glm::max(surface, height);

	return surface;
}

bool isOnStillGround(glm::vec3 position)
{
	std::vector<Triangle> triangles;
	octree->find(getBodyBox(position), triangles);
	return getSurface(position.x, position.z, position.y + 0.1f, triangles) > position.y - 0.1f;
}

// The surface under the middle of the body. At an edge or over a small gap one foot is enough, but a foot does not lift the body
static float getFloor(glm::vec3 position, float oldHeight, const std::vector<Triangle>& triangles)
{
	float floor = getSurface(position.x, position.z, position.y + STEP_HEIGHT, triangles);
	if (floor > position.y - 0.05f)
		return floor;

	float limit = oldHeight + 0.01f;
	for (glm::vec2 foot : { glm::vec2(1.0f, 0.0f), glm::vec2(-1.0f, 0.0f), glm::vec2(0.0f, 1.0f), glm::vec2(0.0f, -1.0f) })
	{
		float surface = getSurface(position.x + FOOT_LENGTH * foot.x, position.z + FOOT_LENGTH * foot.y, limit, triangles);
		if (surface < limit)
			floor = glm::max(floor, surface);
	}

	return floor;
}

// The lowest surface above the knees
static float getCeiling(glm::vec3 position, const std::vector<Triangle>& triangles)
{
	float ceiling = 1000.0f;
	float height;

	for (const Triangle& triangle : triangles)
		if (getHeightAt(triangle, position.x, position.z, height) && height > position.y + STEP_HEIGHT)
			ceiling = glm::min(ceiling, height);

	return ceiling;
}

// Moves the body to a new place, or next to it if one of the walls is in the way. Returns false if there is no room
static bool goTo(glm::vec3 place, glm::vec3& position, glm::vec3& velocity, bool& onGround, const std::vector<Triangle>& walls, const std::vector<Triangle>& triangles)
{
	// Only the triangles close to the body are known, so nothing can push it farther than a little
	glm::vec3 wanted = place;
	pushOut(place, walls);
	float push = glm::distance(place, wanted);
	if (push > LONGEST_PUSH)
		place = wanted + (place - wanted) * (LONGEST_PUSH / push);

	// The head stops at the ceiling
	float highest = getCeiling(place, triangles) - BODY_HEIGHT - 0.001f;
	bool hitsHead = velocity.y > 0.0f && place.y > highest;
	if (hitsHead)
		place.y = highest;

	// The feet stop on the floor. When walking downhill the body stays on the slope instead of falling in small jumps
	float floor = getFloor(place, position.y, triangles);
	bool isLanding = velocity.y <= 0.0f && place.y < floor + (onGround ? 0.1f : 0.0f);
	if (isLanding || place.y < floor)
		place.y = floor;

	// Never deeper inside something than before. Things that move do not count, otherwise they could trap the body
	float overlap = getOverlap(place, triangles);
	if (overlap > SMALL_OVERLAP && overlap > getOverlap(position, triangles))
		return false;

	position = place;
	onGround = isLanding;
	if (isLanding || hitsHead)
		velocity.y = 0.0f;
	return true;
}

void moveBody(glm::vec3& position, glm::vec3& velocity, bool& onGround, float dt)
{
	std::vector<Triangle> triangles;
	octree->find(getBodyBox(position), triangles);
	std::vector<Triangle> stillTriangles = triangles;
	for (const Node* node : movingObjects)
		if (node->visible)
			addTriangles(*node, getBodyBox(position), triangles);

	velocity.y = glm::max(velocity.y + GRAVITY * dt, MAX_FALL_SPEED);
	glm::vec3 way = velocity * dt;

	if (goTo(position + way, position, velocity, onGround, triangles, triangles))
		return;

	// In a narrow place every push leads into the next wall, but the straight way can be free. Not next to things that move, because
	// goTo() alone does not stop the body there
	const std::vector<Triangle> noPush;
	bool isNearMovingThing = triangles.size() > stillTriangles.size();
	if (!isNearMovingThing && goTo(position + way, position, velocity, onGround, noPush, triangles))
		return;

	// If there is no room for the whole way, go only up or down
	glm::vec3 below = position + glm::vec3(0.0f, way.y, 0.0f);
	if (goTo(below, position, velocity, onGround, triangles, triangles))
		return;

	// Something that moves presses the body against something still. It cannot hold the body in the air
	if (goTo(below, position, velocity, onGround, stillTriangles, triangles))
		return;
	if (goTo(below, position, velocity, onGround, noPush, triangles))
		return;

	// No room there either, so the things around hold the body. It can still jump
	onGround = velocity.y <= 0.0f;
	velocity.y = 0.0f;
}

bool touchesObject(glm::vec3 position, const Node& node, glm::vec3& place)
{
	std::vector<Triangle> triangles;
	addTriangles(node, getBodyBox(position), triangles);

	// Solid things cannot come closer than the radius of the body, so there a little more is enough.
	// The legs count too: one more ball stands on the ground
	float radius = node.solid == WALK_THROUGH ? 0.3f : BODY_RADIUS + SMALL_OVERLAP;
	for (float height : { radius, BALLS[0], BALLS[1], BALLS[2] })
	{
		glm::vec3 center = position + glm::vec3(0.0f, height, 0.0f);
		for (const Triangle& triangle : triangles)
		{
			place = getClosestPoint(triangle, center);
			if (glm::distance(center, place) < radius)
				return true;
		}
	}

	return false;
}

// How much space is around a point? It looks only as far as the longest distance
static float getSpace(glm::vec3 point, float longest)
{
	std::vector<Triangle> triangles;
	octree->find(getBoxAround(point, longest), triangles);

	float space = glm::min(longest, point.y - glm::max(getGroundHeight(point.x, point.z), WATER_LEVEL));
	for (const Triangle& triangle : triangles)
		space = glm::min(space, glm::distance(point, getClosestPoint(triangle, point)));

	return space;
}

// If the space around the ball is larger than the ball, it can go that much further without meeting anything
float getFreeDistance(glm::vec3 start, glm::vec3 direction, float length, float radius)
{
	float distance = 0.0f;
	while (distance < length)
	{
		float space = getSpace(start + direction * distance, radius + 0.5f);
		if (space < radius)
			return distance;

		distance += glm::max(space - radius, 0.05f);
	}

	return length;
}
