#version 330 core

in float height;

out vec4 fragColor;

void main()
{
	// Yellow at the bottom, red at the top
	fragColor = vec4(mix(vec3(1.0f, 0.85f, 0.35f), vec3(0.95f, 0.30f, 0.08f), height), 1.0f);
}
