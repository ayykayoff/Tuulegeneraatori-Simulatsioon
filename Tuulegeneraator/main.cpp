#include "Model.h"
#include "Interface.h"
#include "TurbinePhysics.h"
#include "WakeParticles.h"

#include <cmath>
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

const unsigned int WIDTH = 2304;	
const unsigned int HEIGHT = 1296;

unsigned int samples = 8;

float skyboxVertices[] =
{
	-1.0f, -1.0f,  1.0f,
	 1.0f, -1.0f,  1.0f,
	 1.0f, -1.0f, -1.0f,
	-1.0f, -1.0f, -1.0f,
	-1.0f,  1.0f,  1.0f,
	 1.0f,  1.0f,  1.0f,
	 1.0f,  1.0f, -1.0f,
	-1.0f,  1.0f, -1.0f
};

unsigned int skyboxIndices[] =
{
	1,2,6,
	6,5,1,

	0,4,7,
	7,3,0,

	4,5,6,
	6,7,4,

	0,3,2,
	2,1,0,

	0,1,5,
	5,4,0,

	3,7,6,
	6,2,3
};

namespace
{
	std::filesystem::path findExistingPath(const std::vector<std::filesystem::path>& candidates)
	{
		auto tryCandidate = [](const std::filesystem::path& candidate) -> std::filesystem::path
		{
			auto current = std::filesystem::current_path();
			for (int i = 0; i < 6; ++i)
			{
				auto combined = current / candidate;
				if (std::filesystem::exists(combined))
				{
					return std::filesystem::absolute(combined);
				}

				if (!current.has_parent_path())
				{
					break;
				}

				auto parent = current.parent_path();
				if (parent == current)
				{
					break;
				}
				current = parent;
			}

			if (std::filesystem::exists(candidate))
			{
				return std::filesystem::absolute(candidate);
			}

			return {};
		};

		for (const auto& candidate : candidates)
		{
			auto resolved = tryCandidate(candidate);
			if (!resolved.empty())
			{
				return resolved;
			}
		}

		std::string message = "Could not find any of these files:";
		for (const auto& candidate : candidates)
		{
			message += "\n - " + candidate.string();
		}

		throw std::runtime_error(message);
	}
}

