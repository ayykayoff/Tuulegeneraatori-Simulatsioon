#include "BemRotor.h"
#include "BemData.h"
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

int main()
{
	constexpr double pi = 3.141592653589793;
	constexpr double wind = 8.0, radius = 63.0;
	const double available = 0.5 * BemRotor::Density * pi * radius * radius * wind * wind * wind;
	Require(std::size(BemData::stations) == 17 && std::size(BemData::polars) == 8, "dataset size");
	for (const auto& polar : BemData::polars)
	{
		Require(polar.begin->alphaDeg == -180 && polar.end[-1].alphaDeg == 180, "polar range");
		for (auto p = polar.begin; p != polar.end; ++p)
		{
			Require(std::isfinite(p->cl) && std::isfinite(p->cd) && p->cd >= 0, "invalid polar");
			if (p + 1 != polar.end)
			{
				Require(p->alphaDeg < p[1].alphaDeg, "unsorted polar");
			}
		}
	}
	std::puts("lambda,pitch_deg,Q_Nm,T_N,P_W,Cp,uninduced_sections");
	for (double pitch : {0.0, 5.0, 15.0})
	{
		for (double lambda : {4.0, 6.0, 7.0, 7.55, 8.0, 9.0, 10.0})
		{
			const double omega = lambda * wind / radius;
			const auto loads = BemRotor::Evaluate(wind, omega, pitch, radius);
			const double power = omega * loads.torqueNm;
			Require(loads.validInput && std::isfinite(power) && std::isfinite(loads.thrustN), "finite loads");
			Require(loads.fallbackSections == 0 && loads.sections.size() == 17, "design domain convergence");
			double torqueSum = 0, thrustSum = 0;
			for (const auto& section : loads.sections)
			{
				Require(section.fullyInduced && std::isfinite(section.alphaDeg), "section convergence");
				torqueSum += section.torqueNm;
				thrustSum += section.thrustN;
			}
			Require(std::abs(torqueSum - loads.torqueNm) < 1e-6 && std::abs(thrustSum - loads.thrustN) < 1e-6, "section integration");
			if (pitch == 0 && lambda == 7.55)
			{
				Require(std::abs(power / available - 0.492675) < 1e-5, "reference point regression");
			}
			std::printf("%.2f,%.0f,%.6f,%.6f,%.6f,%.8f,%d\n", lambda, pitch, loads.torqueNm, loads.thrustN, power, power / available,
			            loads.fallbackSections);
			const auto scaled = BemRotor::Evaluate(wind, omega * 63 / 45, pitch, 45);
			Require(std::abs(scaled.torqueNm / loads.torqueNm - std::pow(45.0 / 63, 3)) < 1e-8, "torque radius scaling");
			Require(std::abs(scaled.thrustN / loads.thrustN - std::pow(45.0 / 63, 2)) < 1e-8, "thrust radius scaling");
		}
	}
	const auto stopped = BemRotor::Evaluate(0, 0, 0);
	Require(stopped.validInput && stopped.torqueNm == 0 && stopped.thrustN == 0, "still air at rest");
	Require(BemRotor::Evaluate(8, 0, 0).fallbackSections == 17, "startup fallback visibility");
	Require(BemRotor::Evaluate(0, 2, 0).torqueNm < 0, "rotational drag in still air");
	Require(!BemRotor::Evaluate(-1, 2, 0).validInput, "reverse inflow rejected");
	Require(!BemRotor::Evaluate(8, -1, 0).validInput, "negative rotation rejected");
	Require(!BemRotor::Evaluate(8, 2, 91).validInput, "pitch domain");
	Require(!BemRotor::Evaluate(8, 2, 0, 0).validInput, "radius domain");
	Require(!BemRotor::Evaluate(std::numeric_limits<double>::quiet_NaN(), 2, 0).validInput, "NaN rejected");
	Require(!BemRotor::Evaluate(8, std::numeric_limits<double>::infinity(), 0).validInput, "infinity rejected");
	std::fprintf(stderr, "PASS: 21 BEM operating points, section totals, scaling, dataset and edge cases\n");
}
