// Build with TurbinePhysics.cpp and BemRotor.cpp. Redirect stdout to runs.csv.
#include "TurbinePhysics.h"
#include "BemRotor.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace
{
	using State = TurbineSimulationState;

	void Row(const char* test, const State& s, int step, float peak)
	{
		std::printf("%s,%.2f,%.2f,%.3f,%.5f,%.5f,%.6f,%.5f,%.3f,%.3f,%.5f,%.5f,%.6f,%d,%d,%.0f\n", test, step * 0.01, s.windSpeedMps,
		            s.yawErrorDeg, s.axialWindMps, s.rotorRpm, s.powerWatts / 1000, s.bladePitchDeg, s.aeroTorqueNm, s.thrustN,
		            s.speedBrakeTorqueNm / 1000, peak, s.shaftPowerWatts / 1000, s.fallbackSections, s.emergencyBrakeActive,
		            s.rotorInertia);
	}

	void Run(const char* test, State& s, int seconds, int stride)
	{
		float peak = s.rotorRpm;
		for (int step = 1; step <= seconds * 100; ++step)
		{
			TurbinePhysics::Update(s, 0.01f);
			peak = std::max(peak, s.rotorRpm);
			if (step % stride == 0)
			{
				Row(test, s, step, peak);
			}
		}
	}
}

int main()
{
	std::puts("test,time_s,wind_mps,yaw_deg,axial_mps,rpm,power_kw,pitch_deg,torque_nm,thrust_n,brake_knm,peak_rpm,shaft_kw,fallback,"
	          "shutdown,inertia");
	for (int speed = 4; speed <= 25; ++speed)
	{
		State s;
		s.windSpeedMps = static_cast<float>(speed);
		Run("steady", s, 600, 60000);
	}
	for (float factor : {0.5f, 1.0f, 2.0f})
	{
		State s;
		s.windSpeedMps = 20;
		s.rotorInertia *= factor;
		Row("start", s, 0, 0);
		Run("start", s, 240, 10);
	}
	State s;
	Run("base", s, 600, 60000);
	s.windSpeedMps = 24;
	Run("gust", s, 120, 5);
	s.windSpeedMps = 25;
	Run("stop", s, 60, 10);
	s.windSpeedMps = 24;
	Run("hold", s, 10, 10);
	s.windSpeedMps = 23;
	Run("restart", s, 120, 10);
	for (float angle : {0.f, 15.f, 30.f, 45.f, 60.f, 75.f, 90.f, 120.f})
	{
		State y;
		y.windSpeedMps = 12;
		y.windDirectionDeg = angle;
		y.yawSpeedDegPerSec = 0;
		y.rotorRpm = 12;
		y.manualPitchUiOverride = true;
		y.bladePitchDeg = y.targetBladePitchDeg = 4;
		Run("projection", y, 1, 1);
	}
	State yaw;
	yaw.windSpeedMps = 12;
	Run("aligned", yaw, 600, 60000);
	yaw.windDirectionDeg = 60;
	Run("turn", yaw, 360, 10);
	for (float limit : {100.f, 80.f, 50.f})
	{
		State curtailed;
		curtailed.windSpeedMps = 16;
		curtailed.drive.powerLimitPercent = limit;
		Run("load", curtailed, 300, 30000);
	}
}
