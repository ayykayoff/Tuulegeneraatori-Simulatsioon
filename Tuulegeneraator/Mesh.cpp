#include "Mesh.h"

Mesh::Mesh(std::vector<Vertex>& vertices, std::vector<GLuint>& indices, std::vector<Texture>& textures, const PBRMaterial& material)
{
	Mesh::vertices = vertices;
	Mesh::indices = indices;
	Mesh::textures = textures;
	Mesh::material = material;

	vao.Bind();

	VBO vbo(vertices);
	EBO ebo(indices);

	vao.LinkAttrib(vbo, 0, 3, GL_FLOAT, sizeof(Vertex), (void*)0);
	vao.LinkAttrib(vbo, 1, 3, GL_FLOAT, sizeof(Vertex), (void*)(3 * sizeof(float)));
	vao.LinkAttrib(vbo, 2, 3, GL_FLOAT, sizeof(Vertex), (void*)(6 * sizeof(float)));
	vao.LinkAttrib(vbo, 3, 2, GL_FLOAT, sizeof(Vertex), (void*)(9 * sizeof(float)));

	vao.Unbind();
	vbo.Unbind();
	ebo.Unbind();
}

void Mesh::Draw(Shader& shader, Camera& camera, glm::mat4 matrix)
{
	shader.Activate();
	vao.Bind();

	unsigned int numDiffuse = 0;
	unsigned int numSpecular = 0;
	bool hasDiffuseMap = false;
	bool hasSpecularMap = false;

	for (unsigned int i = 0; i < textures.size(); i++)
	{
		std::string num;
		std::string type = textures[i].type;
		if (type == "diffuse")
		{
			num = std::to_string(numDiffuse++);
			hasDiffuseMap = hasDiffuseMap || textures[i].loaded;
		}
		else if (type == "specular")
		{
			num = std::to_string(numSpecular++);
			hasSpecularMap = hasSpecularMap || textures[i].loaded;
		}
		textures[i].texUnit(shader, (type + num).c_str(), i);
		textures[i].Bind();
	}

	glUniform1i(glGetUniformLocation(shader.ID, "hasDiffuseMap"), hasDiffuseMap ? 1 : 0);
	glUniform1i(glGetUniformLocation(shader.ID, "hasSpecularMap"), hasSpecularMap ? 1 : 0);

	glUniform4f(glGetUniformLocation(shader.ID, "fallbackDiffuseColor"), material.baseColorFactor.r, material.baseColorFactor.g,
	            material.baseColorFactor.b, material.baseColorFactor.a);

	glUniform1f(glGetUniformLocation(shader.ID, "materialMetallicFactor"), material.metallicFactor);
	glUniform1f(glGetUniformLocation(shader.ID, "materialRoughnessFactor"), material.roughnessFactor);

	glUniform1f(glGetUniformLocation(shader.ID, "fallbackSpecularStrength"), 0.04f);

	glUniform3f(glGetUniformLocation(shader.ID, "camPos"), camera.Position.x, camera.Position.y, camera.Position.z);
	camera.Matrix(shader, "camMatrix");
	glUniformMatrix4fv(glGetUniformLocation(shader.ID, "model"), 1, GL_FALSE, glm::value_ptr(matrix));

	glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);
}
