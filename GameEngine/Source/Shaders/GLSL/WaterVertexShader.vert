#version 330 core

// The sea and the lagoon: Gerstner waves (GPU Gems, chapter 1, linked in the homework).
// In a simple sine wave every point of the water only goes up and down. In a Gerstner wave it moves on a circle:
// up and down with the sine, back and forth with the cosine. So the points gather at the top of the wave,
// which becomes sharp, and the valleys become wide and flat, like on a real sea.

layout (location = 0) in vec3 pos;
layout (location = 2) in vec2 texCoords;		// x = depth of the water

out vec3 fragPos;
out vec3 normal;
out float depth;

uniform mat4 MVP;
uniform mat4 model;
uniform vec3 viewPos;
uniform float time;

// The letters of the homework
struct Wave
{
	float A;		// amplitude: half of the height
	vec2 D;			// direction
	float L;		// length from top to top
	float S;		// speed
};

const int COUNT = 4;
const Wave WAVES[COUNT] = Wave[COUNT](
	Wave(0.09f, vec2(0.80f, 0.60f), 23.0f, 3.2f),
	Wave(0.06f, vec2(-0.28f, 0.96f), 16.0f, 2.6f),
	Wave(0.05f, vec2(0.96f, -0.28f), 11.5f, 2.2f),
	Wave(0.03f, vec2(-0.60f, -0.80f), 8.5f, 1.9f)
);
const float STEEPNESS = 0.7f;		// 0 = simple sine waves, 1 = the tops are as sharp as possible

void main()
{
	// Low waves in shallow water, and none far away, where the squares of the grid are too large for them
	float strength = smoothstep(0.0f, 2.5f, texCoords.x) * (1.0f - smoothstep(120.0f, 240.0f, distance(viewPos.xz, pos.xz)));

	vec3 place = pos;
	normal = vec3(0.0f, 1.0f, 0.0f);
	for (int i = 0; i < COUNT; i++)
	{
		float A = WAVES[i].A * strength;
		float w = 2.0f * 3.14159f / WAVES[i].L;				// frequency
		float phase = WAVES[i].S * w;						// how fast the wave moves on
		float Q = STEEPNESS / (w * WAVES[i].A * COUNT);		// how far the points go back and forth
		float angle = w * dot(WAVES[i].D, pos.xz) + phase * time;

		place.xz += Q * A * WAVES[i].D * cos(angle);
		place.y += A * sin(angle);

		// The slope of the wave at this point
		normal.xz -= WAVES[i].D * w * A * cos(angle);
		normal.y -= Q * w * A * sin(angle);
	}

	depth = texCoords.x + place.y;
	fragPos = vec3(model * vec4(place, 1.0f));
	gl_Position = MVP * vec4(place, 1.0f);
}
