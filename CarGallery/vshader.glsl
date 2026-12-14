#version 330

layout(location = 0) in vec4 vPosition;
layout(location = 1) in vec3 vNormal;
layout(location = 2) in vec4 vPaint;
out vec3 worldPos;
out vec3 normal;
out vec4 paint;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
	vec4 wp = model * vPosition;
	worldPos = wp.xyz;
	normal = mat3(model) * vNormal;
	paint = vPaint;
	gl_Position = projection * view * wp;
}
