#include "Model.h"

namespace
{
	glm::quat ExtractRotationNoScale(const glm::mat4& transform)
	{
		glm::vec3 xAxis = glm::vec3(transform[0]);
		glm::vec3 yAxis = glm::vec3(transform[1]);
		glm::vec3 zAxis = glm::vec3(transform[2]);

		const float epsilon = 1e-6f;
		if (glm::length(xAxis) < epsilon)
		{
			xAxis = glm::vec3(1.0f, 0.0f, 0.0f);
		}
		if (glm::length(yAxis) < epsilon)
		{
			yAxis = glm::vec3(0.0f, 1.0f, 0.0f);
		}
		if (glm::length(zAxis) < epsilon)
		{
			zAxis = glm::vec3(0.0f, 0.0f, 1.0f);
		}

		xAxis = glm::normalize(xAxis);
		yAxis = yAxis - xAxis * glm::dot(yAxis, xAxis);
		if (glm::length(yAxis) < epsilon)
		{
			yAxis = glm::cross(glm::vec3(0.0f, 0.0f, 1.0f), xAxis);
			if (glm::length(yAxis) < epsilon)
			{
				yAxis = glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), xAxis);
			}
		}
		yAxis = glm::normalize(yAxis);
		zAxis = glm::normalize(glm::cross(xAxis, yAxis));
		yAxis = glm::normalize(glm::cross(zAxis, xAxis));

		glm::mat3 rotationBasis(xAxis, yAxis, zAxis);
		return glm::normalize(glm::quat_cast(rotationBasis));
	}
}

Model::Model(const char* file)
{
	std::string text = get_file_contents(file);
	JSON = json::parse(text);

	Model::file = file;
	data = getData();

	if (JSON.find("scenes") != JSON.end() && JSON["scenes"].is_array() && !JSON["scenes"].empty())
	{
		unsigned int sceneIndex = JSON.value("scene", 0u);
		if (sceneIndex >= JSON["scenes"].size())
		{
			sceneIndex = 0;
		}

		if (JSON["scenes"][sceneIndex].find("nodes") != JSON["scenes"][sceneIndex].end())
		{
			for (unsigned int i = 0; i < JSON["scenes"][sceneIndex]["nodes"].size(); i++)
			{
				traverseNode(JSON["scenes"][sceneIndex]["nodes"][i]);
			}
		}
	}
	else if (JSON.find("nodes") != JSON.end() && JSON["nodes"].is_array())
	{
		for (unsigned int i = 0; i < JSON["nodes"].size(); i++)
		{
			traverseNode(i);
		}
	}
}

glm::vec3 Model::GetRotorPivot(float nacelleYawDeg) const
{
	if (!hasRotorPivot)
	{
		return glm::vec3(0.0f);
	}

	const float nacelleYawRad = glm::radians(nacelleYawDeg);
	const bool applyYaw = (nacelleYawRad != 0.0f) && hasNacellePivot;

	if (!applyYaw)
	{
		return rotorPivot;
	}

	glm::mat4 nacelleYawTransform = glm::mat4(1.0f);
	nacelleYawTransform = glm::translate(nacelleYawTransform, nacellePivot);
	nacelleYawTransform = glm::rotate(nacelleYawTransform, nacelleYawRad, glm::vec3(0.0f, 1.0f, 0.0f));
	nacelleYawTransform = glm::translate(nacelleYawTransform, -nacellePivot);

	return glm::vec3(nacelleYawTransform * glm::vec4(rotorPivot, 1.0f));
}

