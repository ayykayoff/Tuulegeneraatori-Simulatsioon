#include "Interface.h"

#include <glm/glm.hpp>

#include <cmath>

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/trigonometric.hpp>

#include <imgui.h>

namespace
{
	glm::vec3 NormalizeSafe(glm::vec3 v)
	{
		const float len2 = glm::dot(v, v);
		if (len2 < 1e-6f)
		{
			return glm::vec3(0.0f, -1.0f, 0.0f);
		}
		return glm::normalize(v);
	}

	glm::vec3 DirFromAngles(float yawDeg, float pitchDeg)
	{
		const float yaw = glm::radians(yawDeg);
		const float pitch = glm::radians(pitchDeg);

		glm::vec3 d;
		d.x = cosf(pitch) * cosf(yaw);
		d.y = sinf(pitch);
		d.z = cosf(pitch) * sinf(yaw);
		return glm::normalize(d);
	}

	void AnglesFromDir(glm::vec3 dir, float& outYawDeg, float& outPitchDeg)
	{
		dir = NormalizeSafe(dir);
		outPitchDeg = glm::degrees(asinf(glm::clamp(dir.y, -1.0f, 1.0f)));
		outYawDeg = glm::degrees(atan2f(dir.z, dir.x));
	}
}

void DrawLightingWindow(
	glm::vec3& lightPos,
	glm::vec3& dirLightDirection,
	float& dirLightStrength,
	LightingUIState& uiState)
{
	ImGui::Begin("Lighting");

	ImGui::DragFloat3("lightPos", &lightPos.x, 10.0f, -20000.0f, 20000.0f, "%.1f");
	ImGui::SliderFloat("dirLightStrength", &dirLightStrength, 0.0f, 5.0f, "%.2f");

	ImGui::Checkbox("Auto follow point light", &uiState.dirLightAutoFollowPointLight);

	if (!uiState.dirLightAutoFollowPointLight)
	{
		ImGui::SeparatorText("Directional light direction");

		int mode = uiState.dirModeAngles ? 0 : 1;
		if (ImGui::RadioButton("Angles (yaw/pitch)", mode == 0))
		{
			mode = 0;
			AnglesFromDir(dirLightDirection, uiState.yawDeg, uiState.pitchDeg);
		}
		ImGui::SameLine();
		if (ImGui::RadioButton("Vector (xyz)", mode == 1))
		{
			mode = 1;
		}
		uiState.dirModeAngles = (mode == 0);

		if (uiState.dirModeAngles)
		{
			ImGui::SliderFloat("Yaw (deg)", &uiState.yawDeg, -180.0f, 180.0f, "%.1f");
			ImGui::SliderFloat("Pitch (deg)", &uiState.pitchDeg, -89.0f, 89.0f, "%.1f");

			dirLightDirection = DirFromAngles(uiState.yawDeg, uiState.pitchDeg);
		}
		else
		{
			const bool changed = ImGui::DragFloat3("dirLightDirection", &dirLightDirection.x, 0.01f, -1.0f, 1.0f, "%.3f");
			if (changed)
			{
				dirLightDirection = NormalizeSafe(dirLightDirection);
			}

			if (ImGui::Button("Normalize"))
			{
				dirLightDirection = NormalizeSafe(dirLightDirection);
			}
		}

		ImGui::Text("dirLightDirection len = %.3f", glm::length(dirLightDirection));
	}

	ImGui::End();
}

