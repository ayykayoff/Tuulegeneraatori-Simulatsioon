#include "WakeParticles.h"

#include <algorithm>
#include <cmath>

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/trigonometric.hpp>
#include <glm/gtx/quaternion.hpp>

namespace
{
	constexpr float PI = 3.14159265359f;
	constexpr float TWO_PI = 6.28318530718f;

	float SafeExp(float x)
	{
		return std::exp(glm::clamp(x, -80.0f, 80.0f));
	}

	float Smooth01(float edge0, float edge1, float x)
	{
		if (edge1 <= edge0)
		{
			return x >= edge1 ? 1.0f : 0.0f;
		}
		const float t = glm::clamp((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
		return t * t * (3.0f - 2.0f * t);
	}

	glm::vec3 SmoothNoise3D(const glm::vec3& p, float t, float seed)
	{
		glm::vec3 n;
		n.x = std::sin(p.y * 0.063f + p.z * 0.041f + t * 0.71f + seed * 13.1f) +
		      0.5f * std::cos(p.x * 0.027f - p.z * 0.052f + t * 0.43f + seed * 7.7f);

		n.y = std::sin(p.z * 0.057f + p.x * 0.036f + t * 0.67f + seed * 5.3f) +
		      0.5f * std::cos(p.y * 0.031f - p.x * 0.045f + t * 0.39f + seed * 17.9f);

		n.z = std::sin(p.x * 0.053f + p.y * 0.048f + t * 0.61f + seed * 11.2f) +
		      0.5f * std::cos(p.z * 0.029f - p.y * 0.044f + t * 0.47f + seed * 3.9f);

		return n * (1.0f / 1.5f);
	}

	glm::vec3 NormalizeOr(const glm::vec3& v, const glm::vec3& fallback)
	{
		const float len2 = glm::dot(v, v);
		if (len2 > 1e-8f)
		{
			return v * glm::inversesqrt(len2);
		}

		const float fallbackLen2 = glm::dot(fallback, fallback);
		if (fallbackLen2 > 1e-8f)
		{
			return fallback * glm::inversesqrt(fallbackLen2);
		}

		return glm::vec3(1.0f, 0.0f, 0.0f);
	}
}

WakeParticleSystem::WakeParticleSystem()
{
	glGenVertexArrays(1, &vao);
	glGenBuffers(1, &vbo);

	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);

	gpuCapacity = std::max(1, settings.maxParticles);
	glBufferData(GL_ARRAY_BUFFER, gpuCapacity * static_cast<GLsizeiptr>(sizeof(RenderVertex)), nullptr, GL_DYNAMIC_DRAW);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(RenderVertex), (void*)offsetof(RenderVertex, position));
	glEnableVertexAttribArray(0);

	glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, sizeof(RenderVertex), (void*)offsetof(RenderVertex, radius));
	glEnableVertexAttribArray(1);

	glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(RenderVertex), (void*)offsetof(RenderVertex, color));
	glEnableVertexAttribArray(2);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);

	particles.reserve(gpuCapacity);
	renderVertices.reserve(gpuCapacity);
}

WakeParticleSystem::~WakeParticleSystem()
{
	ReleaseGpuResources();
}

void WakeParticleSystem::ReleaseGpuResources()
{
	if (vbo != 0)
	{
		glDeleteBuffers(1, &vbo);
		vbo = 0;
	}
	if (vao != 0)
	{
		glDeleteVertexArrays(1, &vao);
		vao = 0;
	}
}

void WakeParticleSystem::EnsureGpuCapacity()
{
	const int wanted = std::max(1, settings.maxParticles);
	if (wanted == gpuCapacity)
	{
		return;
	}

	gpuCapacity = wanted;
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, gpuCapacity * static_cast<GLsizeiptr>(sizeof(RenderVertex)), nullptr, GL_DYNAMIC_DRAW);
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	if (static_cast<int>(particles.size()) > gpuCapacity)
	{
		particles.resize(gpuCapacity);
	}

	particles.reserve(gpuCapacity);
	renderVertices.reserve(gpuCapacity);
}

