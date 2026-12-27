#version 330 core

// Ordinary objects: they only follow their matrices

layout (location = 0) in vec3 pos;
layout (location = 1) in vec3 normals;
layout (location = 2) in vec2 texCoord;

out vec2 textureCoord;
out vec3 norm;
out vec3 fragPos;
out vec4 textureWeights;

uniform mat4 MVP;
uniform mat4 model;

void main()
{
	textureCoord = texCoord;
	fragPos = vec3(model * vec4(pos, 1.0f));
	// With this matrix the normals stay perpendicular to the surface, also if the object is stretched
	norm = mat3(transpose(inverse(model)))*normals;
	textureWeights = vec4(1.0f, 0.0f, 0.0f, 0.0f);	// only the first texture
	gl_Position = MVP * vec4(pos, 1.0f);
}
