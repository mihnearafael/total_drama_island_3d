#version 330 core

// The island. Its heights are made of the waves of Lab 10, see terrain.cpp. Here every point gets its mix of textures

layout (location = 0) in vec3 pos;
layout (location = 1) in vec3 normals;
layout (location = 2) in vec2 texCoord;		// x = the distance to the closest trail

out vec2 textureCoord;
out vec3 norm;
out vec3 fragPos;
out vec3 textureWeights;

uniform mat4 MVP;
uniform mat4 model;

void main()
{
	// Lab 7: sand on the trails and near the water, rock where it is steep or high, grass on the rest
	float sand = max(1.0f - smoothstep(3.0f, 9.0f, texCoord.x), 1.0f - smoothstep(0.3f, 1.1f, pos.y));
	float rock = max(smoothstep(0.10f, 0.25f, 1.0f - normals.y), smoothstep(26.0f, 38.0f, pos.y)) * (1.0f - sand);
	textureWeights = vec3(sand, 1.0f - sand - rock, rock);

	textureCoord = pos.xz / 4.0f;
	fragPos = vec3(model * vec4(pos, 1.0f));
	norm = mat3(transpose(inverse(model))) * normals;
	gl_Position = MVP * vec4(pos, 1.0f);
}
