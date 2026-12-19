"""Compare a fresh bem_check CSV against WISDEM 4.2.9 / CCBlade."""

import argparse
import csv
from pathlib import Path

import numpy as np
from wisdem.ccblade.ccblade import CCBlade


class Polar:
    def __init__(self, rows):
        self.alpha, self.cl, self.cd = np.array(rows).T

    def evaluate(self, alpha, reynolds):
        return (np.interp(np.degrees(alpha), self.alpha, self.cl), np.interp(np.degrees(alpha), self.alpha, self.cd))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("results", type=Path, help="CSV produced by this build of bem_check")
    parser.add_argument("output", type=Path, help="comparison CSV destination")
    args = parser.parse_args()
    data = Path(__file__).resolve().parent / "data"
    polars = {}
    with (data / "polars.csv").open() as stream:
        for row in csv.DictReader(stream):
            polars.setdefault(row["profile"], []).append([float(row[k]) for k in ["alpha_deg", "Cl", "Cd"]])
    with (data / "stations.csv").open() as stream:
        stations = list(csv.DictReader(stream))

    def column(key):
        return np.array([float(s[key]) for s in stations])

    radius = column("r_ref_m")
    foils = [Polar(polars[s["profile"]]) for s in stations]
    cc = CCBlade(
        radius,
        column("chord_ref_m"),
        column("twist_deg"),
        foils,
        1.5,
        63.0,
        B=3,
        rho=1.225,
        mu=1.81e-5,
        precone=0.0,
        tilt=0.0,
        yaw=0.0,
        shearExp=0.0,
        hubHt=90.0,
        nSector=1,
        derivatives=False,
    )
    with args.results.open() as stream:
        cases = list(csv.DictReader(stream))
    if len(cases) != 21:
        raise ValueError("Expected the complete 21-case bem_check sweep")
    worst = 0.0
    for case in cases:
        omega = float(case["lambda"]) * 8 / 63
        loads, _ = cc.distributedAeroLoads(8.0, omega * 60 / (2 * np.pi), float(case["pitch_deg"]), 0.0)
        torque = float(np.sum(loads["Tp"] * radius * column("width_ref_m") * 3))
        thrust = float(np.sum(loads["Np"] * column("width_ref_m") * 3))
        q_error = 100 * (float(case["Q_Nm"]) - torque) / max(abs(torque), 1)
        t_error = 100 * (float(case["T_N"]) - thrust) / max(abs(thrust), 1)
        if not np.isfinite([torque, thrust, q_error, t_error]).all():
            raise ValueError("Non-finite comparison")
        case.update(Q_ccblade=torque, T_ccblade=thrust, Q_error_percent=q_error, T_error_percent=t_error)
        worst = max(worst, abs(q_error), abs(t_error))
    with args.output.open("w", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=cases[0].keys())
        writer.writeheader()
        writer.writerows(cases)
    print(f"21 cases; maximum absolute torque/thrust difference: {worst:.6f}%")
    if worst >= 0.01:
        raise SystemExit("FAIL: difference exceeds 0.01%")


if __name__ == "__main__":
    main()