glm::vec3 Model::GetRotorAxis(float nacelleYawDeg) const
{
	glm::vec3 rotorAxis = glm::vec3(1.0f, 0.0f, 0.0f);

	const float nacelleYawRad = glm::radians(nacelleYawDeg);
	const bool applyYaw = (nacelleYawRad != 0.0f) && hasNacellePivot;

	if (!applyYaw)
	{
		return glm::normalize(rotorAxis);
	}

	glm::mat4 nacelleYawTransform = glm::mat4(1.0f);
	nacelleYawTransform = glm::translate(nacelleYawTransform, nacellePivot);
	nacelleYawTransform = glm::rotate(nacelleYawTransform, nacelleYawRad, glm::vec3(0.0f, 1.0f, 0.0f));
	nacelleYawTransform = glm::translate(nacelleYawTransform, -nacellePivot);

	return glm::normalize(glm::vec3(nacelleYawTransform * glm::vec4(rotorAxis, 0.0f)));
}

void Model::Draw(Shader& shader, Camera& camera, float rotorAngleRad, float nacelleYawDeg, float bladePitchDeg, float bladePitchSign)
{

	const float nacelleYawRad = glm::radians(nacelleYawDeg);
	const bool applyYaw = (nacelleYawRad != 0.0f) && hasNacellePivot;

	glm::mat4 nacelleYawTransform = glm::mat4(1.0f);
	if (applyYaw)
	{
		nacelleYawTransform = glm::translate(glm::mat4(1.0f), nacellePivot);
		nacelleYawTransform = glm::rotate(nacelleYawTransform, nacelleYawRad, glm::vec3(0.0f, 1.0f, 0.0f));
		nacelleYawTransform = glm::translate(nacelleYawTransform, -nacellePivot);
	}

	glm::vec3 rotatedRotorPivot = rotorPivot;
	glm::vec3 rotorAxis = glm::vec3(1.0f, 0.0f, 0.0f);
	if (applyYaw)
	{
		rotatedRotorPivot = glm::vec3(nacelleYawTransform * glm::vec4(rotorPivot, 1.0f));
		rotorAxis = glm::normalize(glm::vec3(nacelleYawTransform * glm::vec4(rotorAxis, 0.0f)));
	}

	glm::mat4 rotorRotation = glm::mat4(1.0f);
	if (rotorAngleRad != 0.0f && hasRotorPivot)
	{
		rotorRotation = glm::translate(rotorRotation, rotatedRotorPivot);
		rotorRotation = glm::rotate(rotorRotation, rotorAngleRad, rotorAxis);
		rotorRotation = glm::translate(rotorRotation, -rotatedRotorPivot);
	}

	for (unsigned int i = 0; i < meshes.size(); i++)
	{
		glm::mat4 meshMatrix = glm::mat4(1.0f);
		if (i < matricesMeshes.size())
		{
			meshMatrix = matricesMeshes[i];
		}

		if (applyYaw && i < nacelleMeshFlags.size() && nacelleMeshFlags[i])
		{
			meshMatrix = nacelleYawTransform * meshMatrix;
		}

		if (rotorAngleRad != 0.0f && hasRotorPivot && i < rotorMeshFlags.size() && rotorMeshFlags[i])
		{
			meshMatrix = rotorRotation * meshMatrix;
		}

		if (bladePitchDeg != 0.0f && i < bladeMeshFlags.size() && bladeMeshFlags[i] && i < bladeRuntimeCalibrations.size())
		{
			const BladeRuntimeCalibration& calibration = bladeRuntimeCalibrations[i];
			if (calibration.isValid)
			{
				glm::vec3 bladePivot = calibration.rootPivot;
				glm::quat bladeOrientation = calibration.orientation;

				if (applyYaw)
				{
					bladePivot = glm::vec3(nacelleYawTransform * glm::vec4(bladePivot, 1.0f));
					bladeOrientation = glm::normalize(glm::quat_cast(glm::mat3(nacelleYawTransform)) * bladeOrientation);
				}
				if (rotorAngleRad != 0.0f && hasRotorPivot)
				{
					bladePivot = glm::vec3(rotorRotation * glm::vec4(bladePivot, 1.0f));
					bladeOrientation = glm::normalize(glm::quat_cast(glm::mat3(rotorRotation)) * bladeOrientation);
				}

				glm::vec3 pitchAxis = bladeOrientation * calibration.localPitchAxis;
				if (glm::dot(pitchAxis, pitchAxis) < 1e-6f)
				{
					pitchAxis = rotorAxis;
				}
				pitchAxis = glm::normalize(pitchAxis);

				glm::mat4 pitchRotation = glm::mat4(1.0f);
				pitchRotation = glm::translate(pitchRotation, bladePivot);
				// Positive bladePitchDeg should feather toward 0 deg (e.g. 90 -> 0), so invert runtime pitch direction.
				pitchRotation = glm::rotate(pitchRotation, glm::radians(-bladePitchDeg * bladePitchSign), pitchAxis);
				pitchRotation = glm::translate(pitchRotation, -bladePivot);
				meshMatrix = pitchRotation * meshMatrix;
			}
		}

		meshes[i].Mesh::Draw(shader, camera, meshMatrix);
	}
}