void DrawTurbineWindow(TurbineSimulationState& state)
{
	ImGui::Begin("Wind Turbine");
	constexpr float kAutomaticMaxWindSpeedMps = 25.0f;
	state.bladePitchControlEnabled = !state.manualPitchUiOverride;
	ImGui::SliderFloat("Wind Speed (m/s)", &state.windSpeedMps, 0.0f, 35.0f, "%.1f");
	ImGui::SliderFloat("Wind Direction (deg)", &state.windDirectionDeg, 0.0f, 360.0f, "%.1f");
	ImGui::SliderFloat("Cut-in wind (m/s)", &state.cutInWindMps, 0.0f, 20.0f, "%.1f");
	if (state.bladePitchControlEnabled)
	{
		state.cutOffWindMps = kAutomaticMaxWindSpeedMps;
		ImGui::Text("Automatic max wind speed: %.1f m/s (fixed)", kAutomaticMaxWindSpeedMps);
	}
	else
	{
		ImGui::SliderFloat("High-wind reference (m/s)", &state.cutOffWindMps, state.cutInWindMps + 0.1f, 40.0f, "%.1f");
	}
	ImGui::SliderFloat("Yaw Speed (deg/s)", &state.yawSpeedDegPerSec, 0.5f, 3.0f, "%.2f");
	ImGui::DragFloat("Rotor inertia I (kg*m^2)", &state.rotorInertia, 100000.0f, 1.0e6f, 1.0e8f, "%.0f");
	ImGui::Checkbox("Enable cut-in limit", &state.enableCutInLimit);
	ImGui::Checkbox("Enable overspeed brake", &state.enableCutOffBrake);
	ImGui::SliderFloat("Target rotor RPM", &state.desiredRotorRpm, 5.0f, 40.0f, "%.1f");
	ImGui::SliderFloat("Auto pitch gain", &state.overspeedPitchGain, 0.1f, 8.0f, "%.2f");
	ImGui::SliderFloat("Overspeed threshold (RPM)", &state.overspeedBrakeActivationRpm, 5.0f, 40.0f, "%.1f");
	ImGui::DragFloat("Emergency brake torque (Nm)", &state.emergencyBrakeTorqueNm, 50000.0f, 0.0f, 8.0e6f, "%.0f");

	ImGui::SeparatorText("Blade pitch");
	ImGui::Checkbox("Manual pitch override", &state.manualPitchUiOverride);
	state.bladePitchControlEnabled = !state.manualPitchUiOverride;
	ImGui::TextUnformatted(state.manualPitchUiOverride ? "Mode: manual pitch test" : "Mode: automatic collective pitch");

	if (state.manualPitchUiOverride)
	{
		ImGui::SliderFloat(
			"Manual target pitch",
			&state.targetBladePitchDeg,
			0.0f,
			90.0f,
			"%.1f deg");
	}

	ImGui::SliderFloat("Pitch rate (deg/s)", &state.pitchRateDegPerSec, 1.0f, 20.0f, "%.1f");

	if (ImGui::Button("Reset rotor"))
	{
		TurbinePhysics::Reset(state);
	}

	ImGui::Separator();
	ImGui::Text("Rotor RPM: %.2f", state.rotorRpm);
	ImGui::Text("Hub angle: %.1f deg", glm::degrees(state.rotorAngleRad));
	ImGui::Text("Nacelle yaw: %.1f deg (target %.1f)", state.nacelleYawDeg, state.windDirectionDeg);
	ImGui::Text("Yaw misalignment: %.1f deg", state.yawErrorDeg);
	ImGui::Text("Alignment efficiency: %.3f", state.yawAlignment01);
	ImGui::Text("Blade pitch current / target: %.1f / %.1f deg", state.bladePitchDeg, state.targetBladePitchDeg);
	ImGui::Text("Pitch efficiency: %.3f", state.pitchEffect01);
	ImGui::Text("Combined aero effect: %.3f", state.aeroEffect01);
	ImGui::Text("Target rotor RPM: %.1f", state.desiredRotorRpm);
	ImGui::Text("Overspeed threshold: %.1f RPM", state.overspeedBrakeActivationRpm);
	ImGui::Text("Auto pitch mode: %s", state.bladePitchControlEnabled ? "ON" : "OFF");
	ImGui::Text("Overspeed brake: %s", state.emergencyBrakeActive ? "ACTIVE" : "inactive");
	ImGui::Text("Generator RPM: %.1f", state.generatorRpm);
	ImGui::Text("Power (kW): %.0f", state.powerWatts / 1000.0f);
	ImGui::Text("Cut-in: %.1f m/s | High-wind reference: %.1f m/s", state.cutInWindMps, state.cutOffWindMps);
	const char* operatingRegionText = "Idle";
	if (state.operatingRegion == 1) operatingRegionText = "Inflow / below-rated";
	else if (state.operatingRegion == 2) operatingRegionText = "Rated region";
	else if (state.operatingRegion == 3) operatingRegionText = "High wind";
	else if (state.operatingRegion == 4) operatingRegionText = "Overspeed brake";
	ImGui::Text("Operating region: %s", operatingRegionText);

	if (!state.powerHistoryKw.empty())
	{
		ImGui::PlotLines("Power (kW)", state.powerHistoryKw.data(), static_cast<int>(state.powerHistoryKw.size()), 0, nullptr, 0.0f, 3200.0f, ImVec2(0, 90));
	}
	if (!state.rpmHistory.empty())
	{
		float rpmMax = 25.0f;
		for (const float sample : state.rpmHistory)
		{
			rpmMax = glm::max(rpmMax, sample + 1.0f);
		}
		ImGui::PlotLines("Rotor RPM history", state.rpmHistory.data(), static_cast<int>(state.rpmHistory.size()), 0, nullptr, 0.0f, rpmMax, ImVec2(0, 90));
	}
	ImGui::End();
}

