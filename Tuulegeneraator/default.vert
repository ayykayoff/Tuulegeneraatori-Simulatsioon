#version 330 core

// Positions/Coordinates
layout (location = 0) in vec3 aPos;
// Normals (not necessarily normalized)
layout (location = 1) in vec3 aNormal;
// Colors
layout (location = 2) in vec3 aColor;
// Texture Coordinates
layout (location = 3) in vec2 aTex;


out DATA
{
	vec3 crntPos;
	vec3 Normal;
	vec3 color;
	vec2 texCoord;
	mat4 projection;
} data_out;



// Imports the camera matrix from the main function
uniform mat4 camMatrix;
// Imports the model matrix from the main function
uniform mat4 model;

void main()
{
	vec4 worldPos = model * vec4(aPos, 1.0f);
	gl_Position = worldPos;
	data_out.crntPos = worldPos.xyz;
	data_out.Normal = mat3(transpose(inverse(model))) * aNormal;
	data_out.color = aColor;
	data_out.texCoord = mat2(0.0, -1.0, 1.0, 0.0) * aTex;
	data_out.projection = camMatrix;
}
