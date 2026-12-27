#version 330 core

in vec3 fragPos;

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
	// Small moving ripples: only the normal changes. Far away they are too small to be seen
	float ripple = 0.10f * (1.0f - smoothstep(30.0f, 150.0f, distance(viewPos, fragPos)));
	vec3 normal = normalize(vec3(ripple * cos(1.3f * fragPos.x + 1.5f * time), 1.0f, ripple * cos(1.7f * fragPos.z + 1.2f * time)));
	vec3 viewDir = normalize(viewPos - fragPos);
	vec3 lightDir = normalize(lightPos - fragPos);

	// Lab 9: diffuse and specular light
	float diff = max(dot(normal, lightDir), 0.0f);
	float spec = pow(max(dot(viewDir, reflect(-lightDir, normal)), 0.0f), 64.0f);

	// Water reflects more of the sky when we look at it from the side
	float reflection = 0.5f * pow(1.0f - max(dot(viewDir, normal), 0.0f), 3.0f);
	vec3 result = mix(color * (ambientColor + diff * lightColor), skyColor, reflection) + 0.6f * spec * lightColor;

	float fog = smoothstep(150.0f, 420.0f, distance(viewPos, fragPos));
	fragColor = vec4(mix(result, skyColor, fog), 0.8f + 0.2f * fog);
}
