#include "triangle.hpp"

#include <algorithm>
#include <cmath>

// Two boxes overlap when they overlap on all three axes. Boxes that only touch count too, because a flat triangle has a flat box
bool overlaps(const Box& a, const Box& b)
{
	return a.min.x <= b.max.x && a.max.x >= b.min.x
		&& a.min.y <= b.max.y && a.max.y >= b.min.y
		&& a.min.z <= b.max.z && a.max.z >= b.min.z;
}

// A quick test for objects that are far away: is a ball around the whole object near the place?
static bool isAround(const Node& node, const glm::mat4& matrix, const Box& place)
{
	float size = std::max({ glm::length(matrix[0]), glm::length(matrix[1]), glm::length(matrix[2]) });
	glm::vec3 center = glm::vec3(matrix[3]);
	glm::vec3 radius(node.model->radius * size);
	return overlaps({ center - radius, center + radius }, place);
}

void addTriangles(const Node& node, const Box& place, std::vector<Triangle>& triangles)
{
	if (node.model == nullptr || node.model->mesh == nullptr)
		return;

	glm::mat4 matrix = node.getWorldMatrix();
	if (!isAround(node, matrix, place))
		return;

	// Every three indices are the corners of one triangle
	const Mesh& mesh = *node.model->mesh;
	for (size_t i = 0; i + 2 < mesh.indices.size(); i += 3)
	{
		glm::vec3 a = glm::vec3(matrix * glm::vec4(mesh.vertices[mesh.indices[i]].pos, 1.0f));
		glm::vec3 b = glm::vec3(matrix * glm::vec4(mesh.vertices[mesh.indices[i + 1]].pos, 1.0f));
		glm::vec3 c = glm::vec3(matrix * glm::vec4(mesh.vertices[mesh.indices[i + 2]].pos, 1.0f));
		Box box = { glm::min(a, glm::min(b, c)), glm::max(a, glm::max(b, c)) };

		// The cross product of two sides is perpendicular to the triangle. A triangle without a surface has none
		glm::vec3 normal = glm::cross(b - a, c - a);
		if (overlaps(box, place) && glm::length(normal) > 0.000001f)
			triangles.push_back({ a, b, c, glm::normalize(normal), box, node.solid == MOVING });
	}
}

// The point of the line from a to b that is closest to another point: t goes from 0 at a to 1 at b
static glm::vec3 getClosestPointOnLine(glm::vec3 a, glm::vec3 b, glm::vec3 point)
{
	float t = glm::dot(point - a, b - a) / glm::dot(b - a, b - a);
	return a + glm::clamp(t, 0.0f, 1.0f) * (b - a);
}

glm::vec3 getClosestPoint(const Triangle& triangle, glm::vec3 point)
{
	const glm::vec3& a = triangle.a;
	const glm::vec3& b = triangle.b;
	const glm::vec3& c = triangle.c;

	// Go straight to the plane of the triangle. The new point is inside if it is on the inner side of all three edges
	glm::vec3 onPlane = point - triangle.normal * glm::dot(point - a, triangle.normal);
	if (glm::dot(glm::cross(b - a, onPlane - a), triangle.normal) >= 0.0f
		&& glm::dot(glm::cross(c - b, onPlane - b), triangle.normal) >= 0.0f
		&& glm::dot(glm::cross(a - c, onPlane - c), triangle.normal) >= 0.0f)
		return onPlane;

	// Otherwise the closest point is on one of the edges
	glm::vec3 closest = getClosestPointOnLine(a, b, point);
	for (glm::vec3 other : { getClosestPointOnLine(b, c, point), getClosestPointOnLine(c, a, point) })
		if (glm::distance(other, point) < glm::distance(closest, point))
			closest = other;

	return closest;
}

// Seen from above, on which side of the line from a to b is the point? The sign is the answer
static float getSide(glm::vec3 a, glm::vec3 b, float x, float z)
{
	return (b.x - a.x) * (z - a.z) - (b.z - a.z) * (x - a.x);
}

bool getHeightAt(const Triangle& triangle, float x, float z, float& height)
{
	const glm::vec3& a = triangle.a;
	const glm::vec3& normal = triangle.normal;

	// Seen from above, a vertical triangle is only a line
	if (std::abs(normal.y) < 0.001f)
		return false;

	// The point is inside if it is on the same side of all three edges
	float ab = getSide(a, triangle.b, x, z);
	float bc = getSide(triangle.b, triangle.c, x, z);
	float ca = getSide(triangle.c, a, x, z);
	if (std::min({ ab, bc, ca }) < 0.0f && std::max({ ab, bc, ca }) > 0.0f)
		return false;

	// All points p of the plane have dot(normal, p - a) = 0, and here only the height of p is unknown
	height = a.y - (normal.x * (x - a.x) + normal.z * (z - a.z)) / normal.y;
	return true;
}
