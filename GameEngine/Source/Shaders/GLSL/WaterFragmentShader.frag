#version 330 core

in vec3 fragPos;
in vec3 normal;
in float depth;
in float height;

out vec4 fragColor;

uniform vec3 color;
uniform vec3 viewPos;
uniform vec3 lightPos;
uniform vec3 lightColor;
uniform vec3 ambientColor;
uniform vec3 skyColor;
uniform float time;

void main()
{
	// Small moving ripples on the waves: only the normal changes. Far away they are too small to be seen
	float ripple = 0.10f * (1.0f - smoothstep(30.0f, 150.0f, distance(viewPos, fragPos)));
	vec3 N = normalize(normal + vec3(ripple * cos(1.3f * fragPos.x + 1.5f * time), 0.0f, ripple * cos(1.7f * fragPos.z + 1.2f * time)));
	vec3 viewDir = normalize(viewPos - fragPos);
	vec3 lightDir = normalize(lightPos - fragPos);

	// Lab 9: diffuse and specular light
	float diff = max(dot(N, lightDir), 0.0f);
	float spec = pow(max(dot(viewDir, reflect(-lightDir, N)), 0.0f), 64.0f);

	// Water reflects more of the sky when we look at it from the side
	float reflection = 0.5f * pow(1.0f - max(dot(viewDir, N), 0.0f), 3.0f);

	// Shallow water is lighter, and at the shore there is white foam that comes and goes
	vec3 water = mix(color * vec3(1.6f, 1.25f, 1.15f), color, smoothstep(0.0f, 3.0f, depth));
	float shore = 0.35f + 0.12f * sin(1.1f * time + 0.35f * (fragPos.x + fragPos.z)) + 0.06f * sin(2.3f * fragPos.x - 1.9f * fragPos.z);
	float foam = 1.0f - smoothstep(0.4f * shore, shore, depth);
	water = mix(water, vec3(0.95f), 0.8f * foam);

	// The highest tops of the waves are lighter
	water = mix(water, vec3(0.40f, 0.92f, 0.95f), 0.6f * smoothstep(0.15f, 0.60f, height));

	vec3 result = mix(water * (ambientColor + diff * lightColor), skyColor, reflection) + 0.6f * spec * lightColor;

	float fog = smoothstep(150.0f, 420.0f, distance(viewPos, fragPos));
	fragColor = vec4(mix(result, skyColor, fog), 0.8f + 0.2f * fog);
}