float WakeParticleSystem::Hash01(std::uint32_t x)
{
	x ^= x >> 17;
	x *= 0xed5ad4bbU;
	x ^= x >> 11;
	x *= 0xac4c1b51U;
	x ^= x >> 15;
	x *= 0x31848babU;
	x ^= x >> 14;

	return static_cast<float>(x & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
}

glm::vec3 WakeParticleSystem::BuildPerpendicular(const glm::vec3& axis)
{
	const glm::vec3 helper = (std::abs(axis.y) > 0.92f) ? glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(0.0f, 1.0f, 0.0f);
	return glm::normalize(glm::cross(axis, helper));
}

void WakeParticleSystem::BuildRotorBasis(const glm::vec3& axis, glm::vec3& basisA, glm::vec3& basisB)
{
	basisA = BuildPerpendicular(axis);
	basisB = glm::normalize(glm::cross(axis, basisA));
}

glm::vec3 WakeParticleSystem::SampleFlowVelocity(const TurbineSimulationState& turbineState, const glm::vec3& rotorCenter,
                                                 const glm::vec3& rotorAxis, const glm::vec3& windAxis, const glm::vec3& worldPos,
                                                 float seed) const
{
	const glm::vec3 rotorAxisN = NormalizeOr(rotorAxis, glm::vec3(1.0f, 0.0f, 0.0f));
	glm::vec3 transportAxis = NormalizeOr(windAxis, rotorAxisN);
	if (settings.invertFlowDirection)
	{
		transportAxis = -transportAxis;
	}

	const glm::vec3 rel = worldPos - rotorCenter;
	const float dRotor = glm::dot(rel, rotorAxisN);
	const float sWind = glm::dot(rel, transportAxis);
	const glm::vec3 radialVec = rel - rotorAxisN * dRotor;
	const float r = glm::length(radialVec);

	const float ambientSpeed = std::max(0.5f, turbineState.windSpeedMps * settings.axialSpeedScale);
	const float interactionHalfDepth = std::max(0.1f, settings.interactionHalfDepth);
	const float diskTransitionWidth = std::max(0.05f, settings.diskTransitionWidth);
	const float wakeBlendLength = std::max(0.5f, settings.wakeBlendLength);

	// Zone masks based on signed distance to rotor disk only.
	// dRotor < 0: upstream/inflow, dRotor ~= 0: near disk, dRotor > 0: downstream wake.
	const float upstreamMask = 1.0f - Smooth01(-interactionHalfDepth - diskTransitionWidth, -interactionHalfDepth, dRotor);
	const float wakeMask = Smooth01(interactionHalfDepth, interactionHalfDepth + wakeBlendLength, dRotor);
	const float diskMask = glm::clamp(1.0f - upstreamMask - wakeMask, 0.0f, 1.0f);
	const float wakeX = std::max(0.0f, dRotor);

	const float wakeRadius = settings.rotorRadius + settings.wakeExpansion * wakeX;
	const float wakeRadiusSafe = std::max(wakeRadius, 1.0f);

	const float gaussianMask = SafeExp(-(r * r) / (wakeRadiusSafe * wakeRadiusSafe));
	const float wakeDeficit = settings.wakeDeficitStrength * gaussianMask * SafeExp(-settings.axialDecay * wakeX);
	const float interactionSlowdown = settings.interactionAxialSlowdown * diskMask;
	const float axialDeficit = (wakeDeficit * wakeMask) + interactionSlowdown;

	glm::vec3 velocity = transportAxis * (ambientSpeed * (1.0f - axialDeficit));

	if (sWind >= -settings.inflowSpawnHalfDepth && sWind <= settings.maxWakeLength)
	{
		const float omega = turbineState.rotorRpm * (TWO_PI / 60.0f);
		const float gamma0 = settings.swirlStrength * omega * settings.rotorRadius * settings.rotorRadius;

		const float coreRadius = std::max(0.5f, settings.coreRadius + 0.015f * wakeX);
		float swirl = (gamma0 / (TWO_PI * (r + 0.35f))) * (1.0f - SafeExp(-(r * r) / (coreRadius * coreRadius))) *
		              SafeExp(-settings.swirlDecay * wakeX);

		const float tipSigma = std::max(settings.tipBand * 2.0f, 1.0f);
		const float tipMask = SafeExp(-((r - settings.tipSpawnRadius) * (r - settings.tipSpawnRadius)) / (tipSigma * tipSigma));
		const float preDiskSwirl = std::min(settings.preDiskSwirl, settings.inflowSwirlClamp);
		const float swirlFactor = (preDiskSwirl * upstreamMask) + (settings.diskSwirl * diskMask) +
		                          (settings.wakeSwirlGain * wakeMask * (0.45f + 0.55f * tipMask));

		swirl *= swirlFactor;

		glm::vec3 tangent = glm::vec3(0.0f);
		if (r > 1e-4f)
		{
			tangent = glm::normalize(glm::cross(rotorAxisN, radialVec));
		}
		else
		{
			tangent = BuildPerpendicular(rotorAxisN);
		}

		velocity += tangent * swirl;

		const float wakeNoiseDecay = SafeExp(-0.010f * wakeX);
		const float noiseZoneFactor =
		    (settings.preDiskNoise * upstreamMask) + (settings.diskNoise * diskMask) + (settings.wakeNoiseGain * wakeMask * wakeNoiseDecay);
		const float noiseAmp = settings.turbulenceStrength * ambientSpeed * noiseZoneFactor;
		velocity += SmoothNoise3D(worldPos, currentTimeSec, seed) * noiseAmp;
	}

	return velocity;
}

void WakeParticleSystem::SpawnParticle(const TurbineSimulationState& turbineState, const glm::vec3& rotorCenter, const glm::vec3& rotorAxis,
                                       const glm::vec3& windAxis, int bladeIndex, SpawnKind spawnKind)
{
	const glm::vec3 rotorAxisN = NormalizeOr(rotorAxis, glm::vec3(1.0f, 0.0f, 0.0f));
	glm::vec3 transportAxis = NormalizeOr(windAxis, rotorAxisN);
	if (settings.invertFlowDirection)
	{
		transportAxis = -transportAxis;
	}

	const std::uint32_t id = spawnCounter++;
	const float h0 = Hash01(id * 1664525u + 1013904223u);
	const float h1 = Hash01(id * 22695477u + 1u);
	const float h2 = Hash01(id * 1103515245u + 12345u);

	Particle p;
	p.seed = h2;
	p.age = 0.0f;
	p.lifetime = settings.maxLifetimeSec * glm::mix(0.85f, 1.18f, h1);
	p.radius = glm::mix(settings.particleRadiusMin, settings.particleRadiusMax, h0);
	p.streamRadius = 0.0f;

	if (spawnKind == SpawnKind::TipWake)
	{
		glm::vec3 rotorBasisA, rotorBasisB;
		BuildRotorBasis(rotorAxisN, rotorBasisA, rotorBasisB);

		const float phaseOffset = TWO_PI * static_cast<float>(bladeIndex) / static_cast<float>(std::max(1, settings.bladeCount));
		const float phase = turbineState.rotorAngleRad + phaseOffset;

		const glm::quat q = glm::angleAxis(phase, rotorAxisN);
		const glm::vec3 radialDir = glm::normalize(q * rotorBasisA);
		const glm::vec3 tangentialDir = glm::normalize(glm::cross(rotorAxisN, radialDir));

		const float spawnRadius = glm::clamp(settings.tipSpawnRadius + (h0 * 2.0f - 1.0f) * settings.tipBand, 0.0f, settings.rotorRadius);
		p.streamRadius = spawnRadius;

		p.position = rotorCenter + radialDir * spawnRadius + transportAxis * settings.spawnOffsetDownstream +
		             tangentialDir * ((h1 * 2.0f - 1.0f) * 0.33f);
	}
	else
	{
		glm::vec3 windBasisA, windBasisB;
		BuildRotorBasis(transportAxis, windBasisA, windBasisB);

		const float radius = settings.inflowSpawnRadius * std::sqrt(h0);
		const float theta = h1 * TWO_PI;
		const glm::vec3 radialDir = std::cos(theta) * windBasisA + std::sin(theta) * windBasisB;
		p.streamRadius = radius;

		p.position = rotorCenter + radialDir * radius - transportAxis * (settings.inflowSpawnHalfDepth * (0.4f + 0.6f * h2));
	}

	p.velocity = SampleFlowVelocity(turbineState, rotorCenter, rotorAxisN, transportAxis, p.position, p.seed);

	particles.push_back(p);
}

void WakeParticleSystem::Update(const TurbineSimulationState& turbineState, const glm::vec3& rotorCenter, const glm::vec3& rotorAxis,
                                const glm::vec3& windAxis, float dt, float absoluteTimeSec)
{
	currentTimeSec = absoluteTimeSec;
	EnsureGpuCapacity();

	if (!settings.enabled)
	{
		particles.clear();
		debug.aliveParticles = 0;
		debug.spawnAccumulator = 0.0f;
		debug.inflowSpawnAccumulator = 0.0f;
		debug.tipSpawnAccumulator = 0.0f;
		return;
	}

	const float rpmNorm = glm::clamp(turbineState.rotorRpm / TurbinePhysics::MaxRotorRpm, 0.0f, 1.0f);
	const float tipActivity = rpmNorm * rpmNorm;
	const float inflowActivity = Smooth01(1.0f, turbineState.cutInWindMps, turbineState.windSpeedMps);

	if (inflowActivity > 0.001f)
	{
		debug.inflowSpawnAccumulator += dt * settings.inflowParticlesPerSecond * inflowActivity;

		while (debug.inflowSpawnAccumulator >= 1.0f && static_cast<int>(particles.size()) < settings.maxParticles)
		{
			SpawnParticle(turbineState, rotorCenter, rotorAxis, windAxis, 0, SpawnKind::Inflow);
			debug.inflowSpawnAccumulator -= 1.0f;
		}
	}
	else
	{
		debug.inflowSpawnAccumulator = 0.0f;
	}

	if (tipActivity > 0.01f)
	{
		debug.tipSpawnAccumulator += dt * settings.particlesPerBladePerSecond * static_cast<float>(settings.bladeCount) * tipActivity;

		while (debug.tipSpawnAccumulator >= 1.0f && static_cast<int>(particles.size()) < settings.maxParticles)
		{
			const int bladeIndex = static_cast<int>(spawnCounter % static_cast<std::uint32_t>(std::max(1, settings.bladeCount)));
			SpawnParticle(turbineState, rotorCenter, rotorAxis, windAxis, bladeIndex, SpawnKind::TipWake);
			debug.tipSpawnAccumulator -= 1.0f;
		}
	}
	else
	{
		debug.tipSpawnAccumulator = 0.0f;
	}

	debug.spawnAccumulator = debug.inflowSpawnAccumulator + debug.tipSpawnAccumulator;

	const glm::vec3 rotorAxisN = NormalizeOr(rotorAxis, glm::vec3(1.0f, 0.0f, 0.0f));
	glm::vec3 transportAxis = NormalizeOr(windAxis, rotorAxisN);
	if (settings.invertFlowDirection)
	{
		transportAxis = -transportAxis;
	}

	for (std::size_t i = 0; i < particles.size();)
	{
		Particle& p = particles[i];
		p.age += dt;

		const glm::vec3 flowVelocity = SampleFlowVelocity(turbineState, rotorCenter, rotorAxisN, transportAxis, p.position, p.seed);

		if (settings.useInertia && settings.responseTimeSec > 1e-4f)
		{
			const float blend = glm::clamp(dt / settings.responseTimeSec, 0.0f, 1.0f);
			p.velocity += (flowVelocity - p.velocity) * blend;
		}
		else
		{
			p.velocity = flowVelocity;
		}

		p.position += p.velocity * dt;

		const float downstream = glm::dot(p.position - rotorCenter, transportAxis);
		const bool died =
		    (p.age >= p.lifetime) || (downstream > settings.maxWakeLength) || (downstream < -settings.inflowSpawnHalfDepth * 1.35f);

		if (died)
		{
			particles[i] = particles.back();
			particles.pop_back();
			continue;
		}

		++i;
	}

	debug.aliveParticles = static_cast<int>(particles.size());
}

void WakeParticleSystem::Draw(Shader& shader, Camera& camera)
{
	if (!settings.enabled || particles.empty())
	{
		return;
	}

	renderVertices.clear();
	renderVertices.reserve(particles.size());

	std::vector<std::size_t> order(particles.size());
	for (std::size_t i = 0; i < particles.size(); ++i)
	{
		order[i] = i;
	}

	std::sort(order.begin(), order.end(),
	          [&](std::size_t a, std::size_t b)
	          {
		          const float da = glm::dot(particles[a].position - camera.Position, particles[a].position - camera.Position);
		          const float db = glm::dot(particles[b].position - camera.Position, particles[b].position - camera.Position);
		          return da > db; // far to near
	          });

	for (std::size_t idx : order)
	{
		const Particle& p = particles[idx];
		const float lifeT = glm::clamp(p.age / std::max(p.lifetime, 1e-3f), 0.0f, 1.0f);

		const float fadeIn = glm::smoothstep(0.0f, 0.08f, lifeT);
		const float fadeOut = 1.0f - glm::smoothstep(0.65f, 1.0f, lifeT);

		RenderVertex rv;
		rv.position = p.position;
		rv.radius = p.radius * glm::mix(0.90f, 1.50f, lifeT);
		rv.color = settings.particleColor;
		rv.color.a *= fadeIn * fadeOut;

		renderVertices.push_back(rv);
	}

	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferSubData(GL_ARRAY_BUFFER, 0, static_cast<GLsizeiptr>(renderVertices.size() * sizeof(RenderVertex)), renderVertices.data());
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	glEnable(GL_PROGRAM_POINT_SIZE);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDepthMask(GL_FALSE);

	shader.Activate();
	camera.Matrix(shader, "camMatrix");

	glUniform3f(glGetUniformLocation(shader.ID, "camPos"), camera.Position.x, camera.Position.y, camera.Position.z);

	const float fovDeg = 45.0f;
	const float pointScale = (static_cast<float>(camera.height) * 0.5f) / std::tan(glm::radians(fovDeg) * 0.5f);
	glUniform1f(glGetUniformLocation(shader.ID, "pointScale"), pointScale);
	glUniform1f(glGetUniformLocation(shader.ID, "minPointSize"), 2.0f);
	glUniform1f(glGetUniformLocation(shader.ID, "maxPointSize"), 48.0f);

	glBindVertexArray(vao);
	glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(renderVertices.size()));
	glBindVertexArray(0);

	glDepthMask(GL_TRUE);
	glDisable(GL_BLEND);
}
