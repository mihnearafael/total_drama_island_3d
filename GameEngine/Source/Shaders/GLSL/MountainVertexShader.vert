#version 330 core

// Lab 10: the flat grid becomes an island with mountains. terrain.cpp has the same formula for the player

layout (location = 0) in vec3 pos;

out vec2 textureCoord;
out vec3 norm;
out vec3 fragPos;
out vec3 textureWeights;

uniform mat4 MVP;
uniform mat4 model;

// y = 2A * ((sin(D . (x, z) * w) + 1) / 2)^2, where w = 2 * pi / L
// A = height of the wave, D = its direction, L = its length
float wave(float A, vec2 D, float L, vec2 point)
{
	float w = 2.0f * 3.14159f / L;
	return 2.0f * A * pow((sin(dot(D, point) * w) + 1.0f) / 2.0f, 2.0f);
}

float getTerrainHeight(vec2 point)
{
	// Three waves added together: almost flat in the camp, high mountains around it
	float mountains = wave(10.0f, vec2(1.0f, 0.0f), 60.0f, point)
		+ wave(8.0f, vec2(0.0f, 1.0f), 45.0f, point)
		+ wave(5.0f, vec2(0.7f, 0.7f), 25.0f, point);
	float height = mountains * mix(0.02f, 1.0f, smoothstep(62.0f, 105.0f, length(point)));

	// The hill of the golden flag, the lagoon in the east and the sea in the south
	height += 11.0f * (1.0f - smoothstep(6.0f, 42.0f, distance(point, vec2(0.0f, -60.0f))));
	height = mix(height, -4.0f, 1.0f - smoothstep(17.0f, 24.0f, distance(point, vec2(56.0f, 10.0f))));
	height = mix(height, -5.0f, smoothstep(40.0f, 55.0f, point.y));

	return height;
}

void main()
{
	vec2 point = (model * vec4(pos, 1.0f)).xz;
	float height = getTerrainHeight(point);

	// The normal comes from the height of two neighbours
	float slopeX = getTerrainHeight(point + vec2(1.0f, 0.0f)) - height;
	float slopeZ = getTerrainHeight(point + vec2(0.0f, 1.0f)) - height;
	norm = normalize(vec3(-slopeX, 1.0f, -slopeZ));

	// Lab 7: sand on the beach, on the shore of the lagoon and on the paths, rock where it is steep, grass on the rest
	float path = min(abs(point.x), abs(point.y - 10.0f));
	float sand = 1.0f - smoothstep(1.5f, 3.5f, path);
	sand = max(sand, smoothstep(28.0f, 36.0f, point.y));
	sand = max(sand, 1.0f - smoothstep(24.0f, 28.0f, distance(point, vec2(56.0f, 10.0f))));
	float rock = max(smoothstep(0.08f, 0.25f, 1.0f - norm.y), smoothstep(10.0f, 18.0f, height));
	textureWeights = vec3(sand * (1.0f - rock), (1.0f - sand) * (1.0f - rock), rock);

	fragPos = vec3(point.x, height, point.y);
	textureCoord = point / 4.0f;
	gl_Position = MVP * vec4(pos.x, height, pos.z, 1.0f);	// the model matrix only stretches x and z
}