Mesh::PBRMaterial Model::getMaterial(unsigned int indMesh, unsigned int primitiveIndex)
{
	Mesh::PBRMaterial mat;

	if (JSON.find("meshes") == JSON.end() || indMesh >= JSON["meshes"].size())
	{
		return mat;
	}
	const json& primitives = JSON["meshes"][indMesh]["primitives"];
	if (primitiveIndex >= primitives.size())
	{
		return mat;
	}

	const json& primitive = primitives[primitiveIndex];
	if (primitive.find("material") == primitive.end())
	{
		return mat;
	}

	unsigned int materialIndex = primitive["material"];
	if (JSON.find("materials") == JSON.end() || materialIndex >= JSON["materials"].size())
	{
		return mat;
	}

	const json& material = JSON["materials"][materialIndex];
	mat.doubleSided = material.value("doubleSided", false);

	if (material.find("pbrMetallicRoughness") != material.end())
	{
		const json& pbr = material["pbrMetallicRoughness"];

		if (pbr.find("baseColorFactor") != pbr.end() && pbr["baseColorFactor"].is_array() && pbr["baseColorFactor"].size() == 4)
		{
			mat.baseColorFactor = glm::vec4(pbr["baseColorFactor"][0].get<float>(), pbr["baseColorFactor"][1].get<float>(),
			                                pbr["baseColorFactor"][2].get<float>(), pbr["baseColorFactor"][3].get<float>());
		}

		mat.metallicFactor = pbr.value("metallicFactor", 1.0f);
		mat.roughnessFactor = pbr.value("roughnessFactor", 1.0f);
	}

	return mat;
}

