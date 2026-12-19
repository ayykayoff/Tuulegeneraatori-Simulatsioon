#pragma once

#include <cstddef>
#include <vector>

struct Drivetrain
{
	float ratedKw = 3000.0f;
	float powerLimitPercent = 100.0f;
	float gearRatio = 104.5f;
	float gearboxEfficiency = 0.97f;
	float generatorEfficiency = 0.94f / 0.97f;
	float maxTorqueNm = 20000.0f; // Generator side
	float maxGeneratorRpm = 1900.0f;

	void Validate();
	float Efficiency() const;
	float PowerLimitWatts() const;
	float RotorLoadLimit(float omega) const;
};

struct TurbineSimulationState
{
	Drivetrain drive;

	float aeroTorqueNm = 0.0f;
	float shaftPowerWatts = 0.0f;
	float generatorTorqueNm = 0.0f; // Load referred to the rotor
	float speedBrakeTorqueNm = 0.0f;
	float pitchIntegralDeg = 0.0f;
	bool previousAutoPitch = true;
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
	float desiredRotorRpm = 17.5f;
	float overspeedPitchGain = 2.5f;
	float overspeedBrakeActivationRpm = 18.0f;
	float emergencyBrakeTorqueNm = 4000000.0f;
	float bladePitchVisualSign = 1.0f;

	float yawErrorDeg = 0.0f;
	float axialWindMps = 0.0f;
	float thrustN = 0.0f;
	int fallbackSections = 0;

	struct LoadSample
	{
		float wind = -1.0f;
		float omega = 0.0f;
		float pitch = 0.0f;
		float torque = 0.0f;
		float thrust = 0.0f;
		int fallback = 0;
	} lastLoad;

	struct PitchTrim
	{
		float wind = -1.0f;
		float omega = 0.0f;
		float load = 0.0f;
		float pitch = 0.0f;
	} trim;

	bool emergencyBrakeActive = false;
	int operatingRegion = 0; // 0 idle, 1 inflow, 2 rated, 3 high-wind, 4 cut-out shutdown

	std::vector<float> powerHistoryKw;
	double historyElapsedSec = 0.0;
	std::vector<float> rpmHistory;
};

namespace TurbinePhysics
{
	constexpr float MinRotorRpm = 8.6f;
	constexpr float MaxRotorRpm = 18.4f;

	constexpr float DefaultCutInWindMps = 3.5f;
	constexpr float DefaultCutOffWindMps = 25.0f;

	constexpr double HistoryPeriodSec = 0.2;
	constexpr size_t HistorySamples = 301; // 60 seconds including both endpoints

	float GetPowerFromCurve(float windSpeedMps);
	float RotorLimitRpm(const TurbineSimulationState& state);
	float TargetRpm(const TurbineSimulationState& state);
	// Physical feather pitch beta -> visual model angle. BEM uses beta directly.
	float GetModelPitchDeg(const TurbineSimulationState& state);
	void Update(TurbineSimulationState& state, float dt);
	void Reset(TurbineSimulationState& state);
}
