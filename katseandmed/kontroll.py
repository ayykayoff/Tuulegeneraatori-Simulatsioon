"""Read the saved results, or check a new experiment CSV against the startup test."""
import argparse
import csv
import math
from pathlib import Path

HERE = Path(__file__).resolve().parent
DATA = HERE / "tulemused"


def read(path):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        return list(csv.DictReader(stream))


def require(ok, message):
    if not ok:
        raise ValueError(message)


def startup(runs):
    print("Tabel 10. Tuule kiirus 20 m/s, piir 2970 kW")
    for inertia, expected in [(14175000, 48.7), (28350000, 97.2), (56700000, 196.5)]:
        rows = [r for r in runs if r["test"] == "start" and int(r["inertia"]) == inertia]
        require(len(rows) == 2401, f"Puudulik aegrida, I = {inertia}")
        require(all(float(r["time_s"]) == i / 10 and float(r["wind_mps"]) == 20
                    for i, r in enumerate(rows)), "Kontrolli ajasammu ja tuule kiirust")
        power = [float(r["power_kw"]) for r in rows]
        require(power[0] == 0 and all(map(math.isfinite, power)), "Kontrolli elektrivõimsust")
        ix = next((i for i, p in enumerate(power) if p >= 2970), None)
        require(ix is not None, f"Piir jäi saavutamata, I = {inertia}")
        t = float(rows[ix]["time_s"])
        print(f"  I = {inertia} kg m^2: {t:.1f} s ({power[ix-1]:.2f} -> {power[ix]:.2f} kW)")
        require(t == expected, f"Esimene salvestatud aeg erineb võrdlusest ({expected} s)")


def polars():
    results = read(DATA / "xfoil.csv")
    require(len(results) == 65, "XFOIL-i tabelis peab olema 65 rida")
    for n in (100, 120, 160, 200, 240):
        lines = (HERE / "xfoil" / f"pan{n}.pol").read_text(encoding="ascii").splitlines()
        start = next(i for i, line in enumerate(lines) if line.lstrip().startswith("------"))
        pairs = {}
        for line in lines[start+1:]:
            if line.strip():
                alpha, cl, cd, *_ = line.split()
                pairs[float(alpha)] = (float(cl), float(cd))
        missing = {5} if n == 120 else set()
        require(set(pairs) == set(range(13)) - missing, f"Kontrolli polaari N = {n}")
        rows = [r for r in results if int(r["panels"]) == n]
        require({int(r["alpha_deg"]) for r in rows} == set(range(13)), "Puuduv katsepunkt")
        for r in rows:
            a = int(r["alpha_deg"])
            if a in missing:
                require(r["status"] == "not_converged" and not r["Cl"] and not r["Cd"],
                        "Koondumata punkt peab olema märgitud")
            else:
                require((float(r["Cl"]), float(r["Cd"])) == pairs[a], "Polaar ja CSV erinevad")
        cl, cd = pairs[6]
        print(f"Tabel 3. N = {n}, {len(pairs)}/13, 6 kraadi: Cl = {cl:.4f}, Cd = {cd:.5f}")


def compare():
    cases = read(DATA / "cc.csv")
    bem = read(DATA / "bem.csv")
    require(len(cases) == len(bem) == 21, "Kontrolli tööpunktide arvu")
    for field, reference in [("Q_Nm", "Q_ccblade"), ("T_N", "T_ccblade")]:
        errors = []
        for r, b in zip(cases, bem):
            require(all(b[k] == r[k] for k in b), "BEM-i tööpunktid erinevad")
            x, y = float(b[field]), float(r[reference])
            errors.append(100 * abs(x - y) / abs(y))
        print(f"Tabel 9. {field}, suurim suhteline erinevus {max(errors):.9f}%")
        require(max(errors) < 0.001, "Kontrolli CCBlade'i võrdlust")


def curve(runs):
    rows = read(DATA / "v90_comparison.csv")
    steady = {float(r["wind_mps"]): r for r in runs if r["test"] == "steady"}
    require([int(r["wind_mps"]) for r in rows] == list(range(4, 25)), "V90 võrdluspunktid")
    errors = []
    for r in rows:
        result = steady[int(r["wind_mps"])]
        require(float(result["time_s"]) == 600, "Kontrolli vaatlushetke")
        delta = float(result["power_kw"]) - float(r["v90_mode0_kw"])
        require(math.isclose(delta, float(r["difference_kw"]), abs_tol=0.01),
                "V90 võrdluse võimsuserinevus on muutunud")
        errors.append(delta)
    mae = sum(map(abs, errors)) / len(errors)
    rmse = math.sqrt(sum(x * x for x in errors) / len(errors))
    print(f"Tabel 12. 4-24 m/s: MAE = {mae:.2f} kW, RMSE = {rmse:.2f} kW")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runs", type=Path, nargs="?", help="New experiment CSV (startup only)")
    args = parser.parse_args()
    if args.runs is None:
        runs = read(DATA / "runs.csv")
        require(len(runs) == 15930, "Kontrolli ridade arvu")
        polars()
        compare()
        startup(runs)
        curve(runs)
    else:
        startup(read(args.runs))
