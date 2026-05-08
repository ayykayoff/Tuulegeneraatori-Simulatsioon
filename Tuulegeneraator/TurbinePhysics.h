#pragma once

#include <cstddef>
#include <vector>

struct TurbineSimulationState
{
	float windSpeedMps = 8.0f;
	float windDirectionDeg = 0.0f;
	float nacelleYawDeg = 0.0f;
	float yawSpeedDegPerSec = 0.7f;

	float rotorRpm = 0.0f;
	float rotorAngleRad = 0.0f;
	float powerWatts = 0.0f;
	float expectedPowerWatts = 0.0f;
	float generatorRpm = 0.0f;
	bool enableCutInLimit = true;
	bool enableCutOffBrake = true;
	float cutInWindMps = 3.5f;
	float cutOffWindMps = 25.0f;
	float rotorInertia = 0.5f * 28000.0f * 45.0f * 45.0f; // kg*m^2

	bool bladePitchControlEnabled = true;
	bool manualPitchUiOverride = false;
	bool useShutdownFeatherPitch = true;
	float bladePitchDeg = 0.0f;
	float targetBladePitchDeg = 0.0f;
	float minBladePitchDeg = 0.0f;
	float maxBladePitchDeg = 90.0f;
	float shutdownBladePitchDeg = 82.0f;
	float pitchRateDegPerSec = 8.0f;
	float belowRatedPitchDeg = 2.0f;
	float ratedRegionMaxPitchDeg = 28.0f;
	float ratedWindMps = 12.0f;
	float desiredRotorRpm = 18.0f;
	float overspeedPitchGain = 2.5f;
	float overspeedBrakeActivationRpm = 19.0f;
	float emergencyBrakeTorqueNm = 4000000.0f;
	float bladePitchVisualSign = 1.0f;

	float yawAlignmentStartDeg = 20.0f;
	float yawAlignmentEndDeg = 85.0f;
	float yawAlignmentExponent = 2.0f;
	float misalignmentBrakeStartDeg = 45.0f;
	float misalignmentBrakeEndDeg = 95.0f;
	float misalignmentBrakeTorqueNm = 1400000.0f;

	float yawErrorDeg = 0.0f;
	float yawAlignment01 = 1.0f;
	float pitchEffect01 = 1.0f;
	float aeroEffect01 = 1.0f;
	bool emergencyBrakeActive = false;
	int operatingRegion = 0; // 0 idle, 1 inflow, 2 rated, 3 high-wind, 4 overspeed brake

	std::vector<float> powerHistoryKw;
	std::vector<float> expectedPowerHistoryKw;
	std::vector<float> rpmHistory;
};

namespace TurbinePhysics
{
	constexpr float MinRotorRpm = 8.6f;
	constexpr float MaxRotorRpm = 18.4f;
	constexpr float GearRatio = 104.5f;
	constexpr float GeneratorMaxRpm = 1680.0f;
	constexpr float DefaultCutInWindMps = 3.5f;
	constexpr float DefaultCutOffWindMps = 25.0f;
	constexpr size_t HistorySamples = 300;

	float GetPowerFromCurve(float windSpeedMps);
	void Update(TurbineSimulationState& state, float dt);
	void Reset(TurbineSimulationState& state);
}
