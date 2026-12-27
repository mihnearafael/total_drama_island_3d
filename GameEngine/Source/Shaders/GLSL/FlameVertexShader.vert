#version 330 core

// Fire: the flame bends from side to side and changes its height, more at the top than at the bottom

layout (location = 0) in vec3 pos;

uniform mat4 MVP;
uniform mat4 model;
uniform float time;

out float height;

void main()
{
	float phase = model[3].x + model[3].z;		// every flame moves differently
	vec3 bent = pos;
	bent.y *= 0.9f + 0.2f * sin(time * 9.0f + phase);
	bent.x += 0.12f * pos.y * sin(time * 7.0f + 4.0f * pos.y + phase);
	bent.z += 0.12f * pos.y * cos(time * 8.0f + 3.0f * pos.y + phase);

	height = pos.y;
	gl_Position = MVP * vec4(bent, 1.0f);
}
