#include "Interface.h"
#include "BemRotor.h"
#include <algorithm>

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

void DrawLightingWindow(glm::vec3& lightPos, glm::vec3& dirLightDirection, float& dirLightStrength, LightingUIState& uiState)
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

static void DrawDrivetrain(Drivetrain& drive)
{
	if (!ImGui::CollapsingHeader("Generator and gearbox"))
	{
		return;
	}

	constexpr auto clamp = ImGuiSliderFlags_AlwaysClamp;
	ImGui::DragFloat("Rated output (kW)", &drive.ratedKw, 10.0f, 1.0f, 100000.0f, "%.1f", clamp);
	ImGui::SliderFloat("Power limit", &drive.powerLimitPercent, 0.0f, 100.0f, "%.1f %%", clamp);
	ImGui::DragFloat("Gear ratio", &drive.gearRatio, 0.1f, 1.0f, 250.0f, "%.2f : 1", clamp);
	ImGui::DragFloat("Generator torque limit (Nm)", &drive.maxTorqueNm, 100.0f, 0.0f, 1.0e7f, "%.0f", clamp);
	ImGui::DragFloat("Generator max RPM", &drive.maxGeneratorRpm, 5.0f, 1.0f, 30000.0f, "%.1f", clamp);

	auto efficiencySlider = [](const char* label, float& efficiency)
	{
		float percent = efficiency * 100.0f;
		if (ImGui::SliderFloat(label, &percent, 1.0f, 100.0f, "%.2f %%", ImGuiSliderFlags_AlwaysClamp))
		{
			efficiency = percent / 100.0f;
		}
	};
	efficiencySlider("Gearbox efficiency", drive.gearboxEfficiency);
	efficiencySlider("Generator efficiency", drive.generatorEfficiency);
	if (ImGui::Button("Restore drivetrain defaults"))
	{
		drive = Drivetrain{};
	}
	drive.Validate();
	ImGui::Text("Combined efficiency: %.2f %%", drive.Efficiency() * 100.0f);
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
	ImGui::Checkbox("Enable speed brake and cut-out", &state.enableCutOffBrake);
	ImGui::SliderFloat("Target rotor RPM", &state.desiredRotorRpm, 5.0f, 40.0f, "%.1f");
	ImGui::SliderFloat("Auto pitch gain", &state.overspeedPitchGain, 0.1f, 8.0f, "%.2f");
	ImGui::SliderFloat("Overspeed threshold (RPM)", &state.overspeedBrakeActivationRpm, 5.0f, 40.0f, "%.1f");
	ImGui::DragFloat("Emergency brake torque (Nm)", &state.emergencyBrakeTorqueNm, 50000.0f, 0.0f, 8.0e6f, "%.0f");

	DrawDrivetrain(state.drive);

	ImGui::SeparatorText("Blade pitch");
	ImGui::Checkbox("Manual pitch override", &state.manualPitchUiOverride);
	state.bladePitchControlEnabled = !state.manualPitchUiOverride;
	ImGui::TextUnformatted(state.manualPitchUiOverride ? "Mode: manual pitch test" : "Mode: automatic collective pitch");

	if (state.manualPitchUiOverride)
	{
		ImGui::SliderFloat("Manual target pitch", &state.targetBladePitchDeg, 0.0f, 90.0f, "%.1f deg");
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
	ImGui::Text("Axial wind into BEM: %.2f m/s", state.axialWindMps);
	ImGui::Text("Blade pitch current / target: %.1f / %.1f deg", state.bladePitchDeg, state.targetBladePitchDeg);
	ImGui::Text("BEM thrust: %.2f kN", state.thrustN / 1000.0f);
	ImGui::Text("Startup or fallback sections: %d / 17", state.fallbackSections);
	ImGui::Text("Effective rotor target: %.2f RPM", TurbinePhysics::TargetRpm(state));
	ImGui::Text("Effective speed limit: %.2f RPM", TurbinePhysics::RotorLimitRpm(state));
	ImGui::Text("Auto pitch mode: %s", state.bladePitchControlEnabled ? "ON" : "OFF");
	ImGui::Text("Cut-out shutdown: %s", state.emergencyBrakeActive ? "ACTIVE" : "inactive");
	ImGui::Text("Speed brake: %.1f kNm | Rotor load: %.1f kNm", state.speedBrakeTorqueNm / 1000.0f, state.generatorTorqueNm / 1000.0f);
	ImGui::Text("Physical pitch beta: %.1f deg | Model angle: %.1f deg", state.bladePitchDeg, TurbinePhysics::GetModelPitchDeg(state));
	ImGui::TextUnformatted("BEM drives the rotor. Laboratory settings are independent.");
	ImGui::Text("Generator RPM: %.1f", state.generatorRpm);
	const auto& drive = state.drive;
	const float genTorque = state.generatorTorqueNm * drive.gearboxEfficiency / drive.gearRatio;
	ImGui::Text("Generator torque: %.1f / %.1f Nm", genTorque, drive.maxTorqueNm);
	ImGui::Text("Generator output: %.1f kW  |  Rated: %.1f kW", state.powerWatts / 1000.0f, drive.ratedKw);
	ImGui::Text("Electrical limit: %.1f kW", drive.PowerLimitWatts() / 1000.0f);
	ImGui::Text("Aerodynamic input at rotor: %.1f kW", state.shaftPowerWatts / 1000.0f);
	ImGui::Text("Cut-in: %.1f m/s | High-wind reference: %.1f m/s", state.cutInWindMps, state.cutOffWindMps);
	const char* operatingRegionText = "Idle";
	if (state.operatingRegion == 1)
	{
		operatingRegionText = "Inflow / below-rated";
	}
	else if (state.operatingRegion == 2)
	{
		operatingRegionText = "At power limit";
	}
	else if (state.operatingRegion == 3)
	{
		operatingRegionText = "High wind";
	}
	else if (state.operatingRegion == 4)
	{
		operatingRegionText = "Cut-out shutdown";
	}
	ImGui::Text("Operating region: %s", operatingRegionText);

	if (!state.powerHistoryKw.empty())
	{
		ImGui::Text("Generator output (kW) over %.1f s", (state.powerHistoryKw.size() - 1) * TurbinePhysics::HistoryPeriodSec);
		// Keep earlier samples visible if the generator is changed during a run.
		const float peakKw = *std::max_element(state.powerHistoryKw.begin(), state.powerHistoryKw.end());
		const float plotMaxKw = 1.05f * std::max(peakKw, drive.ratedKw);
		ImGui::PlotLines("##generatorPowerHistory", state.powerHistoryKw.data(), static_cast<int>(state.powerHistoryKw.size()), 0, nullptr,
		                 0.0f, plotMaxKw, ImVec2(0, 90));
	}
	if (!state.rpmHistory.empty())
	{
		float rpmMax = 25.0f;
		for (const float sample : state.rpmHistory)
		{
			rpmMax = glm::max(rpmMax, sample + 1.0f);
		}
		ImGui::PlotLines("Rotor RPM history", state.rpmHistory.data(), static_cast<int>(state.rpmHistory.size()), 0, nullptr, 0.0f, rpmMax,
		                 ImVec2(0, 90));
	}
	ImGui::End();
}

void DrawBemWindow(const TurbineSimulationState& state)
{
	static bool enabled = false;
	static bool followSimulation = false;
	static float wind = 8.0f, rpm = 12.0f, pitch = 0.0f, radius = 45.0f;
	ImGui::SetNextWindowPos(ImVec2(1480, 30), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(760, 120), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("BEM laboratory"))
	{
		ImGui::End();
		return;
	}
	ImGui::TextWrapped("The main rotor always uses BEM. This panel runs a separate calculation with the scaled NREL reference geometry.");
	if (ImGui::Checkbox("Enable laboratory preview", &enabled))
	{
		ImGui::SetWindowSize(ImVec2(760, enabled ? 540 : 120));
	}
	if (!enabled)
	{
		ImGui::End();
		return;
	}
	ImGui::Checkbox("Follow simulation inputs (read only)", &followSimulation);
	if (followSimulation)
	{
		wind = state.axialWindMps;
		rpm = state.rotorRpm;
		pitch = state.bladePitchDeg;
	}
	ImGui::BeginDisabled(followSimulation);
	ImGui::SliderFloat("Axial wind (m/s)", &wind, 0.0f, 40.0f);
	ImGui::SliderFloat("Rotor speed (RPM)", &rpm, 0.0f, 40.0f);
	ImGui::SliderFloat("Physical pitch beta (deg)", &pitch, 0.0f, 90.0f);
	ImGui::EndDisabled();
	ImGui::SliderFloat("Rotor radius (m)", &radius, 20.0f, 63.0f);
	const double omega = rpm * 2.0 * 3.141592653589793 / 60.0;
	const auto loads = BemRotor::Evaluate(wind, omega, pitch, radius);
	if (!loads.validInput)
	{
		ImGui::TextUnformatted("Invalid calculation inputs");
		ImGui::End();
		return;
	}
	const double power = loads.torqueNm * omega;
	ImGui::Text("Torque: %.2f kNm | Thrust: %.2f kN | BEM aerodynamic rotor power: %.2f kW", loads.torqueNm / 1000.0,
	            loads.thrustN / 1000.0, power / 1000.0);
	if (wind > 0.001f)
	{
		const double available = 0.5 * BemRotor::Density * 3.141592653589793 * radius * radius * wind * wind * wind;
		ImGui::Text("TSR: %.3f | Cp: %.4f | Ct: %.4f", omega * radius / wind, power / available, loads.thrustN * wind / available);
	}
	else
	{
		ImGui::TextUnformatted("TSR, Cp, Ct: undefined at zero wind");
	}
	ImGui::Text("Sections: %d | Uninduced / startup blend: %d", static_cast<int>(loads.sections.size()), loads.fallbackSections);
	ImGui::TextWrapped("17 sections, 8 polars; r/chord/dr scaled from 63 m. Quasi-steady axial flow, fixed polars; not calibrated to "
	                   "Vestas V90. Startup and failed induction use a blade-element fallback.");
	if (ImGui::BeginTable("BEM sections", 8, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY, ImVec2(0, 220)))
	{
		for (const char* label : {"r (m)", "chord (m)", "twist", "alpha", "a", "Q (kNm)", "T (kN)", "Induced"})
		{
			ImGui::TableSetupColumn(label);
		}
		ImGui::TableHeadersRow();
		for (const auto& section : loads.sections)
		{
			ImGui::TableNextRow();
			int column = 0;
			for (double value : {section.radiusM, section.chordM, section.twistDeg, section.alphaDeg, section.axialInduction,
			                     section.torqueNm / 1000, section.thrustN / 1000})
			{
				ImGui::TableSetColumnIndex(column++);
				ImGui::Text("%.3f", value);
			}
			ImGui::TableSetColumnIndex(7);
			ImGui::TextUnformatted(section.fullyInduced ? "yes" : "fallback");
		}
		ImGui::EndTable();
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
