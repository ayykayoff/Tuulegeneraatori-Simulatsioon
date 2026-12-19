#include "TurbinePhysics.h"
#include "BemRotor.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <stdexcept>

static void Require(bool condition, const char* message)
{
	if (!condition)
	{
		throw std::runtime_error(message);
	}
}

static void Advance(TurbineSimulationState& state, int steps, float dt = 0.05f)
{
	for (int n = 0; n < steps; ++n)
	{
		TurbinePhysics::Update(state, dt);
	}
}

static void CheckGeneratorHistory()
{
	TurbineSimulationState s;
	s.windSpeedMps = 0.0f;
	Advance(s, 20);
	s.windSpeedMps = 20.0f;
	const auto stationary = s;
	TurbinePhysics::Update(s, 0.01f);
	Require(s.powerWatts == 0 && s.rotorRpm > 0, "zero shaft speed delivers zero electrical power");
	Require(s.expectedPowerWatts == 3000000.0f, "wind reference is at nameplate");
	auto lowFps = stationary;
	auto highFps = stationary;
	Advance(lowFps, 20, 0.05f);
	Advance(highFps, 100, 0.01f);
	Require(lowFps.powerHistoryKw.size() == highFps.powerHistoryKw.size() && lowFps.powerHistoryKw.size() == 11,
	        "same graph times at different frame rates");
	const float firstSecondKw = lowFps.powerWatts / 1000.0f;
	Require(firstSecondKw > 0 && firstSecondKw < 1.0f, "slow rotor at startup");
	Require(std::abs(lowFps.powerHistoryKw.back() - firstSecondKw) < 0.0001f, "history captures generator output at sample boundary");
	for (size_t i = 0; i < lowFps.powerHistoryKw.size(); ++i)
	{
		Require(std::abs(lowFps.powerHistoryKw[i] - highFps.powerHistoryKw[i]) < 0.0001f, "startup plot independent of rendering cadence");
	}
	Advance(lowFps, 180);
	Require(lowFps.powerHistoryKw.back() > firstSecondKw && lowFps.powerWatts < 1e6f, "rotor run-up precedes rated power");
	Advance(lowFps, 11800);
	Require(lowFps.powerWatts > 2.99e6f && lowFps.bladePitchDeg > 1.0f && lowFps.speedBrakeTorqueNm < 1.0f,
	        "pitch carries steady load after the gust");
	const float previousPower = lowFps.powerWatts;
	lowFps.windSpeedMps = 8.0f;
	TurbinePhysics::Update(lowFps, 0.01f);
	Require(std::abs(lowFps.powerWatts - previousPower) < 100.0f, "a wind step does not replace grid output with the power curve");
	TurbinePhysics::Reset(lowFps);
	Require(lowFps.powerHistoryKw.empty() && lowFps.powerWatts == 0 && lowFps.historyElapsedSec == 0, "reset clears generator telemetry");
}

static void CheckDrivetrain()
{
	TurbineSimulationState state;
	auto& drive = state.drive;
	Require(std::abs(drive.Efficiency() - 0.94f) < 1e-6f && drive.gearRatio == 104.5f, "original transmission");
	state.windSpeedMps = 20;
	drive.powerLimitPercent = 80;
	Advance(state, 12000);
	Require(std::abs(state.powerWatts - 2400000) < 1000 && state.speedBrakeTorqueNm < 1, "80 percent curtailment");
	drive.ratedKw = 4500;
	drive.powerLimitPercent = 100;
	drive.maxTorqueNm = 35000;
	Advance(state, 12000);
	Require(state.powerWatts > 4490000 && state.powerWatts <= 4500000, "larger generator");
	drive.ratedKw = 1500;
	TurbinePhysics::Update(state, 0.01f);
	Require(state.powerWatts <= 1500000, "new limit applies on next physics step");
	TurbinePhysics::Reset(state);
	Require(drive.ratedKw == 1500 && state.powerHistoryKw.empty(), "rotor reset preserves equipment");

	drive = Drivetrain{};
	drive.gearRatio = 60;
	drive.maxTorqueNm = 12000;
	drive.gearboxEfficiency = 0.90f;
	drive.generatorEfficiency = 0.95f;
	state.rotorRpm = 17.5f;
	TurbinePhysics::Update(state, 0.01f);
	const float expected = 12000 * 0.95f * 1050 * 6.2831853f / 60;
	Require(std::abs(state.powerWatts - expected) < 1 && std::abs(state.generatorTorqueNm - 800000) < 1, "shaft torque conversion");
	Require(std::abs(state.generatorRpm - state.rotorRpm * 60) < 0.01f, "gear speed conversion");
	drive.maxGeneratorRpm = 900;
	Require(TurbinePhysics::RotorLimitRpm(state) == 15 && TurbinePhysics::TargetRpm(state) == 14.5f, "generator speed protection");
	Advance(state, 12000);
	Require(state.generatorRpm <= 900 && state.rotorRpm > 13 && !state.emergencyBrakeActive, "speed recovers without shutdown");
	drive.powerLimitPercent = 0;
	Advance(state, 300);
	Require(state.powerWatts == 0 && state.bladePitchDeg == 90 && state.operatingRegion == 0, "zero demand");
	drive.gearRatio = 0;
	drive.gearboxEfficiency = -1;
	drive.generatorEfficiency = std::numeric_limits<float>::quiet_NaN();
	drive.powerLimitPercent = 150;
	Advance(state, 1);
	Require(std::isfinite(state.powerWatts) && drive.gearRatio >= 1 && drive.Efficiency() > 0 && drive.powerLimitPercent == 100,
	        "invalid equipment settings");
}

