"""Read the local Blade_2 rings from the project's Blender export, without a scene transform."""

import argparse
import csv
import json
import math
from pathlib import Path
import struct


def read_rings(path):
    model = json.loads(path.read_text(encoding="utf-8"))
    blade = next(n for n in model["nodes"] if n["name"] == "Blade_2")
    primitive = model["meshes"][blade["mesh"]]["primitives"][0]
    positions = model["accessors"][primitive["attributes"]["POSITION"]]
    if positions["componentType"] != 5126 or positions["type"] != "VEC3" or "sparse" in positions:
        raise ValueError("This reader expects the project's float VEC3 positions")
    view = model["bufferViews"][positions["bufferView"]]
    buf = model["buffers"][view["buffer"]]
    if buf["uri"] != "turbine.bin":
        raise ValueError("Expected the companion turbine.bin")
    data = path.with_name("turbine.bin").read_bytes()
    start = view.get("byteOffset", 0) + positions.get("byteOffset", 0)
    rings = {}
    for i in range(positions["count"]):
        x, y, z = struct.unpack_from("<3f", data, start + i * view.get("byteStride", 12))
        rings.setdefault(round(y, 5), []).append((x, z))
    if len(rings) != 11 or any(len(r) != 16 for r in rings.values()):
        raise ValueError("Blade_2 topology changed. Check the ring and edge conventions first.")
    return sorted(rings.items())


def extract(path, output):
    output.mkdir(parents=True, exist_ok=True)
    with (output / "mesh.csv").open("w", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(["ring", "y_local", "z_le", "z_te", "chord", "twist_deg", "t_over_c"])
        for i, (y, ring) in enumerate(read_rings(path)):
            # Local +Z points towards the rounded nose. This is ambiguous for the cylindrical root.
            x0, z0 = max(ring, key=lambda p: p[1])
            x1, z1 = min(ring, key=lambda p: p[1])
            c = math.hypot(x1 - x0, z1 - z0)
            angle = math.degrees(math.atan2(x1 - x0, z0 - z1))
            if i < 2:
                writer.writerow([i, y, "", "", c, "", ""])
                continue
            if abs(angle) > 1e-4:
                raise ValueError("Chord direction changed. Rotate to chord coordinates before export.")
            # Preserve the polygon, walking from trailing edge along the upper surface.
            if ring[0] != (x1, z1) or ring[8] != (x0, z0):
                raise ValueError("Check the exported order of the vertices")
            coords = [((z0 - z) / c, (x - x0) / c) for x, z in [ring[0], *reversed(ring)]]
            upper = coords[8::-1]
            lower = coords[8:]

            def at(curve, u):
                for (u0, v0), (u1, v1) in zip(curve, curve[1:]):
                    if u0 <= u <= u1:
                        return v0 + (v1 - v0) * (u - u0) / (u1 - u0)
                raise ValueError("Point outside the chord")

            for curve in (upper, lower):
                if any(a[0] >= b[0] for a, b in zip(curve, curve[1:])):
                    raise ValueError("Check the surface order")
            thickness = [at(upper, u) - at(lower, u) for u, _ in coords]
            if min(thickness) < -1e-8:
                raise ValueError("Crossing surfaces")
            writer.writerow([i, y, z0, z1, c, angle, max(thickness)])
            with (output / f"ring{i:02}.dat").open("w") as file:
                file.write(f"Blade_2 ring {i} y={y:.5f}\n")
                for u, v in coords:
                    file.write(f"{u:.9f} {v:.9f}\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    default = Path(__file__).resolve().parents[2] / "Tuulegeneraator/models/turbine/turbine.gltf"
    parser.add_argument("--model", type=Path, default=default)
    parser.add_argument("--output", type=Path, default=Path("sections"))
    args = parser.parse_args()
    extract(args.model, args.output)
