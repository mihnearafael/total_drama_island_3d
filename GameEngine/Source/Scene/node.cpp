#include "node.hpp"

#include <algorithm>

#include "glm/gtc/matrix_transform.hpp"

// Adds an empty object below this one
Node* Node::addChild(const std::string& childName)
{
	children.push_back(std::make_unique<Node>());
	children.back()->name = childName;
	children.back()->parent = this;
	return children.back().get();
}

// Looks for a name in this object and in everything below it
Node* Node::find(const std::string& searchedName)
{
	if (name == searchedName)
		return this;

	for (std::unique_ptr<Node>& child : children)
	{
		Node* found = child->find(searchedName);
		if (found != nullptr)
			return found;
	}

	return nullptr;
}

// Lab 5: the point is first scaled, then rotated, then moved (read from the last line up)
glm::mat4 Node::getLocalMatrix() const
{
	glm::mat4 matrix = glm::translate(glm::mat4(1.0f), position);
	matrix = glm::rotate(matrix, rotation.y, glm::vec3(0.0f, 1.0f, 0.0f));
	matrix = glm::rotate(matrix, rotation.x, glm::vec3(1.0f, 0.0f, 0.0f));
	matrix = glm::rotate(matrix, rotation.z, glm::vec3(0.0f, 0.0f, 1.0f));
	return glm::scale(matrix, scale);
}

// The matrix of the parent comes first, so a child follows everything its parent does
glm::mat4 Node::getWorldMatrix() const
{
	if (parent == nullptr)
		return getLocalMatrix();

	return parent->getWorldMatrix() * getLocalMatrix();
}

// The last column of a matrix is where the center of the object lands
glm::vec3 Node::getWorldPosition() const
{
	return glm::vec3(getWorldMatrix()[3]);
}

float getLargestScale(const glm::mat4& matrix)
{
	return std::max({ glm::length(glm::vec3(matrix[0])), glm::length(glm::vec3(matrix[1])), glm::length(glm::vec3(matrix[2])) });
}