void Model::loadMesh(unsigned int indMesh)
{
	if (JSON.find("meshes") == JSON.end() || indMesh >= JSON["meshes"].size())
	{
		return;
	}
	if (JSON["meshes"][indMesh].find("primitives") == JSON["meshes"][indMesh].end())
	{
		return;
	}

	const json& primitives = JSON["meshes"][indMesh]["primitives"];
	for (unsigned int primitiveIndex = 0; primitiveIndex < primitives.size(); primitiveIndex++)
	{
		const json& primitive = primitives[primitiveIndex];
		if (primitive.find("attributes") == primitive.end())
		{
			continue;
		}
		const json& attributes = primitive["attributes"];
		if (attributes.find("POSITION") == attributes.end())
		{
			continue;
		}

		unsigned int posAccInd = attributes["POSITION"];
		if (JSON.find("accessors") == JSON.end() || posAccInd >= JSON["accessors"].size())
		{
			continue;
		}
		std::vector<float> posVec = getFloats(JSON["accessors"][posAccInd]);
		std::vector<glm::vec3> positions = groupFloatsVec3(posVec);
		if (positions.empty())
		{
			continue;
		}

		std::vector<glm::vec3> normals;
		if (attributes.find("NORMAL") != attributes.end())
		{
			unsigned int normalAccInd = attributes["NORMAL"];
			if (normalAccInd < JSON["accessors"].size())
			{
				std::vector<float> normalVec = getFloats(JSON["accessors"][normalAccInd]);
				normals = groupFloatsVec3(normalVec);
			}
		}
		if (normals.size() < positions.size())
		{
			normals.resize(positions.size(), glm::vec3(0.0f, 0.0f, 1.0f));
		}

		std::vector<glm::vec2> texUVs;
		if (attributes.find("TEXCOORD_0") != attributes.end())
		{
			unsigned int texAccInd = attributes["TEXCOORD_0"];
			if (texAccInd < JSON["accessors"].size())
			{
				std::vector<float> texVec = getFloats(JSON["accessors"][texAccInd]);
				texUVs = groupFloatsVec2(texVec);
			}
		}
		if (texUVs.size() < positions.size())
		{
			texUVs.resize(positions.size(), glm::vec2(0.0f, 0.0f));
		}

		std::vector<Vertex> vertices = assembleVertices(positions, normals, texUVs);

		std::vector<GLuint> indices;
		if (primitive.find("indices") != primitive.end())
		{
			unsigned int indAccInd = primitive["indices"];
			if (indAccInd < JSON["accessors"].size())
			{
				indices = getIndices(JSON["accessors"][indAccInd]);
			}
		}
		if (indices.empty())
		{
			indices.resize(positions.size());
			for (unsigned int i = 0; i < positions.size(); i++)
			{
				indices[i] = i;
			}
		}

		Mesh::PBRMaterial material = getMaterial(indMesh, primitiveIndex);
		std::vector<Texture> textures = getTextures(indMesh, primitiveIndex);
		meshes.push_back(Mesh(vertices, indices, textures, material));
	}
}

void Model::traverseNode(unsigned int nextNode, glm::mat4 matrix, bool underNacelleNode)
{
	json node = JSON["nodes"][nextNode];
	std::string nodeName = node.value("name", "");
	const bool isNacelleNode = nodeName.find("Nacelle") != std::string::npos;
	const bool underNacelle = underNacelleNode || isNacelleNode;

	float transValues[3] = {0.0f, 0.0f, 0.0f};
	if (node.find("translation") != node.end())
	{
		for (unsigned int i = 0; i < node["translation"].size() && i < 3; i++)
		{
			transValues[i] = node["translation"][i];
		}
	}
	glm::vec3 translation = glm::make_vec3(transValues);

	glm::quat rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);

	if (node.find("rotation") != node.end())
	{
		rotation.x = node["rotation"][0].get<float>();
		rotation.y = node["rotation"][1].get<float>();
		rotation.z = node["rotation"][2].get<float>();
		rotation.w = node["rotation"][3].get<float>();

		rotation = glm::normalize(rotation);
	}

	glm::vec3 scale = glm::vec3(1.0f, 1.0f, 1.0f);

	if (node.find("scale") != node.end())
	{
		float scaleValues[3] = {1.0f, 1.0f, 1.0f};
		for (unsigned int i = 0; i < node["scale"].size() && i < 3; i++)
		{
			scaleValues[i] = node["scale"][i].get<float>();
		}
		scale = glm::make_vec3(scaleValues);
	}

	glm::mat4 localTransform = glm::mat4(1.0f);
	if (node.find("matrix") != node.end())
	{
		float matValues[16] = {0.0f};
		for (unsigned int i = 0; i < node["matrix"].size() && i < 16; i++)
		{
			matValues[i] = node["matrix"][i].get<float>();
		}

		// glTF nodes use either "matrix" OR TRS.
		// If matrix exists, do not apply translation/rotation/scale again.
		localTransform = glm::make_mat4(matValues);
	}
	else
	{
		glm::mat4 trans = glm::translate(glm::mat4(1.0f), translation);
		glm::mat4 rot = glm::mat4_cast(rotation);
		glm::mat4 sca = glm::scale(glm::mat4(1.0f), scale);
		localTransform = trans * rot * sca;
	}

	glm::mat4 matNextNode = matrix * localTransform;

	if (node.find("mesh") != node.end())
	{
		size_t meshCountBefore = meshes.size();
		loadMesh(node["mesh"]);
		size_t addedMeshCount = meshes.size() - meshCountBefore;
		const bool isRotorMesh = (nodeName.find("Blade") != std::string::npos) || (nodeName.find("Hub") != std::string::npos);
		const bool isBladeMesh = (nodeName.find("Blade") != std::string::npos);
		const glm::vec3 bladeNodePivot = glm::vec3(matNextNode[3]);
		const glm::quat bladeNodeOrientation = ExtractRotationNoScale(matNextNode);
		if (nodeName.find("Hub") != std::string::npos)
		{
			rotorPivot = glm::vec3(matNextNode[3]);
			hasRotorPivot = true;
		}
		if (isNacelleNode)
		{
			nacellePivot = glm::vec3(matNextNode[3]);
			hasNacellePivot = true;
		}
		for (size_t i = 0; i < addedMeshCount; i++)
		{
			translationsMeshes.push_back(translation);
			rotationsMeshes.push_back(rotation);
			scalesMeshes.push_back(scale);
			matricesMeshes.push_back(matNextNode);
			rotorMeshFlags.push_back(isRotorMesh);
			nacelleMeshFlags.push_back(underNacelle);
			bladeMeshFlags.push_back(isBladeMesh);
			BladeRuntimeCalibration calibration;
			if (isBladeMesh)
			{
				calibration.rootPivot = bladeNodePivot;
				calibration.orientation = bladeNodeOrientation;
				calibration.localPitchAxis = glm::vec3(0.0f, 1.0f, 0.0f);
				calibration.isValid = true;
			}
			bladeRuntimeCalibrations.push_back(calibration);
		}
	}

	if (node.find("children") != node.end())
	{
		for (unsigned int i = 0; i < node["children"].size(); i++)
		{
			traverseNode(node["children"][i], matNextNode, underNacelle);
		}
	}
}

