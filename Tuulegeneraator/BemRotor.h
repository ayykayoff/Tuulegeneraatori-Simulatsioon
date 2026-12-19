#pragma once
#include <vector>

namespace BemRotor
{
	struct Section
	{
		double radiusM, chordM, twistDeg, alphaDeg;
		double axialInduction, swirlInduction;
		double torqueNm, thrustN;
		bool fullyInduced;
	};

	struct Loads
	{
		bool validInput = false;
		double torqueNm = 0.0;
		double thrustN = 0.0;
		int fallbackSections = 0; // Uninduced blade-element solution at startup or outside solver domain.
		std::vector<Section> sections;
	};

	// Independent calculation; never modifies TurbineSimulationState.
	// Axial flow >= 0, omega >= 0, radius > 0, physical pitch in [0,90].
	// Rigid blades, SI units except pitch. Positive pitch feathers.
	Loads Evaluate(double axialWind, double omega, double pitchDeg, double radius = 45.0);
	constexpr double Density = 1.225;
}
