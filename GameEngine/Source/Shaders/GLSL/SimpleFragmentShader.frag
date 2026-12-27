#version 330 core

// Textures and light for everything solid.
// Lab 9 has one light. Here: the sun or the moon, up to 16 point lights and one spotlight.

in vec2 textureCoord; 
in vec3 norm;
in vec3 fragPos;
in vec4 textureWeights;

out vec4 fragColor;

uniform sampler2D texture_diffuse1;
uniform sampler2D texture_diffuse2;
uniform sampler2D texture_diffuse3;
uniform sampler2D texture_diffuse4;
uniform vec3 color;
uniform vec3 viewPos;

// The sun or the moon
uniform vec3 lightPos;
uniform vec3 lightColor;
uniform vec3 ambientColor;
uniform vec3 skyColor;

// Torches, lamps and fires
const int MAX_LIGHTS = 16;
uniform int pointCount;
uniform vec3 pointPositions[MAX_LIGHTS];
uniform vec3 pointColors[MAX_LIGHTS];

// The flashlight or the lamp above the table
uniform vec3 spotPosition;
uniform vec3 spotDirection;
uniform vec3 spotColor;

uniform vec3 playerPos;

// Lab 9: diffuse and specular light (Phong) that comes from one source
vec3 phong(vec3 normal, vec3 viewDir, vec3 sourcePos, vec3 sourceColor)
{
	vec3 lightDir = normalize(sourcePos - fragPos);
	float diff = max(dot(normal, lightDir), 0.0f);

	float spec = 0.0f;
	if (diff > 0.0f)
		spec = pow(max(dot(viewDir, reflect(-lightDir, normal)), 0.0f), 32.0f);

	return (diff + 0.2f * spec) * sourceColor;
}

// Lecture 9: a light gets weaker with the distance d, by 1 / (a + b * d + c * d^2)
float attenuation(float d)
{
	return 1.0f / (1.0f + 0.1f * d + 0.05f * d * d);
}

// The rock of the mountains. Seen from above, the texture would be stretched on steep slopes,
// so it is also projected from two sides. The direction of the normal decides which projection counts most
vec3 getRock(vec3 normal)
{
	vec3 part = pow(abs(normal), vec3(4.0f));
	return (texture(texture_diffuse3, fragPos.zy / 4.0f).rgb * part.x
		+ texture(texture_diffuse3, fragPos.xz / 4.0f).rgb * part.y
		+ texture(texture_diffuse3, fragPos.xy / 4.0f).rgb * part.z) / (part.x + part.y + part.z);
}

void main()
{
	vec3 normal = normalize(norm);
	if (!gl_FrontFacing)
		normal = -normal;		// the back of a flag
	vec3 viewDir = normalize(viewPos - fragPos);

	vec3 light = ambientColor + phong(normal, viewDir, lightPos, lightColor);

	for (int i = 0; i < pointCount; i++)
		light += phong(normal, viewDir, pointPositions[i], pointColors[i]) * attenuation(distance(pointPositions[i], fragPos));

	// Lecture 9: a spotlight only reaches the points inside its cone. smoothstep makes the edge soft
	float cosAngle = dot(normalize(fragPos - spotPosition), spotDirection);
	float cone = smoothstep(0.85f, 0.95f, cosAngle);
	light += phong(normal, viewDir, spotPosition, spotColor) * cone * attenuation(distance(spotPosition, fragPos));

	// A round shadow under the player shows where the jump will end. It lies only on surfaces that face up, also on slopes
	if (normal.y > 0.5f && fragPos.y < playerPos.y + 0.4f && distance(fragPos.xz, playerPos.xz) < 0.4f)
		light *= 0.55f;

	// Lab 7: textures mixed together. Only the mountains use more than the first one
	vec3 objectColor = texture(texture_diffuse1, textureCoord).rgb * textureWeights.x
		+ texture(texture_diffuse2, textureCoord).rgb * textureWeights.y
		+ getRock(normal) * textureWeights.z
		+ texture(texture_diffuse4, textureCoord).rgb * textureWeights.w;

	// Far away everything fades into the sky
	float fog = smoothstep(150.0f, 420.0f, distance(viewPos, fragPos));
	fragColor = vec4(mix(light * objectColor * color, skyColor, fog), 1.0f);
}