std::vector<unsigned char> Model::getData()
{
	std::string bytesText;
	std::string uri = JSON["buffers"][0]["uri"];

	std::string fileStr = std::string(file);
	std::string fileDirectory = fileStr.substr(0, fileStr.find_last_of('/') + 1);
	bytesText = get_file_contents((fileDirectory + uri).c_str());

	std::vector<unsigned char> data(bytesText.begin(), bytesText.end());
	return data;
}

std::vector<float> Model::getFloats(json accessor)
{
	std::vector<float> floatVec;

	unsigned int buffViewInd = accessor.value("bufferView", 1);
	unsigned int count = accessor["count"];
	unsigned int accByteOffset = accessor.value("byteOffset", 0);
	unsigned int componentType = accessor.value("componentType", 5126);
	std::string type = accessor["type"];

	json buffView = JSON["bufferViews"][buffViewInd];
	unsigned int byteOffset = buffView.value("byteOffset", 0);

	unsigned int numPerVert;
	if (type == "SCALAR")
	{
		numPerVert = 1;
	}
	else if (type == "VEC2")
	{
		numPerVert = 2;
	}
	else if (type == "VEC3")
	{
		numPerVert = 3;
	}
	else if (type == "VEC4")
	{
		numPerVert = 4;
	}
	else
	{
		throw std::invalid_argument("Type is invalid (not SCALAR, VEC2, VEC3 or VEC4)");
	}

	unsigned int componentSize = 0;
	if (componentType == 5120 || componentType == 5121)
	{
		componentSize = 1;
	}
	else if (componentType == 5122 || componentType == 5123)
	{
		componentSize = 2;
	}
	else if (componentType == 5125 || componentType == 5126)
	{
		componentSize = 4;
	}
	else
	{
		throw std::invalid_argument("Accessor componentType is invalid");
	}

	unsigned int packedStride = componentSize * numPerVert;
	unsigned int byteStride = buffView.value("byteStride", packedStride);
	unsigned int beginningOfData = byteOffset + accByteOffset;

	for (unsigned int element = 0; element < count; element++)
	{
		unsigned int elementOffset = beginningOfData + element * byteStride;
		for (unsigned int component = 0; component < numPerVert; component++)
		{
			unsigned int readOffset = elementOffset + component * componentSize;
			if (readOffset + componentSize > data.size())
			{
				return floatVec;
			}

			float value = 0.0f;
			if (componentType == 5126)
			{
				float parsed;
				std::memcpy(&parsed, &data[readOffset], sizeof(float));
				value = parsed;
			}
			else if (componentType == 5125)
			{
				unsigned int parsed;
				std::memcpy(&parsed, &data[readOffset], sizeof(unsigned int));
				value = static_cast<float>(parsed);
			}
			else if (componentType == 5123)
			{
				unsigned short parsed;
				std::memcpy(&parsed, &data[readOffset], sizeof(unsigned short));
				value = static_cast<float>(parsed);
			}
			else if (componentType == 5122)
			{
				short parsed;
				std::memcpy(&parsed, &data[readOffset], sizeof(short));
				value = static_cast<float>(parsed);
			}
			else if (componentType == 5121)
			{
				unsigned char parsed = data[readOffset];
				value = static_cast<float>(parsed);
			}
			else if (componentType == 5120)
			{
				signed char parsed;
				std::memcpy(&parsed, &data[readOffset], sizeof(signed char));
				value = static_cast<float>(parsed);
			}

			floatVec.push_back(value);
		}
	}

	return floatVec;
}

