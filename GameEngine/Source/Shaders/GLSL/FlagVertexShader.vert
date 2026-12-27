#version 330 core

// Waving cloth, the same sine wave as the flags of the 2D part: z = A * u * sin(8u - 4.5t)
// u = 0 at the pole, where the cloth is fixed, and u = 1 at the free end

layout (location = 0) in vec3 pos;
layout (location = 1) in vec3 normals;
layout (location = 2) in vec2 texCoord;

out vec2 textureCoord;
out vec3 norm;
out vec3 fragPos;
out vec4 textureWeights;

uniform mat4 MVP;
uniform mat4 model;
uniform float time;

void main()
{
	const float A = 0.2f;
	float u = texCoord.x;
	float angle = 8.0f * u - 4.5f * time;

	vec3 waved = pos;
	waved.z += A * u * sin(angle);

	// The normal is perpendicular to the wave, so it comes from the slope (the derivative of the formula)
	float slope = A * (sin(angle) + 8.0f * u * cos(angle)) / 1.5f;	// 1.5 = length of the cloth
	vec3 wavedNormal = vec3(-slope, 0.0f, 1.0f);

	textureCoord = texCoord;
	fragPos = vec3(model * vec4(waved, 1.0f));
	// With this matrix the normals stay perpendicular to the surface, also if the object is stretched
	norm = mat3(transpose(inverse(model))) * wavedNormal;
	textureWeights = vec4(1.0f, 0.0f, 0.0f, 0.0f);
	gl_Position = MVP * vec4(waved, 1.0f);
}
