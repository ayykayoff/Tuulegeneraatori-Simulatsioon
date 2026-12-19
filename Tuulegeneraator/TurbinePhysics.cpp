#include "TurbinePhysics.h"
#include "BemRotor.h"

#include <algorithm>
#include <cmath>

namespace
{
	struct PowerPoint
	{
		float windSpeedMps;
		float powerWatts;
	};

	constexpr float PI = 3.14159265359f;
	constexpr float FullTurnDeg = 360.0f;
	constexpr float HalfTurnDeg = 180.0f;

	float WrapDegrees(float degrees)
	{
		float wrapped = std::fmod(degrees, FullTurnDeg);
		if (wrapped < 0.0f)
		{
			wrapped += FullTurnDeg;
		}
		return wrapped;
	}

	float ShortestSignedAngleDelta(float fromDeg, float toDeg)
	{
		float delta = std::fmod(toDeg - fromDeg, FullTurnDeg);
		if (delta > HalfTurnDeg)
		{
			delta -= FullTurnDeg;
		}
		else if (delta < -HalfTurnDeg)
		{
			delta += FullTurnDeg;
		}
		return delta;
	}

	float Smooth01(float edge0, float edge1, float x)
	{
		if (edge1 <= edge0)
		{
			return x >= edge1 ? 1.0f : 0.0f;
		}
		const float t = std::clamp((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
		return t * t * (3.0f - 2.0f * t);
	}

	// For future me: this table is only for comparing steady runs. The graph uses the actual generator load.
	const std::vector<PowerPoint> kPowerCurve = {{0.0f, 0.0f},        {3.5f, 0.0f},        {8.0f, 800000.0f},
	                                             {12.0f, 2000000.0f}, {16.5f, 3000000.0f}, {25.0f, 3000000.0f}};

	void PushHistorySample(std::vector<float>& history, float value)
	{
		history.push_back(value);
		if (history.size() > TurbinePhysics::HistorySamples)
		{
			history.erase(history.begin());
		}
	}
}

void Drivetrain::Validate()
{
	const Drivetrain defaults;
	auto valid = [](float value, float fallback, float low, float high)
	{
		return std::isfinite(value) ? std::clamp(value, low, high) : fallback;
	};
	ratedKw = valid(ratedKw, defaults.ratedKw, 1.0f, 100000.0f);
	powerLimitPercent = valid(powerLimitPercent, defaults.powerLimitPercent, 0.0f, 100.0f);
	gearRatio = valid(gearRatio, defaults.gearRatio, 1.0f, 250.0f);
	gearboxEfficiency = valid(gearboxEfficiency, defaults.gearboxEfficiency, 0.01f, 1.0f);
	generatorEfficiency = valid(generatorEfficiency, defaults.generatorEfficiency, 0.01f, 1.0f);
	maxTorqueNm = valid(maxTorqueNm, defaults.maxTorqueNm, 0.0f, 1.0e7f);
	maxGeneratorRpm = valid(maxGeneratorRpm, defaults.maxGeneratorRpm, 1.0f, 30000.0f);
}

float Drivetrain::Efficiency() const
{
	return gearboxEfficiency * generatorEfficiency;
}

float Drivetrain::PowerLimitWatts() const
{
	return ratedKw * 1000.0f * (powerLimitPercent / 100.0f);
}

float Drivetrain::RotorLoadLimit(float omega) const
{
	if (omega <= 0.0f)
	{
		return 0.0f;
	}

	// The torque slider is on the generator side. Convert it back to the rotor here.
	const float torqueLimit = maxTorqueNm * gearRatio / gearboxEfficiency;
	const float powerLimit = PowerLimitWatts() / (Efficiency() * omega);
	return std::min(torqueLimit, powerLimit);
}

float TurbinePhysics::RotorLimitRpm(const TurbineSimulationState& state)
{
	const float gearboxLimit = state.drive.maxGeneratorRpm / state.drive.gearRatio;
	return std::min(std::max(1.0f, state.overspeedBrakeActivationRpm), gearboxLimit);
}

float TurbinePhysics::TargetRpm(const TurbineSimulationState& state)
{
	const float limit = RotorLimitRpm(state);
	// Leave room for the pitch motor before the speed brake kicks in.
	return std::min(std::max(0.5f, state.desiredRotorRpm), limit - std::min(0.5f, 0.1f * limit));
}

float TurbinePhysics::GetPowerFromCurve(float windSpeedMps)
{
	if (windSpeedMps < 0.0f)
	{
		return 0.0f;
	}

	if (windSpeedMps <= kPowerCurve.front().windSpeedMps)
	{
		return kPowerCurve.front().powerWatts;
	}

	for (size_t i = 1; i < kPowerCurve.size(); ++i)
	{
		const auto& left = kPowerCurve[i - 1];
		const auto& right = kPowerCurve[i];
		if (windSpeedMps <= right.windSpeedMps)
		{
			const float segment = right.windSpeedMps - left.windSpeedMps;
			const float t = segment > 0.0f ? (windSpeedMps - left.windSpeedMps) / segment : 0.0f;
			return left.powerWatts + t * (right.powerWatts - left.powerWatts);
		}
	}

	return kPowerCurve.back().powerWatts;
}

namespace
{
	constexpr float shaftFriction = 1.0e4f;
	constexpr float optimalTsr = 7.55f;
	constexpr float radius = 45.0f;
	constexpr float peakCp = 0.482f;
	constexpr float windTorqueScale = 0.5f * 1.225f * PI * radius * radius * radius;
	constexpr float torqueGain = windTorqueScale * radius * radius * peakCp / (optimalTsr * optimalTsr * optimalTsr);

	float FindPitch(TurbineSimulationState& state, float wind, float omega, float load)
	{
		auto& trim = state.trim;
		if (std::abs(trim.wind - wind) < 0.02f && trim.omega == omega && trim.load == load)
		{
			return trim.pitch;
		}

		// Find the pitch that balances the generator and shaft losses at target RPM.
		float low = 0.0f;
		float high = 90.0f;
		if (wind > 0.0f && BemRotor::Evaluate(wind, omega, low, radius).torqueNm > load)
		{
			for (int i = 0; i < 13; ++i)
			{
				const float mid = 0.5f * (low + high);
				if (BemRotor::Evaluate(wind, omega, mid, radius).torqueNm > load)
				{
					low = mid;
				}
				else
				{
					high = mid;
				}
			}
			low = high;
		}
		trim = {wind, omega, load, low};
		return low;
	}

	void UpdateYaw(TurbineSimulationState& state, float dt)
	{
		const float targetYaw = WrapDegrees(state.windDirectionDeg);
		state.nacelleYawDeg = WrapDegrees(state.nacelleYawDeg);
		const float yawStep = std::max(state.yawSpeedDegPerSec, 0.0f) * dt;
		state.nacelleYawDeg =
		    WrapDegrees(state.nacelleYawDeg + std::clamp(ShortestSignedAngleDelta(state.nacelleYawDeg, targetYaw), -yawStep, yawStep));
		state.yawErrorDeg = ShortestSignedAngleDelta(state.nacelleYawDeg, targetYaw);
		// The axial solver gets the flow through the disc once, before calculating the forces.
		state.axialWindMps = std::abs(state.yawErrorDeg) < 90.0f ? state.windSpeedMps * std::cos(state.yawErrorDeg * PI / 180.0f) : 0.0f;
	}

	void UpdatePitch(TurbineSimulationState& state, float dt, float targetRpm, bool feather)
	{
		const float targetOmega = targetRpm * (2.0f * PI / 60.0f);
		const float targetLoad = state.drive.RotorLoadLimit(targetOmega) + shaftFriction * targetOmega;
		const float equilibriumPitch = state.bladePitchControlEnabled && !feather && state.rotorRpm > 0.5f * targetRpm
		                                   ? FindPitch(state, state.axialWindMps, targetOmega, targetLoad)
		                                   : 0.0f;
		const float feedforward = equilibriumPitch * Smooth01(0.5f * targetRpm, 0.9f * targetRpm, state.rotorRpm);
		const float rpmError = state.rotorRpm - targetRpm;
		const float kp = std::max(state.overspeedPitchGain, 0.0f);
		if (state.bladePitchControlEnabled && !state.previousAutoPitch)
		{
			state.pitchIntegralDeg = state.bladePitchDeg - feedforward - kp * rpmError;
		}
		state.previousAutoPitch = state.bladePitchControlEnabled;
		if (state.bladePitchControlEnabled)
		{
			if (feather)
			{
				state.targetBladePitchDeg = 90.0f;
				state.pitchIntegralDeg = 0.0f;
			}
			else
			{
				// The pitch motor needs time to catch up. Stop adding error while it moves at full speed.
				const float command = feedforward + kp * rpmError + state.pitchIntegralDeg;
				const bool pushingUp = rpmError > 0 && (command >= 90 || command > state.bladePitchDeg + 1);
				const bool pushingDown = rpmError < 0 && (command <= 0 || command < state.bladePitchDeg - 1);
				if (!pushingUp && !pushingDown)
				{
					state.pitchIntegralDeg += 0.6f * rpmError * dt;
				}
				state.pitchIntegralDeg = std::clamp(state.pitchIntegralDeg, -90.0f, 90.0f);
				state.targetBladePitchDeg = feedforward + kp * rpmError + state.pitchIntegralDeg;
			}
		}
		state.targetBladePitchDeg = std::clamp(state.targetBladePitchDeg, 0.0f, 90.0f);
		const float pitchStep = std::max(state.pitchRateDegPerSec, 0.0f) * dt;
		state.bladePitchDeg += std::clamp(state.targetBladePitchDeg - state.bladePitchDeg, -pitchStep, pitchStep);
	}

	void UpdateStep(TurbineSimulationState& state, float dt)
	{
		state.cutInWindMps = std::clamp(state.cutInWindMps, 0.0f, 35.0f);
		state.cutOffWindMps = std::clamp(state.cutOffWindMps, state.cutInWindMps + 0.1f, 40.0f);
		state.windSpeedMps = std::max(0.0f, state.windSpeedMps);
		state.rotorRpm = std::max(0.0f, state.rotorRpm);
		state.bladePitchDeg = std::clamp(state.bladePitchDeg, 0.0f, 90.0f);
		state.bladePitchControlEnabled = !state.manualPitchUiOverride;

		UpdateYaw(state, dt);
		const bool highWind = state.windSpeedMps >= state.cutOffWindMps;
		const bool belowCutIn = state.enableCutInLimit && state.windSpeedMps < state.cutInWindMps;
		// Only cut-out latches shutdown. Routine speed regulation must not stop the rotor.
		if (!state.enableCutOffBrake)
		{
			state.emergencyBrakeActive = false;
		}
		else if (highWind)
		{
			state.emergencyBrakeActive = true;
		}
		else if (state.windSpeedMps <= std::max(0.0f, state.cutOffWindMps - 2.0f))
		{
			state.emergencyBrakeActive = false;
		}

		const float limitRpm = TurbinePhysics::RotorLimitRpm(state);
		const float targetRpm = TurbinePhysics::TargetRpm(state);
		const float omega = state.rotorRpm * (2.0f * PI / 60.0f);
		if (belowCutIn)
		{
			state.axialWindMps = 0.0f;
		}
		const bool unloaded = state.drive.PowerLimitWatts() == 0 || state.drive.maxTorqueNm == 0;
		UpdatePitch(state, dt, targetRpm, highWind || state.emergencyBrakeActive || unloaded);
		// At steady speed the same inputs can repeat for thousands of time steps.
		auto& sample = state.lastLoad;
		if (sample.wind != state.axialWindMps || sample.omega != omega || sample.pitch != state.bladePitchDeg)
		{
			const auto loads = BemRotor::Evaluate(state.axialWindMps, omega, state.bladePitchDeg, radius);
			sample = {
			    state.axialWindMps,    omega, state.bladePitchDeg, static_cast<float>(loads.torqueNm), static_cast<float>(loads.thrustN),
			    loads.fallbackSections};
		}
		state.aeroTorqueNm = sample.torque;
		state.thrustN = sample.thrust;
		state.fallbackSections = sample.fallback;
		state.shaftPowerWatts = state.aeroTorqueNm * omega;

		float load = 0.0f;
		if (omega > 0 && !belowCutIn && !highWind && !state.emergencyBrakeActive)
		{
			const float loadLimit = state.drive.RotorLoadLimit(omega);
			const float optimalTorque = std::min(torqueGain * omega * omega, loadLimit);
			load = optimalTorque + Smooth01(0.85f * targetRpm, targetRpm, state.rotorRpm) * (loadLimit - optimalTorque);
		}
		const float friction = shaftFriction * omega;
		const float inertia = std::max(state.rotorInertia, 1.0f);
		float brake = 0.0f;
		const float availableBrake = std::max(state.emergencyBrakeTorqueNm, 0.0f);
		if (state.emergencyBrakeActive)
		{
			brake = availableBrake;
		}
		else if (state.enableCutOffBrake)
		{
			const float limitOmega = limitRpm * (2.0f * PI / 60.0f);
			const float allowedAcceleration = (limitOmega - omega) / (omega <= limitOmega ? dt : 0.5f);
			brake = std::clamp(state.aeroTorqueNm - load - friction - inertia * allowedAcceleration, 0.0f, availableBrake);
		}
		state.generatorTorqueNm = load;
		state.speedBrakeTorqueNm = brake;
		const float nextOmega = std::max(0.0f, omega + dt * (state.aeroTorqueNm - load - friction - brake) / inertia);
		state.rotorRpm = nextOmega * (60.0f / (2.0f * PI));
		state.rotorAngleRad = std::fmod(state.rotorAngleRad + nextOmega * dt, 2.0f * PI);
		state.generatorRpm = state.rotorRpm * state.drive.gearRatio;
		state.powerWatts = std::clamp(state.drive.Efficiency() * load * omega, 0.0f, state.drive.PowerLimitWatts());
		state.expectedPowerWatts = TurbinePhysics::GetPowerFromCurve(state.windSpeedMps);
		if (state.emergencyBrakeActive)
		{
			state.operatingRegion = 4;
		}
		else if (highWind)
		{
			state.operatingRegion = 3;
		}
		else if (belowCutIn || unloaded)
		{
			state.operatingRegion = 0;
		}
		else
		{
			state.operatingRegion = state.powerWatts >= 0.99f * state.drive.PowerLimitWatts() ? 2 : 1;
		}
	}
}

void TurbinePhysics::Update(TurbineSimulationState& state, float dt)
{
	if (!std::isfinite(dt) || dt <= 0.0f)
	{
		return;
	}
	state.drive.Validate();
	// Treat long stalls as pauses, and limit the integration step to 10 ms.
	const float duration = std::min(dt, 0.25f);
	const int steps = static_cast<int>(std::ceil(duration / 0.01f));
	const float step = duration / steps;
	if (state.powerHistoryKw.empty())
	{
		PushHistorySample(state.powerHistoryKw, state.powerWatts / 1000.0f);
		PushHistorySample(state.rpmHistory, state.rotorRpm);
	}
	for (int i = 0; i < steps; ++i)
	{
		UpdateStep(state, step);
		state.historyElapsedSec += static_cast<double>(duration) / steps;
		if (state.historyElapsedSec + 1e-7 >= HistoryPeriodSec)
		{
			state.historyElapsedSec -= HistoryPeriodSec;
			PushHistorySample(state.powerHistoryKw, state.powerWatts / 1000.0f);
			PushHistorySample(state.rpmHistory, state.rotorRpm);
		}
	}
}

float TurbinePhysics::GetModelPitchDeg(const TurbineSimulationState& state)
{
	return 90.0f - std::clamp(state.bladePitchDeg, 0.0f, 90.0f);
}

void TurbinePhysics::Reset(TurbineSimulationState& state)
{
	state.nacelleYawDeg = WrapDegrees(state.windDirectionDeg);
	state.rotorRpm = state.rotorAngleRad = state.generatorRpm = 0.0f;
	state.powerWatts = state.expectedPowerWatts = 0.0f;
	state.aeroTorqueNm = state.shaftPowerWatts = 0.0f;
	state.generatorTorqueNm = state.speedBrakeTorqueNm = 0.0f;
	state.pitchIntegralDeg = 0.0f;
	state.manualPitchUiOverride = false;
	state.bladePitchControlEnabled = state.previousAutoPitch = true;
	state.bladePitchDeg = state.targetBladePitchDeg = 0.0f;
	state.yawErrorDeg = 0.0f;
	state.axialWindMps = state.thrustN = 0.0f;
	state.fallbackSections = 0;
	state.trim = {};
	state.lastLoad = {};
	state.emergencyBrakeActive = false;
	state.operatingRegion = 0;
	state.powerHistoryKw.clear();
	state.historyElapsedSec = 0.0;
	state.rpmHistory.clear();
}
