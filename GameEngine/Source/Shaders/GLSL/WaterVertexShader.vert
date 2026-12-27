#version 330 core

// The sea and the lagoon

layout (location = 0) in vec3 pos;

out vec3 fragPos;

uniform mat4 MVP;
uniform mat4 model;

void main()
{
	fragPos = vec3(model * vec4(pos, 1.0f));
	gl_Position = MVP * vec4(pos, 1.0f);
}
