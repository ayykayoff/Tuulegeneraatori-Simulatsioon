#ifndef MODEL_CLASS_H
#define MODEL_CLASS_H

#include <json/json.h>
#include "Mesh.h"

using json = nlohmann::json;

class Model
{
	public:
		struct BladeRuntimeCalibration
		{
			glm::vec3 rootPivot = glm::vec3(0.0f);
			glm::quat orientation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
			glm::vec3 localPitchAxis = glm::vec3(0.0f, 1.0f, 0.0f);
			bool isValid = false;
		};

		Model(const char* file);

		void Draw(Shader& shader, Camera& camera, float rotorAngleRad = 0.0f, float nacelleYawDeg = 0.0f, float bladePitchDeg = 0.0f, float bladePitchSign = 1.0f);

		glm::vec3 GetRotorPivot(float nacelleYawDeg = 0.0f) const;
		glm::vec3 GetRotorAxis(float nacelleYawDeg = 0.0f) const;

	private:
		const char* file;
		std::vector<unsigned char> data;
		json JSON;

		std::vector<Mesh> meshes;
		std::vector<glm::vec3> translationsMeshes;
		std::vector<glm::quat> rotationsMeshes;
		std::vector<glm::vec3> scalesMeshes;
		std::vector<glm::mat4> matricesMeshes;

		std::vector<std::string> loadedTexName;
		std::vector<Texture> loadedTex;
		std::vector<bool> rotorMeshFlags;
		std::vector<bool> nacelleMeshFlags;
		std::vector<bool> bladeMeshFlags;
		std::vector<BladeRuntimeCalibration> bladeRuntimeCalibrations;
		glm::vec3 rotorPivot = glm::vec3(0.0f);
		bool hasRotorPivot = false;
		glm::vec3 nacellePivot = glm::vec3(0.0f);
		bool hasNacellePivot = false;

		void loadMesh(unsigned int indMesh);

		void traverseNode(unsigned int nextNode, glm::mat4 matrix = glm::mat4(1.0f), bool underNacelleNode = false);

		std::vector<unsigned char> getData();
		std::vector<float> getFloats(json accessor);
		std::vector<GLuint> getIndices(json accessor);
		std::vector<Texture> getTextures(unsigned int indMesh, unsigned int primitiveIndex);
		Mesh::PBRMaterial getMaterial(unsigned int indMesh, unsigned int primitiveIndex);

		std::vector<Vertex> assembleVertices
		(
			std::vector<glm::vec3> positions,
			std::vector<glm::vec3> normals,
			std::vector<glm::vec2> texUVs
		);

		std::vector<glm::vec2> groupFloatsVec2(std::vector<float> floatVec);
		std::vector<glm::vec3> groupFloatsVec3(std::vector<float> floatVec);
		std::vector<glm::vec4> groupFloatsVec4(std::vector<float> floatVec);
};
#endif