int main()
{
	glfwInit();

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_SAMPLES, samples);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "Simulator", NULL, NULL);
	if (window == NULL)
	{
		std::cout << "Failed to create GLFW window" << std::endl;
		glfwTerminate();
		return -1;
	}
	glfwMakeContextCurrent(window);

	std::cout << "Current path: " << std::filesystem::current_path() << std::endl;

	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
	{
		std::cout << "Failed to initialize GLAD" << std::endl;
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}

	// ImGui setup
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO(); (void)io;

	// Style
	ImGui::StyleColorsDark();

	// Backends: GLFW + OpenGL3
	ImGui_ImplGlfw_InitForOpenGL(window, true);
	ImGui_ImplOpenGL3_Init("#version 330 core");

	//***

	const float planeHalfSize = 5000.0f;
	const float grassUvRepeat = 200.0f;

	std::vector<Vertex> groundVertices =
	{
		{{-planeHalfSize, -0.5f, -planeHalfSize}, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f}},
		{{ planeHalfSize, -0.5f, -planeHalfSize}, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, {grassUvRepeat, 0.0f}},
		{{ planeHalfSize, -0.5f,  planeHalfSize}, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, {grassUvRepeat, grassUvRepeat}},
		{{-planeHalfSize, -0.5f,  planeHalfSize}, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, {0.0f, grassUvRepeat}}
	};

	std::vector<GLuint> groundIndices =
	{
		0, 1, 2,
		0, 2, 3
	};

	glViewport(0, 0, WIDTH, HEIGHT);

	std::filesystem::path vertexShaderPath;
	std::filesystem::path fragmentShaderPath;
	std::filesystem::path geometryShaderPath;

	std::filesystem::path lightVertexShaderPath;
	std::filesystem::path lightFragmentShaderPath;

	std::filesystem::path texturePath;
	std::filesystem::path specularTexturePath;
	std::filesystem::path metalTexturePath;
	std::filesystem::path grassTexturePath;

	std::filesystem::path skyboxTopPath;
	std::filesystem::path skyboxBottomPath;
	std::filesystem::path skyboxBackPath;
	std::filesystem::path skyboxFrontPath;
	std::filesystem::path skyboxLeftPath;
	std::filesystem::path skyboxRightPath;

	std::filesystem::path skyboxVertexPath;
	std::filesystem::path skyboxFragmentPath;

	std::filesystem::path particleVertexPath;
	std::filesystem::path particleFragmentPath;

	try
	{
		vertexShaderPath = findExistingPath({
			"default.vert",
			"Tuulegeneraator/default.vert",
			"../../Shaders/default.vert"
		});
		fragmentShaderPath = findExistingPath({
			"default.frag",
			"Tuulegeneraator/default.frag",
			"../../Shaders/default.frag"
		});
		geometryShaderPath = findExistingPath({
			"default.geom",
			"Tuulegeneraator/default.geom",
			"../../Shaders/default.geom"
		});
		lightVertexShaderPath = findExistingPath({
			"light.vert",
			"Tuulegeneraator/light.vert",
			"../../Shaders/light.vert"
		});
		lightFragmentShaderPath = findExistingPath({
			"light.frag",
			"Tuulegeneraator/light.frag",
			"../../Shaders/light.frag"
		});
		skyboxVertexPath = findExistingPath({
			"skybox.vert",
			"Tuulegeneraator/skybox.vert",
			"../../Shaders/skybox.vert"
		});
		skyboxFragmentPath = findExistingPath({
			"skybox.frag",
			"Tuulegeneraator/skybox.frag",
			"../../Shaders/skybox.frag"
		});
		particleVertexPath = findExistingPath({
			"particle.vert",
			"Tuulegeneraator/particle.vert",
	        "../../Shaders/particle.vert"
		});
		particleFragmentPath = findExistingPath({
			"particle.frag",
			"Tuulegeneraator/particle.frag",
			"../../Shaders/particle.frag"
		});
		texturePath = findExistingPath({
			"planks.png",
			"Tuulegeneraator/planks.png",
			"../../Textures/planks.pngg",
			"../../Textures/planks.png"
		});
		specularTexturePath = findExistingPath({
			"planksSpec.png",
			"Tuulegeneraator/planksSpec.png",
			"../../Textures/planksSpec.png"
		});
		metalTexturePath = findExistingPath({
			"whitemetal512.png",
			"Tuulegeneraator/whitemetal512.png",
			"../../Textures/whitemetal512.png"
	    });
		grassTexturePath = findExistingPath({
			"green-grass-1024x1024.png",
			"Tuulegeneraator/green-grass-1024x1024.png",
			"../../Textures/green-grass-1024x1024.png"
		});
		skyboxTopPath = findExistingPath({
			"top.jpg",
			"Tuulegeneraator/top.jpg",
			"../../Skybox/top.jpg"
		});
		skyboxBottomPath = findExistingPath({
			"bottom.jpg",
			"Tuulegeneraator/bottom.jpg",
			"../../Skybox/bottom.jpg"
		});
		skyboxFrontPath = findExistingPath({
			"front.jpg",
			"Tuulegeneraator/front.jpg",
			"../../Skybox/front.jpg"
		});
		skyboxBackPath = findExistingPath({
			"back.jpg",
			"Tuulegeneraator/back.jpg",
			"../../Skybox/back.jpg"
		});
		skyboxLeftPath = findExistingPath({
			"left.jpg",
			"Tuulegeneraator/left.jpg",
			"../../Skybox/left.jpg"
		});
		skyboxRightPath = findExistingPath({
			"right.jpg",
			"Tuulegeneraator/right.jpg",
			"../../Skybox/right.jpg"
		});
	}
	catch (const std::exception& ex)
	{
		std::cout << ex.what() << std::endl;
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}

	Shader shaderProgram(vertexShaderPath.string().c_str(), fragmentShaderPath.string().c_str(), geometryShaderPath.string().c_str());
	Shader lightShader(lightVertexShaderPath.string().c_str(), lightFragmentShaderPath.string().c_str());
	Shader skyboxShader(skyboxVertexPath.string().c_str(), skyboxFragmentPath.string().c_str());
	Shader particleShader(particleVertexPath.string().c_str(), particleFragmentPath.string().c_str());

	Texture groundTex(grassTexturePath.string().c_str(), "diffuse", 0);
	std::vector<Texture> groundTextures = { groundTex };
	Mesh::PBRMaterial groundMaterial{};
	groundMaterial.baseColorFactor = glm::vec4(0.9f, 0.95f, 0.9f, 1.0f);
	groundMaterial.metallicFactor = 0.0f;
	groundMaterial.roughnessFactor = 1.3f;

	Mesh ground(groundVertices, groundIndices, groundTextures, groundMaterial);
	
	glm::vec4 lightColor = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);

	// Small point light near the scene center
	glm::vec3 lightPos = glm::vec3(153.0f, 10000.5f, 10000.5f);
	// Sun-like directional light
	glm::vec3 dirLightDirection = glm::normalize(glm::vec3(0.8f, -1.0f, 0.3f));
	float dirLightStrength = 1.0f;
	LightingUIState lightingUIState{};

	shaderProgram.Activate();
	glUniform4f(glGetUniformLocation(shaderProgram.ID, "lightColor"), lightColor.x, lightColor.y, lightColor.z, lightColor.w);
	glUniform3f(glGetUniformLocation(shaderProgram.ID, "lightPos"), lightPos.x, lightPos.y, lightPos.z);
	glUniform3f(glGetUniformLocation(shaderProgram.ID, "dirLightDirection"), dirLightDirection.x, dirLightDirection.y, dirLightDirection.z);
	glUniform1f(glGetUniformLocation(shaderProgram.ID, "dirLightStrength"), dirLightStrength);
	skyboxShader.Activate();
	glUniform1i(glGetUniformLocation(skyboxShader.ID, "skybox"), 0);

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_MULTISAMPLE);

	Camera camera(WIDTH, HEIGHT, glm::vec3(0.0f, 72.0f, 203.0f));

	//Model model("models/sword/scene.gltf");
	Model model("models/turbine/turbine.gltf");
	TurbineSimulationState turbineState{};
	WakeParticleSystem wakeParticles;
	wakeParticles.settings.rotorRadius = 45.0f;      
	wakeParticles.settings.tipSpawnRadius = 44.0f;

	double prevTime = 0.0;
	double crntTime = 0.0;
	double timeDiff;
	unsigned int counter = 0;

	unsigned int skyboxVAO, skyboxVBO, skyboxEBO;
	unsigned int lightVAO, lightVBO, lightEBO;
	glGenVertexArrays(1, &skyboxVAO);
	glGenBuffers(1, &skyboxVBO);
	glGenBuffers(1, &skyboxEBO);
	glBindVertexArray(skyboxVAO);
	glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), &skyboxVertices, GL_STATIC_DRAW);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, skyboxEBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(skyboxIndices), &skyboxIndices, GL_STATIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

	// Reuse cube geometry as a small visual marker for the light.
	glGenVertexArrays(1, &lightVAO);
	glGenBuffers(1, &lightVBO);
	glGenBuffers(1, &lightEBO);
	glBindVertexArray(lightVAO);
	glBindBuffer(GL_ARRAY_BUFFER, lightVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), &skyboxVertices, GL_STATIC_DRAW);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, lightEBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(skyboxIndices), &skyboxIndices, GL_STATIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

	std::string facesCubemap[6] =
	{
		skyboxRightPath.string().c_str(),
		skyboxLeftPath.string().c_str(),
		skyboxTopPath.string().c_str(),
		skyboxBottomPath.string().c_str(),
		skyboxFrontPath.string().c_str(),
		skyboxBackPath.string().c_str()
	};

	unsigned int  cubemapTexture;
	glGenTextures(1, &cubemapTexture);
	glBindTexture(GL_TEXTURE_CUBE_MAP, cubemapTexture);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

	for (unsigned int i = 0; i < 6; i++)
	{
		int width, height, nrChannels;
		unsigned char* data = stbi_load(facesCubemap[i].c_str(), &width, &height, &nrChannels, 0);
		if (data)
		{
			stbi_set_flip_vertically_on_load(false);
			glTexImage2D
			(
				GL_TEXTURE_CUBE_MAP_POSITIVE_X + i,
				0,
				GL_RGB,
				width,
				height,
				0,
				GL_RGB,
				GL_UNSIGNED_BYTE,
				data
			);
			stbi_image_free(data);
		}
		else
		{
			std::cout << "Failed to load texture: " << facesCubemap[i] << std::endl;
			stbi_image_free(data);
		}
	}

	while (!glfwWindowShouldClose(window))
	{
		static double previousFrameTime = glfwGetTime();
		const double currentFrameTime = glfwGetTime();
		const float dt = static_cast<float>(currentFrameTime - previousFrameTime);
		previousFrameTime = currentFrameTime;


		crntTime = glfwGetTime();
		timeDiff = crntTime - prevTime;
		counter++;
		if (timeDiff >= 1.0 / 30.0)
		{
			std::string FPS = std::to_string((1.0 / timeDiff) * counter);
			std::string ms = std::to_string((timeDiff / counter) * 1000);
			std::string newTitle = "Simulator - " + FPS + "FPS / " + ms + "ms";
			glfwSetWindowTitle(window, newTitle.c_str());
			prevTime = crntTime;
			counter = 0;	
		}

		glfwPollEvents();

		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();
		DrawLightingWindow(lightPos, dirLightDirection, dirLightStrength, lightingUIState);
		TurbinePhysics::Update(turbineState, dt);
		DrawTurbineWindow(turbineState);

		const glm::vec3 rotorCenter = model.GetRotorPivot(turbineState.nacelleYawDeg);
		const glm::vec3 rotorAxis = model.GetRotorAxis(turbineState.nacelleYawDeg);
		const float windDirectionRad = glm::radians(turbineState.windDirectionDeg);
		// Wind direction in this scene uses clockwise yaw in XZ world-space,
		// so Z uses negative sine to match turbine yaw orientation.
		const glm::vec3 windAxis = glm::normalize(glm::vec3(
			std::cos(windDirectionRad),
			0.0f,
			-std::sin(windDirectionRad)));

		wakeParticles.Update(
			turbineState,
			rotorCenter,
			rotorAxis,
			windAxis,
			dt,
			static_cast<float>(currentFrameTime));

		DrawWakeParticleWindow(wakeParticles.settings, wakeParticles.debug);

		glClearColor(0.05f, 0.10f, 0.20f, 0.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		if (!io.WantCaptureMouse && !io.WantCaptureKeyboard)
		{
			camera.Inputs(window);
		}

		camera.updateMatrix(45.0f, 0.1f, 3000.0f);

		// Rotate the directional light source around the scene.
		float lightAngle = static_cast<float>(glfwGetTime()) * 0.15f;

		// Allows the directional light to automatically follow the point light, or be independent
		
		if (lightingUIState.dirLightAutoFollowPointLight)
		{
			dirLightDirection = glm::normalize(-lightPos);
		}

		shaderProgram.Activate();
		glUniform3f(glGetUniformLocation(shaderProgram.ID, "lightPos"), lightPos.x, lightPos.y, lightPos.z);
		glUniform3f(glGetUniformLocation(shaderProgram.ID, "dirLightDirection"), dirLightDirection.x, dirLightDirection.y, dirLightDirection.z);
		glUniform1f(glGetUniformLocation(shaderProgram.ID, "dirLightStrength"), dirLightStrength);

		ground.Draw(shaderProgram, camera, glm::mat4(1.0f));
		model.Draw(
			shaderProgram,
			camera,
			turbineState.rotorAngleRad,
			turbineState.nacelleYawDeg,
			turbineState.bladePitchDeg,
			1.0f);

		lightShader.Activate();
		camera.Matrix(lightShader, "camMatrix");
		glm::mat4 lightModel = glm::mat4(1.0f);
		lightModel = glm::translate(lightModel, lightPos);
		lightModel = glm::scale(lightModel, glm::vec3(6.0f));
		glUniformMatrix4fv(glGetUniformLocation(lightShader.ID, "model"), 1, GL_FALSE, glm::value_ptr(lightModel));
		glUniform4f(glGetUniformLocation(lightShader.ID, "lightColor"), lightColor.x, lightColor.y, lightColor.z, lightColor.w);
		glBindVertexArray(lightVAO);
		glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
		glBindVertexArray(0);

		glDepthFunc(GL_LEQUAL);

		skyboxShader.Activate();
		glm::mat4 view = glm::mat4(1.0f);
		glm::mat4 projection = glm::mat4(1.0f);
		view = glm::mat4(glm::mat3(glm::lookAt(camera.Position, camera.Position + camera.Orientation, camera.Up)));
		projection = glm::perspective(glm::radians(45.0f), (float)WIDTH / HEIGHT, 0.1f, 100.0f);
		glUniformMatrix4fv(glGetUniformLocation(skyboxShader.ID, "view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(skyboxShader.ID, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

		glBindVertexArray(skyboxVAO);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_CUBE_MAP, cubemapTexture);
		glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
		glBindVertexArray(0);

		glDepthFunc(GL_LESS);

		wakeParticles.Draw(particleShader, camera);

		ImGui::Render();
		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
		
		glfwSwapBuffers(window);
	}

	shaderProgram.Delete();
	lightShader.Delete();
	skyboxShader.Delete();
	particleShader.Delete();

	glDeleteBuffers(1, &skyboxVBO);
	glDeleteBuffers(1, &skyboxEBO);
	glDeleteVertexArrays(1, &skyboxVAO);
	glDeleteTextures(1, &cubemapTexture);

	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();

	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}
