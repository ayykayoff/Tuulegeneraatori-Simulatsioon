#pragma once

#include <vector>
#include <cstddef>
#include <cstdint>

#include <glad/glad.h>
#include <glm/glm.hpp>

#include "Camera.h"
#include "shaderClass.h"
#include "TurbinePhysics.h"

struct WakeParticleSettings
{
	bool enabled = true;
	bool useInertia = false;
	bool invertFlowDirection = false;

	int maxParticles = 3500;
	int bladeCount = 3;

	float rotorRadius = 45.0f;
	float tipSpawnRadius = 44.0f;
	float tipBand = 1.0f;
	float spawnOffsetDownstream = 1.5f;
	float particlesPerBladePerSecond = 48.0f;
	float inflowParticlesPerSecond = 32.0f;
	float inflowSpawnRadius = 55.0f;
	float inflowSpawnHalfDepth = 35.0f;
	float interactionHalfDepth = 7.0f;

	float maxLifetimeSec = 11.0f;
	float maxWakeLength = 280.0f;

	float particleRadiusMin = 0.14f;
	float particleRadiusMax = 0.42f;

	glm::vec4 particleColor = glm::vec4(0.84f, 0.91f, 1.00f, 0.20f);

	float axialSpeedScale = 1.00f;
	float wakeDeficitStrength = 0.32f;
	float wakeExpansion = 0.050f;
	float axialDecay = 0.012f;

	float swirlStrength = 0.12f;
	float swirlDecay = 0.017f;
	float coreRadius = 3.8f;
	float preDiskSwirl = 0.02f;
	float diskSwirl = 0.55f;
	float wakeSwirlGain = 1.0f;
	float diskTransitionWidth = 7.0f;
	float wakeBlendLength = 16.0f;
	float preDiskNoise = 0.20f;
	float diskNoise = 0.45f;
	float wakeNoiseGain = 1.00f;
	float inflowSwirlClamp = 0.06f;

	float turbulenceStrength = 0.33f;
	float interactionAxialSlowdown = 0.12f;
	float responseTimeSec = 0.18f;
};

struct WakeParticleDebugState
{
	int aliveParticles = 0;
	float spawnAccumulator = 0.0f;
	float inflowSpawnAccumulator = 0.0f;
	float tipSpawnAccumulator = 0.0f;
};

class WakeParticleSystem
{
public:
	WakeParticleSystem();
	~WakeParticleSystem();
	// Call while the OpenGL context is current; repeated calls are harmless.
	void ReleaseGpuResources();
	WakeParticleSystem(const WakeParticleSystem&) = delete;
	WakeParticleSystem& operator=(const WakeParticleSystem&) = delete;

	void Update(const TurbineSimulationState& turbineState, const glm::vec3& rotorCenter, const glm::vec3& rotorAxis,
	            const glm::vec3& windAxis, float dt, float absoluteTimeSec);

	void Draw(Shader& shader, Camera& camera);

	WakeParticleSettings settings;
	WakeParticleDebugState debug;

private:
	struct Particle
	{
		glm::vec3 position = glm::vec3(0.0f);
		glm::vec3 velocity = glm::vec3(0.0f);
		float age = 0.0f;
		float lifetime = 0.0f;
		float radius = 0.2f;
		float seed = 0.0f;
		float streamRadius = 0.0f;
	};

	enum class SpawnKind
	{
		Inflow = 0,
		TipWake = 1
	};

	struct RenderVertex
	{
		glm::vec3 position;
		float radius;
		glm::vec4 color;
	};

	std::vector<Particle> particles;
	std::vector<RenderVertex> renderVertices;

	GLuint vao = 0;
	GLuint vbo = 0;
	int gpuCapacity = 0;

	float currentTimeSec = 0.0f;
	std::uint32_t spawnCounter = 0;

	void EnsureGpuCapacity();
	void SpawnParticle(const TurbineSimulationState& turbineState, const glm::vec3& rotorCenter, const glm::vec3& rotorAxis,
	                   const glm::vec3& windAxis, int bladeIndex, SpawnKind spawnKind);

	glm::vec3 SampleFlowVelocity(const TurbineSimulationState& turbineState, const glm::vec3& rotorCenter, const glm::vec3& rotorAxis,
	                             const glm::vec3& windAxis, const glm::vec3& worldPos, float seed) const;

	static float Hash01(std::uint32_t x);
	static glm::vec3 BuildPerpendicular(const glm::vec3& axis);
	static void BuildRotorBasis(const glm::vec3& axis, glm::vec3& basisA, glm::vec3& basisB);
};