static void CheckInflow()
{
	for (float angle : {0.f, 30.f, -30.f, 60.f, 90.f, 120.f, 180.f})
	{
		TurbineSimulationState s;
		s.windSpeedMps = 12.0f;
		s.windDirectionDeg = angle;
		s.yawSpeedDegPerSec = 0.0f;
		s.rotorRpm = 12.0f;
		s.manualPitchUiOverride = true;
		s.bladePitchDeg = s.targetBladePitchDeg = 4.0f;
		const double axial = std::abs(angle) >= 90 ? 0.0 : 12.0 * std::cos(angle * 3.141592653589793 / 180);
		const auto direct = BemRotor::Evaluate(axial, 12.0 * 6.283185307179586 / 60, 4.0);
		TurbinePhysics::Update(s, 0.01f);
		Require(std::abs(s.axialWindMps - axial) < 1e-5, "axis projection");
		Require(std::abs(s.aeroTorqueNm - direct.torqueNm) < 2.0, "apply yaw and pitch exactly once");
		Require(std::abs(s.thrustN - direct.thrustN) < 1.0 && s.fallbackSections == direct.fallbackSections, "BEM telemetry");
		if (axial == 0.0)
		{
			Require(s.aeroTorqueNm <= 0.0, "crosswind or reverse inflow must not drive the rotor");
		}
	}

	TurbineSimulationState s;
	s.nacelleYawDeg = 359;
	s.windDirectionDeg = 1;
	Advance(s, 20);
	Require(std::abs(s.yawErrorDeg - 1.3f) < 0.01f, "shortest way through north");
	TurbinePhysics::Reset(s);
	Require(s.lastLoad.wind < 0 && s.trim.wind < 0 && s.thrustN == 0, "reset invalidates the load and pitch caches");
}

