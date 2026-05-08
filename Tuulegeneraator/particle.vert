#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in float aRadius;
layout (location = 2) in vec4 aColor;

out vec4 vColor;

uniform mat4 camMatrix;
uniform vec3 camPos;
uniform float pointScale;
uniform float minPointSize;
uniform float maxPointSize;

void main()
{
	gl_Position = camMatrix * vec4(aPos, 1.0);
	float distToCamera = max(distance(camPos, aPos), 0.001);
	gl_PointSize = clamp(aRadius * pointScale / distToCamera, minPointSize, maxPointSize);
	vColor = aColor;
}
