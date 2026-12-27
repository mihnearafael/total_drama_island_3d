#version 330 core

in float height;

out vec4 fragColor;

uniform sampler2D texture_diffuse1;		// its bottom row is the color of the foot of the flame, the top row that of the tip

void main()
{
	// Normal fire goes from yellow to red. The fire of the mountain is blue, and the lagoon has jets of water
	fragColor = vec4(texture(texture_diffuse1, vec2(0.5f, clamp(height, 0.05f, 0.95f))).rgb, 1.0f);
}
