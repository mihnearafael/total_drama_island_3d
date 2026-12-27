#version 330 core

in vec3 direction;

out vec4 fragColor;

uniform samplerCube daySky;
uniform samplerCube nightSky;
uniform float dayStrength;		// 0 = night, 1 = day
uniform vec3 skyColor;

void main()
{
	// A cubemap is six pictures on the sides of a cube. It is read with a direction instead of texture coordinates
	vec3 look = normalize(direction);
	vec3 sky = mix(texture(nightSky, look).rgb, texture(daySky, look).rgb, dayStrength);

	// Near the horizon the sky has the color of the fog, so there is no line between it and the far sea
	fragColor = vec4(mix(skyColor, sky, smoothstep(0.02f, 0.35f, look.y)), 1.0f);
}
