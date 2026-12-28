#include "world.hpp"
#include <algorithm>
#include <cmath>
#include "Game/game.hpp"
#include "Physics/physics.hpp"
#include "Scene/scene.hpp"

static const float CELL = 2.0f;
static const int SIZE = 330;
static std::vector<Triangle> still;
static std::vector<const Node*> moving;
static std::vector<std::vector<int>> cells;
static std::vector<int> lastSeen;
static int search = 0;

static int cellOf(float x) { return glm::clamp((int)std::floor(x / CELL) + SIZE / 2, 0, SIZE - 1); }

static void collect(const Node& node)
{
	if (!node.visible) return;
	if (node.solid == SOLID) addTriangles(node, { glm::vec3(-10000), glm::vec3(10000) }, still);
	if (node.solid == MOVING) moving.push_back(&node);
	for (auto& child : node.children) collect(*child);
}

void readWorld()
{
	still.clear(); moving.clear();
	cells.assign(SIZE * SIZE, {});
	collect(*scene);
	lastSeen.assign(still.size(), 0); search = 0;
	for (size_t i = 0; i < still.size(); i++)
		for (int x = cellOf(still[i].box.min.x); x <= cellOf(still[i].box.max.x); x++)
			for (int z = cellOf(still[i].box.min.z); z <= cellOf(still[i].box.max.z); z++)
				cells[x * SIZE + z].push_back((int)i);
}

const std::vector<Triangle>& allTriangles() { return still; }

std::vector<const Triangle*> trianglesNear(glm::vec3 low, glm::vec3 high)
{
	std::vector<const Triangle*> found;
	search++;
	for (int x = cellOf(low.x); x <= cellOf(high.x); x++)
		for (int z = cellOf(low.z); z <= cellOf(high.z); z++)
			for (int i : cells[x * SIZE + z])
			{
				const Triangle& t = still[i];
				if (lastSeen[i] == search) continue;
				lastSeen[i] = search;
				if (t.box.max.x < low.x || t.box.min.x > high.x || t.box.max.y < low.y || t.box.min.y > high.y || t.box.max.z < low.z || t.box.min.z > high.z) continue;
				found.push_back(&t);
			}
	return found;
}

// From the book "Real-Time Collision Detection" (Ericson), in double precision: the regions of the corners, the edges and the inside
float distanceTo(const Triangle& t, glm::vec3 point)
{
	glm::dvec3 a(t.a), b(t.b), c(t.c), p(point);
	glm::dvec3 ab = b - a, ac = c - a, ap = p - a;
	double d1 = glm::dot(ab, ap), d2 = glm::dot(ac, ap);
	if (d1 <= 0 && d2 <= 0) return (float)glm::length(p - a);
	glm::dvec3 bp = p - b;
	double d3 = glm::dot(ab, bp), d4 = glm::dot(ac, bp);
	if (d3 >= 0 && d4 <= d3) return (float)glm::length(p - b);
	double vc = d1 * d4 - d3 * d2;
	if (vc <= 0 && d1 >= 0 && d3 <= 0) return (float)glm::length(p - (a + d1 / (d1 - d3) * ab));
	glm::dvec3 cp = p - c;
	double d5 = glm::dot(ab, cp), d6 = glm::dot(ac, cp);
	if (d6 >= 0 && d5 <= d6) return (float)glm::length(p - c);
	double vb = d5 * d2 - d1 * d6;
	if (vb <= 0 && d2 >= 0 && d6 <= 0) return (float)glm::length(p - (a + d2 / (d2 - d6) * ac));
	double va = d3 * d6 - d5 * d4;
	if (va <= 0 && d4 - d3 >= 0 && d5 - d6 >= 0) return (float)glm::length(p - (b + (d4 - d3) / ((d4 - d3) + (d5 - d6)) * (c - b)));
	double all = va + vb + vc;
	return (float)glm::length(p - (a + ab * (vb / all) + ac * (vc / all)));
}

float spaceAround(glm::vec3 point, float longest)
{
	float space = longest;
	for (const Triangle* t : trianglesNear(point - glm::vec3(longest), point + glm::vec3(longest))) space = std::min(space, distanceTo(*t, point));
	return space;
}

bool isMovingThingNear(glm::vec3 point)
{
	std::vector<Triangle> triangles;
	for (const Node* node : moving) if (node->visible) addTriangles(*node, { point - glm::vec3(1.5f), point + glm::vec3(1.5f) }, triangles);
	for (const Triangle& t : triangles) if (distanceTo(t, point) < 1.5f) return true;
	return false;
}

float overlapAt(glm::vec3 p)
{
	float overlap = 0;
	for (float height : { 0.7f, 1.05f, 1.4f }) overlap = std::max(overlap, 0.4f - spaceAround(p + glm::vec3(0, height, 0), 0.4f));
	return overlap;
}

bool isFreePlace(glm::vec3 p) { return overlapAt(p) < 0.0001f; }

// Moeller and Trumbore: where does the line cross the plane, in the coordinates of the triangle?
bool goesThrough(glm::vec3 from, glm::vec3 to)
{
	glm::dvec3 way(to - from), start(from);
	if (glm::length(way) < 1e-6) return false;
	for (const Triangle* t : trianglesNear(glm::min(from, to), glm::max(from, to)))
	{
		glm::dvec3 ab(t->b - t->a), ac(t->c - t->a);
		glm::dvec3 h = glm::cross(way, ac);
		double det = glm::dot(ab, h);
		if (std::abs(det) < 1e-12) continue;
		glm::dvec3 s = start - glm::dvec3(t->a), q = glm::cross(s, ab);
		double u = glm::dot(s, h) / det, v = glm::dot(way, q) / det, k = glm::dot(ac, q) / det;
		if (u >= 0 && v >= 0 && u + v <= 1 && k >= 0 && k <= 1) return true;
	}
	return false;
}

// With the coordinates of the triangle seen from above
static float heightOf(const Triangle& t, float x, float z)
{
	double x1 = t.b.x - t.a.x, z1 = t.b.z - t.a.z, x2 = t.c.x - t.a.x, z2 = t.c.z - t.a.z, area = x1 * z2 - x2 * z1;
	if (std::abs(area) < 1e-9) return -1000;
	double u = ((x - t.a.x) * z2 - (z - t.a.z) * x2) / area, v = ((z - t.a.z) * x1 - (x - t.a.x) * z1) / area;
	if (u < -1e-6 || v < -1e-6 || u + v > 1 + 1e-6) return -1000;
	return (float)(t.a.y + u * (t.b.y - t.a.y) + v * (t.c.y - t.a.y));
}

float surfaceAt(glm::vec3 p, float above)
{
	float best = getGroundHeight(p.x, p.z), limit = p.y + above;
	auto look = [&](const Triangle& t) { float h = heightOf(t, p.x, p.z); if (h <= limit) best = std::max(best, h); };
	for (const Triangle* t : trianglesNear(glm::vec3(p.x, -100, p.z), glm::vec3(p.x, limit, p.z))) look(*t);
	std::vector<Triangle> fresh;
	for (const Node* node : moving) addTriangles(*node, { glm::vec3(p.x, -100, p.z), glm::vec3(p.x, limit, p.z) }, fresh);
	for (const Triangle& t : fresh) look(t);
	return best;
}