std::vector<GLuint> Model::getIndices(json accessor)
{
	std::vector<GLuint> indices;

	unsigned int buffViewInd = accessor.value("bufferView", 0);
	unsigned int count = accessor["count"];
	unsigned int accByteOffset = accessor.value("byteOffset", 0);
	unsigned int componentType = accessor["componentType"];

	json buffView = JSON["bufferViews"][buffViewInd];
	unsigned int byteOffset = buffView["byteOffset"];

	unsigned int beginningOfData = byteOffset + accByteOffset;
	if (componentType == 5125)
	{
		for (unsigned int i = beginningOfData; i < byteOffset + accByteOffset + count * 4; i)
		{
			unsigned char bytes[] = {data[i++], data[i++], data[i++], data[i++]};
			unsigned int value;
			std::memcpy(&value, bytes, sizeof(unsigned int));
			indices.push_back((GLuint)value);
		}
	}
	else if (componentType == 5123)
	{
		for (unsigned int i = beginningOfData; i < byteOffset + accByteOffset + count * 2; i)
		{
			unsigned char bytes[] = {data[i++], data[i++]};
			unsigned short value;
			std::memcpy(&value, bytes, sizeof(unsigned short));
			indices.push_back((GLuint)value);
		}
	}
	else if (componentType == 5122)
	{
		for (unsigned int i = beginningOfData; i < byteOffset + accByteOffset + count * 2; i)
		{
			unsigned char bytes[] = {data[i++], data[i++]};
			short value;
			std::memcpy(&value, bytes, sizeof(short));
			indices.push_back((GLuint)value);
		}
	}

	return indices;
}

