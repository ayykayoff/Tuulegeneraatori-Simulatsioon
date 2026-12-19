#include "BemRotor.h"
#include "BemData.h"
#include <algorithm>
#include <cmath>

namespace
{
	constexpr double Pi = 3.14159265358979323846;
	constexpr double Blades = 3.0;
	struct SectionLoads
	{
		double normal, tangential;
	};
	struct Induction
	{
		double axial, swirl;
	};

	BemData::Point Lookup(const BemData::Polar& polar, double alpha)
	{
		const auto upper = std::lower_bound(polar.begin, polar.end, alpha,
		                                    [](const BemData::Point& p, double angle)
		                                    {
			                                    return p.alphaDeg < angle;
		                                    });
		if (upper == polar.begin)
		{
			return *upper;
		}
		if (upper == polar.end)
		{
			return polar.end[-1];
		}
		const auto& lower = upper[-1];
		const double w = (alpha - lower.alphaDeg) / (upper->alphaDeg - lower.alphaDeg);
		return {alpha, lower.cl + w * (upper->cl - lower.cl), lower.cd + w * (upper->cd - lower.cd)};
	}

	SectionLoads Coefficients(const BemData::Station& station, double pitch, double phi)
	{
		const auto p = Lookup(BemData::polars[station.foil], phi * 180.0 / Pi - station.twistDeg - pitch);
		return {p.cl * std::cos(phi) + p.cd * std::sin(phi), p.cl * std::sin(phi) - p.cd * std::cos(phi)};
	}

	double Prandtl(double distance, double denominator)
	{
		return 2.0 / Pi * std::acos(std::exp(-0.5 * Blades * distance / denominator));
	}

	bool Solve(const BemData::Station& station, double wind, double speed, double pitch, Induction& result)
	{
		// Positive axial inflow, positive rotation. Use the normal turbine branch.
		const double solidity = Blades * station.chord / (2.0 * Pi * station.r);
		Induction induction{0.2, 0.0};
		for (int iteration = 0; iteration < 120; ++iteration)
		{
			const double phi = std::atan2(wind * (1 - induction.axial), speed * (1 + induction.swirl));
			const double sinPhi = std::sin(phi), cosPhi = std::cos(phi);
			if (sinPhi < 1e-7 || cosPhi < 1e-7)
			{
				return false;
			}
			const auto c = Coefficients(station, pitch, phi);
			const double loss = Prandtl(63.0 - station.r, station.r * sinPhi) * Prandtl(station.r - 1.5, 1.5 * sinPhi);
			const double k = solidity * c.normal / (4 * loss * sinPhi * sinPhi);
			const double kp = solidity * c.tangential / (4 * loss * sinPhi * cosPhi);
			if (k <= -1.0 || kp >= 1.0)
			{
				return false;
			}
			double axial = k / (1 + k);
			if (k > 2.0 / 3.0)
			{
				// Buhl high-thrust relation, rationalized to avoid its removable singularity.
				const double fk = loss * k;
				const double g1 = 2 * fk - (10.0 / 9.0 - loss);
				const double g2 = 2 * fk - loss * (4.0 / 3.0 - loss);
				const double g3 = 2 * fk - (25.0 / 9.0 - 2 * loss);
				axial = std::abs(g3) > 1e-7 ? (g1 - std::sqrt(g2)) / g3 : (2 * fk - 4.0 / 9.0) / (g1 + std::sqrt(g2));
			}
			const double swirl = kp / (1 - kp);
			if (!std::isfinite(axial) || !std::isfinite(swirl) || axial >= 1.0)
			{
				return false;
			}
			if (std::max(std::abs(axial - induction.axial), std::abs(swirl - induction.swirl)) < 1e-6)
			{
				result = {axial, swirl};
				return true;
			}
			induction.axial += 0.35 * (axial - induction.axial);
			induction.swirl += 0.35 * (swirl - induction.swirl);
		}
		return false;
	}
}

BemRotor::Loads BemRotor::Evaluate(double axialWind, double omega, double pitchDeg, double radius)
{
	Loads total;
	if (!std::isfinite(axialWind) || !std::isfinite(omega) || !std::isfinite(pitchDeg) || !std::isfinite(radius) || radius <= 0 ||
	    omega < 0 || axialWind < 0 || pitchDeg < 0 || pitchDeg > 90)
	{
		return total;
	}
	total.validInput = true;
	total.sections.reserve(std::size(BemData::stations));
	const double wind = std::max(0.0, axialWind);
	const double scale = radius / 63.0;
	for (const auto& station : BemData::stations)
	{
		const double r = station.r * scale;
		const double speed = omega * r;
		Induction induction{};
		bool fullyInduced = true;
		const double tsr = wind > 1e-6 ? omega * radius / wind : 0;
		if (wind <= 1e-6 || tsr < 1 || !Solve(station, wind, speed, pitchDeg, induction))
		{
			++total.fallbackSections;
			fullyInduced = false;
		}
		else if (tsr < 2)
		{
			// Smooth startup transition from uninduced blade elements to BEM.
			const double x = tsr - 1;
			const double blend = x * x * (3 - 2 * x);
			induction.axial *= blend;
			induction.swirl *= blend;
			++total.fallbackSections;
			fullyInduced = false;
		}
		const double axial = wind * (1 - induction.axial);
		const double tangential = speed * (1 + induction.swirl);
		const auto c = Coefficients(station, pitchDeg, std::atan2(axial, tangential));
		const double force =
		    0.5 * Density * (axial * axial + tangential * tangential) * Blades * station.chord * station.width * scale * scale;
		const double thrust = force * c.normal;
		const double torque = force * c.tangential * r;
		total.thrustN += thrust;
		total.torqueNm += torque;
		total.sections.push_back({r, station.chord * scale, station.twistDeg,
		                          std::atan2(axial, tangential) * 180.0 / Pi - station.twistDeg - pitchDeg, induction.axial,
		                          induction.swirl, torque, thrust, fullyInduced});
	}
	return total;
}
