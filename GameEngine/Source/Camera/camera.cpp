#include "camera.hpp"

void Camera::translateFront(float speed)
{
	position += viewDirection * speed;
}

void Camera::translateBack(float speed)
{
	position -= viewDirection * speed;
}

void Camera::translateUp(float speed)
{
	position += up * speed;
}

void Camera::translateDown(float speed)
{
	position -= up * speed;
}

void Camera::translateLeft(float speed)
{
	position -= right * speed;
}

void Camera::translateRight(float speed)
{
	position += right * speed;
}

void Camera::rotateOx(float angle)
{
	viewDirection = glm::normalize(glm::vec3((glm::rotate(glm::mat4(1.0f), angle, right) * glm::vec4(viewDirection, 1))));
	up = glm::normalize(glm::cross(right, viewDirection));
	right = glm::cross(viewDirection, up);
}

// Lab 6: all three vectors turn around the vertical axis
void Camera::rotateOy(float angle)
{
	glm::mat4 rotation = glm::rotate(glm::mat4(1.0f), angle, glm::vec3(0.0f, 1.0f, 0.0f));
	viewDirection = glm::normalize(glm::vec3(rotation * glm::vec4(viewDirection, 1.0f)));
	up = glm::normalize(glm::vec3(rotation * glm::vec4(up, 1.0f)));
	right = glm::normalize(glm::cross(viewDirection, up));
}
