"""Audit generated Eden files directly against retail Land1 without running converters."""
import argparse
import csv
import json
import math
import re
import struct
from collections import Counter, defaultdict
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[1]
GAME = Path("C:/Games/Black and White Complete Collection")


def commands(path):
    text = path.read_text("latin1")
    for op, args in re.findall(r"^\s*([A-Z_0-9]+)\s*\(([^\r\n]*)\)", text, re.M):
        yield op, next(csv.reader([args], skipinitialspace=True))


def identity(game):
    entry = dict(commands(game / "Scripts/map.txt"))["LOAD_FEATURE_SCRIPT"][0]
    if entry.replace("\\", "/").lower() != "./scripts/land1.txt":
        raise ValueError("Unexpected map entry script")
    maps = {}
    for name in ("Land1", "Land2", "Land3", "Land4", "Land5", "LandT"):
        script = dict(commands(game / f"Scripts/{name}.txt"))
        maps[name] = dict(number=int(script["SET_LAND_NUMBER"][0]),
                          landscape=script["LOAD_LANDSCAPE"][0],
                          camera=script["START_CAMERA_POS"][0])
    return maps


def terrain(raw, binary):
    magic, w, h, ox, oy, step, sea = struct.unpack_from("<4sIIffff", binary)
    if magic != b"EDN1" or len(binary) != 28 + w*h*9:
        raise ValueError("Invalid EDN1")
    indices = [divmod(i, 32) for i, block in enumerate(raw[4:1028]) if block]
    xs, ys = zip(*indices)
    if (ox, oy, step, w, h) != (min(xs)*160, min(ys)*160, 10,
                               (max(xs)-min(xs)+1)*16+1, (max(ys)-min(ys)+1)*16+1):
        raise ValueError("Grid axes, scale or crop do not match LND")
    start = 1052
    for _ in range(struct.unpack_from("<I", raw, 1048)[0]):
        start += 16 + struct.unpack_from("<I", raw, start+16)[0]
    delta, splits, water = 0.0, 0, 0
    for i in range(w*h):
        x, y = int(ox/step)+i%w, int(oy/step)+i//w
        block = raw[4 + (x//16)*32 + y//16]
        level, flags = 0, 16
        if block:
            p = start + (block-1)*2520 + (17*(x%16)+y%16)*8
            level, flags = raw[p+4], raw[p+6]
        z = struct.unpack_from("<f", binary, 28+8*i)[0]
        if not math.isfinite(z):
            raise ValueError("Non-finite elevation")
        delta = max(delta, abs(z-level*0.67))
        splits += binary[28+8*w*h+i] != (flags >> 7)
        water += (z < sea) != bool(flags & 0x50)
    return dict(blocks=len(indices), source_nodes=256*len(indices), nodes=w*h,
                max_height_error_m=delta, split_errors=splits, water_errors=water)


def placements(script, props):
    rows = defaultdict(list)
    for _, x, y, yaw, size, *extra in props["instances"]:
        if len(extra) not in (0, 3) or not all(map(math.isfinite, [x, y, yaw, size, *extra])):
            raise ValueError("Malformed prop transform")
        rows["prop", x, y].append((yaw, size, extra))
    for (x, y, yaw, size), kind in zip(props["trees"], props["treeTypes"], strict=True):
        if not all(map(math.isfinite, [x, y, yaw, size])) or size <= 0:
            raise ValueError("Malformed tree transform")
        rows[("tree", kind), x, y].append((yaw, None, []))
    expected, matched, outside = Counter(), Counter(), Counter()
    max_angle, max_scale, tilted, raised = 0., 0., 0, 0
    extended, altitude_error, tilt_error = 0, 0., 0.
    for op, args in commands(script):
        if not op.startswith("CREATE_"):
            continue
        category = "prop"
        mobile = None
        if op in ("CREATE_ABODE", "CREATE_TOWN_CENTRE", "CREATE_NEW_FEATURE",
                  "CREATE_ANIMATED_STATIC", "CREATE_MOBILEOBJECT"):
            start = 1 if op in ("CREATE_ABODE", "CREATE_TOWN_CENTRE") else 0
            pos, _, yaw, size = args[start:start+4]
            angle, scale = float(yaw)/1000, float(size)/1000
        elif op == "CREATE_BONFIRE":
            pos, angle, scale = args[0], None, float(args[-1])
        elif op == "CREATE_MOBILE_STATIC":
            pos, kind, dz, rx, yaw, rz, size = args
            mobile = float(dz), float(rx), float(rz)
            if int(kind) in (0, 1):
                op = "CREATE_MOBILE_STATIC_FENCE"
            tilted += bool(float(rx) or float(rz))
            raised += float(dz) != 0
            angle, scale = float(yaw), float(size)
        elif op == "CREATE_NEW_TREE":
            category, pos, angle, scale = ("tree", int(args[2])), args[1], float(args[4]), None
        else:
            outside[op] += 1
            continue
        expected[op] += 1
        x, y = map(float, pos.split(","))
        candidates = rows[category, x, y]
        if not candidates:
            continue

        def distance(pair):
            if angle is None:
                return 0
            return abs(math.remainder(pair[0]-math.degrees(angle), 360))

        winner = min(candidates, key=distance)
        candidates.remove(winner)
        max_angle = max(max_angle, distance(winner))
        if scale is not None:
            max_scale = max(max_scale, abs(scale-winner[1]))
        if mobile is not None:
            extended += bool(winner[2])
            height, pitch, roll = winner[2] or (0, 0, 0)
            altitude_error = max(altitude_error, abs(height-mobile[0]))
            tilt_error = max(tilt_error, abs(pitch-mobile[1]), abs(roll-mobile[2]))
        matched[op] += 1
    return dict(expected=expected, matched_xy=matched, missing=expected-matched,
                unmatched_output=sum(map(len, rows.values())), other_create_commands=outside,
                max_yaw_error_deg=max_angle, max_prop_scale_error=max_scale,
                mobile_nonzero_altitude=raised, mobile_nonzero_tilt=tilted, mobile_extended=extended,
                max_altitude_error_m=altitude_error, max_tilt_error_rad=tilt_error)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", "--game", type=Path, default=GAME)
    game = parser.parse_args().root
    local = PROJECT / "Content/Local"
    maps = identity(game)
    grid = terrain((game / "Data/Landscape/Land1.lnd").read_bytes(), (local / "Island.bin").read_bytes())
    objects = placements(game / "Scripts/Land1.txt", json.loads((local / "Props.json").read_text("utf8")))
    passed = (maps["Land1"]["number"] == 1 and maps["Land1"]["landscape"].lower().endswith("land1.lnd")
              and grid["max_height_error_m"] < 1e-5 and not grid["split_errors"] and not grid["water_errors"]
              and not objects["missing"] and not objects["unmatched_output"]
              and objects["mobile_extended"] == sum(n for op, n in objects["expected"].items()
                                                    if op.startswith("CREATE_MOBILE_STATIC"))
              and not objects["max_altitude_error_m"] and not objects["max_tilt_error_rad"]
              and objects["max_yaw_error_deg"] < 1e-5 and objects["max_prop_scale_error"] < 1e-6)
    report = dict(land1_baseline_passed=passed, scripts=maps, terrain=grid, placements=objects)
    result = PROJECT / "Saved/Fidelity.json"
    result.parent.mkdir(parents=True, exist_ok=True)
    result.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(result, grid, objects)
    if not passed:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