void DrawWakeParticleWindow(WakeParticleSettings& settings, const WakeParticleDebugState& debug)
{
	ImGui::Begin("Wake Particles");
	settings.bladeCount = 3;
	settings.useInertia = false;
	settings.invertFlowDirection = false;

	ImGui::Checkbox("Enable wake particles", &settings.enabled);

	if (ImGui::Button("Reset to defaults"))
	{
		settings = WakeParticleSettings{};
		settings.bladeCount = 3;
		settings.useInertia = false;
		settings.invertFlowDirection = false;
	}

	ImGui::SeparatorText("Emission");
	ImGui::SliderInt("Max particles", &settings.maxParticles, 256, 10000);
	ImGui::SliderFloat("Particles / blade / sec", &settings.particlesPerBladePerSecond, 1.0f, 120.0f, "%.1f");
	ImGui::SliderFloat("Life (sec)", &settings.maxLifetimeSec, 1.0f, 20.0f, "%.1f");
	ImGui::SliderFloat("Wake length", &settings.maxWakeLength, 20.0f, 600.0f, "%.0f m");

	ImGui::SeparatorText("Wake swirl");
	ImGui::SliderFloat("Wake deficit strength", &settings.wakeDeficitStrength, 0.0f, 0.95f, "%.2f");
	ImGui::SliderFloat("Swirl strength", &settings.swirlStrength, 0.0f, 0.4f, "%.3f");
	ImGui::SliderFloat("Swirl decay", &settings.swirlDecay, 0.0f, 0.08f, "%.3f");

	ImGui::SeparatorText("Turbulence");
	ImGui::SliderFloat("Turbulence strength", &settings.turbulenceStrength, 0.0f, 1.0f, "%.2f");

	ImGui::SeparatorText("Look");
	ImGui::SliderFloat("Particle radius min", &settings.particleRadiusMin, 0.01f, 2.0f, "%.2f");
	ImGui::SliderFloat("Particle radius max", &settings.particleRadiusMax, 0.01f, 4.0f, "%.2f");
	ImGui::ColorEdit4("Particle color", &settings.particleColor.x);

	ImGui::Separator();
	ImGui::Text("Alive particles: %d", debug.aliveParticles);
	ImGui::Text("Spawn accumulator (total): %.2f", debug.spawnAccumulator);
	ImGui::Text("Spawn accumulator (inflow): %.2f", debug.inflowSpawnAccumulator);
	ImGui::Text("Spawn accumulator (tip): %.2f", debug.tipSpawnAccumulator);

	ImGui::End();
}
