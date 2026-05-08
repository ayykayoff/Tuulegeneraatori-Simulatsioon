#include "TurbinePhysics.h"

#include <algorithm>
#include <cmath>
#include <glm/common.hpp>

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
		const float t = glm::clamp((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
		return t * t * (3.0f - 2.0f * t);
	}

	float YawAlignmentFactor(const TurbineSimulationState& state, float yawAbsDeg)
	{
		(void)state;
		constexpr float startDeg = 20.0f;
		constexpr float endDeg = 85.0f;
		return 1.0f - Smooth01(startDeg, endDeg, yawAbsDeg);
	}

	float PitchEffectivenessFactor(float bladePitchDeg)
	{
		const float pitch = glm::clamp(bladePitchDeg, 0.0f, 90.0f);
		if (pitch <= 60.0f)
		{
			return Smooth01(0.0f, 60.0f, pitch);
		}
		return 1.0f - Smooth01(60.0f, 90.0f, pitch);
	}


	//For future me: need to change this - not usable for pitch control mode, and also not very accurate for real turbine, but good enough for demonstration purposes
	const std::vector<PowerPoint> kPowerCurve =
	{
		{0.0f, 0.0f},
		{3.5f, 0.0f},
		{8.0f, 800000.0f},
		{12.0f, 2000000.0f},
		{16.5f, 3000000.0f},
		{25.0f, 3000000.0f}
	};

	void PushHistorySample(std::vector<float>& history, float value)
	{
		history.push_back(value);
		if (history.size() > TurbinePhysics::HistorySamples)
		{
			history.erase(history.begin());
		}
	}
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

void TurbinePhysics::Update(TurbineSimulationState& state, float dt)
{
	constexpr float kRatedWindMps = 12.0f;
	constexpr float kMaxWindAutoMode = 25.0f;

	if (dt <= 0.0f)
	{
		return;
	}

	state.cutInWindMps = glm::clamp(state.cutInWindMps, 0.0f, 35.0f);
	if (state.bladePitchControlEnabled)
	{
		state.cutOffWindMps = kMaxWindAutoMode;
	}
	state.cutOffWindMps = glm::clamp(state.cutOffWindMps, state.cutInWindMps + 0.1f, 40.0f);
	const float cutInWindMps = state.cutInWindMps;
	const float cutOffWindMps = state.cutOffWindMps;

	const float targetYawDeg = WrapDegrees(state.windDirectionDeg);
	state.nacelleYawDeg = WrapDegrees(state.nacelleYawDeg);
	const float yawDelta = ShortestSignedAngleDelta(state.nacelleYawDeg, targetYawDeg);
	const float maxYawStep = std::max(state.yawSpeedDegPerSec, 0.0f) * dt;
	const float yawStep = std::clamp(yawDelta, -maxYawStep, maxYawStep);
	state.nacelleYawDeg = WrapDegrees(state.nacelleYawDeg + yawStep);

	state.yawErrorDeg = ShortestSignedAngleDelta(state.nacelleYawDeg, targetYawDeg);
	const float yawAbsDeg = std::abs(state.yawErrorDeg);
	const float alignment01 = YawAlignmentFactor(state, yawAbsDeg);
	constexpr float kYawAlignmentExponent = 2.0f;
	const float alignmentShaped = std::pow(alignment01, kYawAlignmentExponent);

	if (state.bladePitchControlEnabled)
	{
		state.desiredRotorRpm = std::max(0.0f, state.desiredRotorRpm);
		// Automatic pitch control rules
		const float targetRPM = state.desiredRotorRpm;
		constexpr float kMaxPowerPitch = 60.0f;
		constexpr float kShutdownPitch = 90.0f;

		if (state.windSpeedMps > kMaxWindAutoMode || state.emergencyBrakeActive)
		{
			// 90 degree if speed is above max or brake is active - feather the blades to stop the rotor
			state.targetBladePitchDeg = kShutdownPitch;
		}
		else
		{
			// Target RPM for automatic pitch control
			float rpmError = state.rotorRpm - targetRPM;

			// Coefficient to control how aggressively the pitch responds to RPM error
			float pitchGain = 2.0f;

			// If RPM is above target -> error is positive -> angle increases towards 90 (reducing thrust)
			// If RPM is below target -> error is negative -> angle decreases towards 60 (increasing thrust)
			state.targetBladePitchDeg += rpmError * pitchGain * dt;

			// The controller is not allowed to go beyond [60, 90]
			state.targetBladePitchDeg = std::clamp(state.targetBladePitchDeg, kMaxPowerPitch, kShutdownPitch);
		}
	}
	else
	{
		state.targetBladePitchDeg = glm::clamp(state.targetBladePitchDeg, 0.0f, 90.0f);
	}

	const float pitchRate = std::max(0.0f, state.pitchRateDegPerSec);
	const float maxPitchStep = pitchRate * dt;
	const float pitchDelta = state.targetBladePitchDeg - state.bladePitchDeg;
	state.bladePitchDeg += std::clamp(pitchDelta, -maxPitchStep, maxPitchStep);
	state.bladePitchDeg = glm::clamp(state.bladePitchDeg, 0.0f, 90.0f);

	state.pitchEffect01 = PitchEffectivenessFactor(state.bladePitchDeg);
	state.yawAlignment01 = alignment01;
	state.aeroEffect01 = glm::clamp(alignmentShaped * state.pitchEffect01, 0.0f, 1.0f);

	float basePowerWatts = GetPowerFromCurve(state.windSpeedMps);

	if (state.enableCutInLimit && state.windSpeedMps < cutInWindMps)
	{
		basePowerWatts = 0.0f;
	}

	float aerodynamicPowerWatts = basePowerWatts * state.aeroEffect01;

	const float omegaRadSafe = std::max(state.rotorRpm * (2.0f * PI / 60.0f), 0.15f);
	const float aerodynamicTorqueNm = aerodynamicPowerWatts / omegaRadSafe;

	float resistanceTorqueNm = 50000.0f * omegaRadSafe + 20000.0f * omegaRadSafe * omegaRadSafe;
	constexpr float kMisalignmentBrakeStartDeg = 45.0f;
	constexpr float kMisalignmentBrakeEndDeg = 95.0f;
	constexpr float kMisalignmentBrakeTorqueNm = 1400000.0f;
	const float misalignmentBrake01 = Smooth01(kMisalignmentBrakeStartDeg, kMisalignmentBrakeEndDeg, yawAbsDeg);
	resistanceTorqueNm += kMisalignmentBrakeTorqueNm * misalignmentBrake01;
	state.overspeedBrakeActivationRpm = std::max(0.0f, state.overspeedBrakeActivationRpm);
	state.emergencyBrakeTorqueNm = std::max(0.0f, state.emergencyBrakeTorqueNm);

	// Brake activation logic
	if (state.enableCutOffBrake && (state.rotorRpm > state.overspeedBrakeActivationRpm || state.windSpeedMps > kMaxWindAutoMode))
	{
		state.emergencyBrakeActive = true;
	}

	// Brake deactivation logic. if the brake is active but the rotor has slowed down and wind speed is not too high, release the brake
	if (state.emergencyBrakeActive && state.rotorRpm < 0.5f && state.windSpeedMps < (kMaxWindAutoMode - 2.0f))
	{
		state.emergencyBrakeActive = false;
	}

	// Brake torque 
	if (state.emergencyBrakeActive)
	{
		resistanceTorqueNm += state.emergencyBrakeTorqueNm;
	}

	const float angularAcceleration = (aerodynamicTorqueNm - resistanceTorqueNm) / state.rotorInertia;
	float omegaRad = state.rotorRpm * (2.0f * PI / 60.0f);
	omegaRad = std::max(0.0f, omegaRad + angularAcceleration * dt);
	state.rotorRpm = omegaRad * (60.0f / (2.0f * PI));

	state.rotorRpm = std::max(0.0f, state.rotorRpm);
	state.rotorAngleRad = std::fmod(state.rotorAngleRad + omegaRad * dt, 2.0f * PI);
	state.generatorRpm = std::min(state.rotorRpm * GearRatio, GeneratorMaxRpm);

	state.expectedPowerWatts = aerodynamicPowerWatts;

	const float referenceRpm = std::max(10.0f, state.desiredRotorRpm);
	const float rpmNormalized = std::clamp(state.rotorRpm / referenceRpm, 0.0f, 1.0f);

	const float generatorEngagement = rpmNormalized;

	const float rpmRampResponse = glm::clamp(dt * (1.0f + 4.0f * rpmNormalized), 0.0f, 1.0f);
	const float targetElectricalPowerWatts = state.expectedPowerWatts * generatorEngagement;
	const float powerResponse = glm::clamp(rpmRampResponse, 0.0f, 1.0f);
	state.powerWatts += (targetElectricalPowerWatts - state.powerWatts) * powerResponse;

	if (state.enableCutInLimit && state.windSpeedMps < cutInWindMps)
	{
		state.operatingRegion = 0;
	}
	else if (state.windSpeedMps < kRatedWindMps)
	{
		state.operatingRegion = 1;
	}
	else if (state.windSpeedMps < cutOffWindMps)
	{
		state.operatingRegion = 2;
	}
	else if (state.emergencyBrakeActive)
	{
		state.operatingRegion = 4;
	}
	else
	{
		state.operatingRegion = 3;
	}

	PushHistorySample(state.powerHistoryKw, state.powerWatts / 1000.0f);
	PushHistorySample(state.expectedPowerHistoryKw, state.expectedPowerWatts / 1000.0f);
	PushHistorySample(state.rpmHistory, state.rotorRpm);
}

void TurbinePhysics::Reset(TurbineSimulationState& state)
{
	state.nacelleYawDeg = WrapDegrees(state.windDirectionDeg);
	state.rotorRpm = 0.0f;
	state.rotorAngleRad = 0.0f;
	state.generatorRpm = 0.0f;
	state.powerWatts = 0.0f;
	state.expectedPowerWatts = 0.0f;
	state.manualPitchUiOverride = false;
	state.targetBladePitchDeg = glm::clamp(state.belowRatedPitchDeg, state.minBladePitchDeg, state.maxBladePitchDeg);
	state.bladePitchDeg = state.targetBladePitchDeg;
	state.yawErrorDeg = 0.0f;
	state.yawAlignment01 = 1.0f;
	state.pitchEffect01 = PitchEffectivenessFactor(state.bladePitchDeg);
	state.aeroEffect01 = state.pitchEffect01;
	state.emergencyBrakeActive = false;
	state.operatingRegion = 0;
	state.powerHistoryKw.clear();
	state.expectedPowerHistoryKw.clear();
	state.rpmHistory.clear();
}