std::vector<Texture> Model::getTextures(unsigned int indMesh, unsigned int primitiveIndex)
{
	std::vector<Texture> textures;

	std::string fileStr = std::string(file);
	std::string fileDirectory = fileStr.substr(0, fileStr.find_last_of('/') + 1);

	if (JSON.find("meshes") == JSON.end() || indMesh >= JSON["meshes"].size())
	{
		return textures;
	}
	if (JSON["meshes"][indMesh].find("primitives") == JSON["meshes"][indMesh].end())
	{
		return textures;
	}
	const json& primitives = JSON["meshes"][indMesh]["primitives"];
	if (primitiveIndex >= primitives.size())
	{
		return textures;
	}

	const json& primitive = primitives[primitiveIndex];
	if (primitive.find("material") == primitive.end())
	{
		return textures;
	}

	unsigned int materialIndex = primitive["material"];
	if (JSON.find("materials") == JSON.end() || materialIndex >= JSON["materials"].size())
	{
		return textures;
	}

	json material = JSON["materials"][materialIndex];
	if (material.find("pbrMetallicRoughness") == material.end())
	{
		return textures;
	}

	json pbr = material["pbrMetallicRoughness"];

	auto loadTextureByMaterialSlot = [&](const char* texType, const char* pbrKey)
	{
		if (pbr.find(pbrKey) == pbr.end())
		{
			return;
		}

		unsigned int texIndex = pbr[pbrKey].value("index", static_cast<unsigned int>(-1));
		if (texIndex == static_cast<unsigned int>(-1) || JSON.find("textures") == JSON.end() || texIndex >= JSON["textures"].size())
		{
			return;
		}

		unsigned int imageIndex = JSON["textures"][texIndex].value("source", static_cast<unsigned int>(-1));
		if (imageIndex == static_cast<unsigned int>(-1) || JSON.find("images") == JSON.end() || imageIndex >= JSON["images"].size())
		{
			return;
		}
		if (JSON["images"][imageIndex].find("uri") == JSON["images"][imageIndex].end())
		{
			return;
		}

		std::string texPath = JSON["images"][imageIndex]["uri"];
		std::string textureKey = std::string(texType) + ":" + texPath;

		for (unsigned int j = 0; j < loadedTexName.size(); j++)
		{
			if (loadedTexName[j] == textureKey)
			{
				textures.push_back(loadedTex[j]);
				return;
			}
		}

		Texture texture((fileDirectory + texPath).c_str(), texType, loadedTex.size());
		if (!texture.loaded)
		{
			return;
		}

		textures.push_back(texture);
		loadedTex.push_back(texture);
		loadedTexName.push_back(textureKey);
	};

	loadTextureByMaterialSlot("diffuse", "baseColorTexture");
	loadTextureByMaterialSlot("specular", "metallicRoughnessTexture");
	return textures;
}

std::vector<Vertex> Model::assembleVertices(std::vector<glm::vec3> positions, std::vector<glm::vec3> normals, std::vector<glm::vec2> texUVs)
{
	std::vector<Vertex> vertices;
	for (int i = 0; i < positions.size(); i++)
	{
		vertices.push_back(Vertex{positions[i], normals[i], glm::vec3(1.0f, 1.0f, 1.0f), texUVs[i]});
	}
	return vertices;
}

std::vector<glm::vec2> Model::groupFloatsVec2(std::vector<float> floatVec)
{
	std::vector<glm::vec2> vectors;
	for (size_t i = 0; i + 1 < floatVec.size(); i += 2)
	{
		vectors.push_back(glm::vec2(floatVec[i], floatVec[i + 1]));
	}
	return vectors;
}

std::vector<glm::vec3> Model::groupFloatsVec3(std::vector<float> floatVec)
{
	std::vector<glm::vec3> vectors;
	for (size_t i = 0; i + 2 < floatVec.size(); i += 3)
	{
		vectors.push_back(glm::vec3(floatVec[i], floatVec[i + 1], floatVec[i + 2]));
	}
	return vectors;
}

std::vector<glm::vec4> Model::groupFloatsVec4(std::vector<float> floatVec)
{
	std::vector<glm::vec4> vectors;
	for (size_t i = 0; i + 3 < floatVec.size(); i += 4)
	{
		vectors.push_back(glm::vec4(floatVec[i], floatVec[i + 1], floatVec[i + 2], floatVec[i + 3]));
	}
	return vectors;
}
