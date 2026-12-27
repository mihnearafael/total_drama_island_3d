#version 330 core

// The skybox: a large cube with the camera always in its middle

layout (location = 0) in vec3 pos;

out vec3 direction;

uniform mat4 MVP;

void main()
{
	direction = pos;		// from the middle of the cube to this point
	gl_Position = MVP * vec4(pos, 1.0f);
}
