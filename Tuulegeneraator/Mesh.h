#ifndef MESH_CLASS_H
#define MESH_CLASS_H

#include <string>

#include "VAO.h"
#include "EBO.h"
#include "Camera.h"
#include "Texture.h"

class Mesh
{
	public:

		struct PBRMaterial
        {
            glm::vec4 baseColorFactor = glm::vec4(1.0f);
            float metallicFactor = 1.0f;
            float roughnessFactor = 1.0f;
            bool doubleSided = false;
        };

		std::vector <Vertex> vertices;
		std::vector <GLuint> indices;
		std::vector <Texture> textures;

		PBRMaterial material;

		VAO VAO;

		Mesh(std::vector <Vertex>& vertices, std::vector <GLuint>& indices, std::vector <Texture>& textures, const PBRMaterial& material);

		void Draw
		(
			Shader& shader, 
			Camera& camera,
			glm::mat4 matrix = glm::mat4(1.0f)
		);
};

#endif
