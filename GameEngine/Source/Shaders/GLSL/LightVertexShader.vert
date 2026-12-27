#version 330 core

// The sun, the moon and the lamps: they shine, so no other light matters for them

layout (location = 0) in vec3 pos;

uniform mat4 MVP;

void main(){

    gl_Position = MVP * vec4(pos, 1.0f);
}