int main()
{
	CheckInflow();
	CheckGeneratorHistory();
	CheckDrivetrain();
	std::puts("wind_mps,max_rpm,final_rpm,power_kW,pitch_deg,brake_kNm,shutdown");
	for (float wind : {0.f, 3.f, 8.f, 12.f, 16.f, 20.f, 24.f, 25.f, 30.f})
	{
		TurbineSimulationState s;
		s.windSpeedMps = wind;
		float maxRpm = 0;
		for (int n = 0; n < 12000; ++n)
		{
			TurbinePhysics::Update(s, 0.05f);
			Require(std::isfinite(s.rotorRpm), "finite RPM");
			Require(s.powerWatts >= 0 && s.powerWatts <= s.drive.PowerLimitWatts(), "rated power bound");
			Require(std::abs(s.generatorRpm - s.rotorRpm * s.drive.gearRatio) < 0.001f, "gear ratio");
			maxRpm = std::max(maxRpm, s.rotorRpm);
		}
		std::printf("%.0f,%.5f,%.5f,%.2f,%.3f,%.3f,%d\n", wind, maxRpm, s.rotorRpm, s.powerWatts / 1000, s.bladePitchDeg,
		            s.speedBrakeTorqueNm / 1000, s.emergencyBrakeActive);
		if (wind >= 3.5f && wind < 25)
		{
			Require(!s.emergencyBrakeActive && s.rotorRpm > 1 && maxRpm <= 18.01f, "normal speed regulation");
		}
		else
		{
			Require(s.rotorRpm < 0.1f && s.powerWatts == 0, "idle or cut-out");
		}
		if (wind >= 25)
		{
			Require(s.emergencyBrakeActive && s.bladePitchDeg > 89.9f, "cut-out feathers");
		}
		Require(s.rpmHistory.size() == TurbinePhysics::HistorySamples, "bounded histories");
	}
	TurbineSimulationState s;
	Advance(s, 6000);
	s.windSpeedMps = 24;
	for (int n = 0; n < 12000; ++n)
	{
		TurbinePhysics::Update(s, .05f);
		Require(s.rotorRpm <= 18.01f && s.rotorRpm > 1 && !s.emergencyBrakeActive, "gust must not latch emergency shutdown");
	}
	s.windSpeedMps = 16;
	s.rotorRpm = 20;
	Advance(s, 6000);
	TurbineSimulationState reference;
	reference.windSpeedMps = 16;
	Advance(reference, 12000);
	// Recovery and a normal start should reach the same equilibrium.
	Require(!s.emergencyBrakeActive && s.rotorRpm > 1 && s.rotorRpm < 18.01f && std::abs(s.rotorRpm - reference.rotorRpm) < .02f,
	        "overspeed recovery to steady equilibrium");
	s.windSpeedMps = 25;
	Advance(s, 2400);
	Require(s.emergencyBrakeActive && s.rotorRpm < .1f, "exact cut-out threshold");
	s.windSpeedMps = 24;
	Advance(s, 100);
	Require(s.emergencyBrakeActive, "cut-out hysteresis");
	s.windSpeedMps = 23;
	Advance(s, 6000);
	Require(!s.emergencyBrakeActive && s.rotorRpm > 1, "restart at hysteresis threshold");
	s.windSpeedMps = 30;
	Advance(s, 100);
	s.enableCutOffBrake = false;
	Advance(s, 1);
	Require(!s.emergencyBrakeActive && s.speedBrakeTorqueNm == 0, "disabled brake releases latch");
	for (float pitch : {0.f, 30.f, 90.f})
	{
		s.bladePitchDeg = pitch;
		Require(TurbinePhysics::GetModelPitchDeg(s) == 90 - pitch, "visual pitch conversion");
	}
	TurbinePhysics::Reset(s);
	Require(!s.manualPitchUiOverride && s.bladePitchControlEnabled && s.rpmHistory.empty(), "reset controller state");
	s.windSpeedMps = 8;
	s.manualPitchUiOverride = true;
	s.rotorRpm = 14;
	s.targetBladePitchDeg = 90;
	TurbinePhysics::Update(s, .05f);
	Require(s.bladePitchDeg <= s.pitchRateDegPerSec * .05f + 1e-5f, "pitch actuator speed");
	Advance(s, 230);
	Require(s.bladePitchDeg == 90 && s.aeroTorqueNm < 0 && s.rotorRpm > 0, "manual feather produces aerodynamic drag");
	const float coastingRpm = s.rotorRpm;
	Advance(s, 20);
	Require(s.rotorRpm < coastingRpm, "feathered rotor coasts down under load");
	s.manualPitchUiOverride = false;
	Advance(s, 6000);
	Require(s.rotorRpm > 1 && s.bladePitchDeg < 10, "manual to automatic recovery");
	TurbineSimulationState a, b;
	a.windSpeedMps = b.windSpeedMps = 20;
	Advance(a, 12000, .01f);
	Advance(b, 2400, .05f);
	Require(std::abs(a.rotorRpm - b.rotorRpm) < .01f, "render-step independence");
	const float rpmBefore = a.rotorRpm;
	for (float dt : {0.f, -1.f, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity()})
	{
		TurbinePhysics::Update(a, dt);
	}
	Require(a.rotorRpm == rpmBefore, "invalid dt ignored");
	a = TurbineSimulationState{};
	b = a;
	for (int n = 0; n < 1000; ++n)
	{
		const auto preview = BemRotor::Evaluate(b.windSpeedMps, b.rotorRpm * 6.283185307179586 / 60, b.bladePitchDeg);
		Require(preview.validInput, "preview inputs");
		TurbinePhysics::Update(a, .05f);
		TurbinePhysics::Update(b, .05f);
		Require(a.rotorRpm == b.rotorRpm && a.powerWatts == b.powerWatts && a.bladePitchDeg == b.bladePitchDeg,
		        "laboratory preview must not affect current physics");
	}
	std::fprintf(stderr,
	             "PASS: steady winds, gust, speed brake, cut-out/restart, pitch, time step and BEM coupling and isolated preview\n");
}
