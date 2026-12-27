#version 330 core

// Things that can be taken: they float up and down and turn around Oy, so they are easy to notice

layout (location = 0) in vec3 pos;
layout (location = 1) in vec3 normals;
layout (location = 2) in vec2 texCoord;

out vec2 textureCoord;
out vec3 norm;
out vec3 fragPos;
out vec4 textureWeights;

uniform mat4 MVP;
uniform mat4 model;
uniform float time;

void main()
{
	float angle = 1.6f * time;
	mat3 turn = mat3(cos(angle), 0.0f, -sin(angle),		// rotation around Oy, one column on each line
		0.0f, 1.0f, 0.0f,
		sin(angle), 0.0f, cos(angle));

	vec3 place = turn * pos;
	place.y += 0.10f * sin(2.5f * time + model[3].x);	// model[3].x is different for every item

	textureCoord = texCoord;
	fragPos = vec3(model * vec4(place, 1.0f));
	// With this matrix the normals stay perpendicular to the surface, also if the object is stretched
	norm = mat3(transpose(inverse(model))) * turn * normals;
	textureWeights = vec4(1.0f, 0.0f, 0.0f, 0.0f);
	gl_Position = MVP * vec4(place, 1.0f);
}
