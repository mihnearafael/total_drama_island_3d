#version 330 core

// The island. Its heights are made of the waves of Lab 10, see terrain.cpp. Here every point gets its mix of textures

layout (location = 0) in vec3 pos;
layout (location = 1) in vec3 normals;
layout (location = 2) in vec2 texCoord;		// x = the distance to the closest trail

out vec2 textureCoord;
out vec3 norm;
out vec3 fragPos;
out vec4 textureWeights;

uniform mat4 MVP;
uniform mat4 model;

void main()
{
	// Lab 7: four textures mixed together: sand, grass, rock and snow. Every layer covers a part of the ones before:
	// grass everywhere, sand on the trails and near the water, snow where it is high, and rock where it is too steep for all of them
	float sand = max(1.0f - smoothstep(3.0f, 9.0f, texCoord.x), 1.0f - smoothstep(0.3f, 1.1f, pos.y));
	float snow = smoothstep(9.5f, 14.0f, pos.y);
	float rock = smoothstep(0.10f, 0.25f, 1.0f - normals.y);
	textureWeights = mix(vec4(0.0f, 1.0f, 0.0f, 0.0f), vec4(1.0f, 0.0f, 0.0f, 0.0f), sand);
	textureWeights = mix(textureWeights, vec4(0.0f, 0.0f, 0.0f, 1.0f), snow);
	textureWeights = mix(textureWeights, vec4(0.0f, 0.0f, 1.0f, 0.0f), rock);

	textureCoord = pos.xz / 4.0f;
	fragPos = vec3(model * vec4(pos, 1.0f));
	// With this matrix the normals stay perpendicular to the surface, also if the object is stretched
	norm = mat3(transpose(inverse(model))) * normals;
	gl_Position = MVP * vec4(pos, 1.0f);
}
