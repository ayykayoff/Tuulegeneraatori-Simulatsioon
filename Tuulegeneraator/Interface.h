#pragma once

#include <glm/glm.hpp>
#include "TurbinePhysics.h"
#include "WakeParticles.h"

struct LightingUIState
{
	bool dirModeAngles = true;
	float yawDeg = 110.0f;
	float pitchDeg = -40.0f;
	bool dirLightAutoFollowPointLight = true;
};

void DrawLightingWindow(glm::vec3& lightPos, glm::vec3& dirLightDirection, float& dirLightStrength, LightingUIState& uiState);

void DrawTurbineWindow(TurbineSimulationState& state);
// Read-only access to the live simulation: calculations cannot drive the rotor.
void DrawBemWindow(const TurbineSimulationState& state);
void DrawWakeParticleWindow(WakeParticleSettings& settings, const WakeParticleDebugState& debug);
