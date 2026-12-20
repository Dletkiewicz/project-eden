"""Convert the local Land1 LND to Eden's EDN1 height and surface grid."""
import argparse
import hashlib
import json
import math
import struct
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GAME = Path("C:/Games/Black and White Complete Collection")
LAND = Path("Data/Landscape/Land1.lnd")
LAND_SHA256 = "82df97c1e8eefd69b076407e2c503ab794a7c1521ddc508b7f6064571b237094"
HEADER = struct.Struct("<4sIIffff")
VERTEX = struct.Struct("<fBBBB")
STEP = 10.0
RISE = 0.67
SEA = 1.15
GRASS, DIRT, SAND, ROCK = range(4)
# Texture slots for this revision only. See Docs/Terrain.md.
LAYERS = (GRASS, GRASS, ROCK, ROCK, ROCK, GRASS, SAND, DIRT,
          GRASS, DIRT, GRASS, DIRT, ROCK, ROCK)


def decode(data, source=None):
    """Return a sparse grid indexed in absolute source cell coordinates."""
    if len(data) < 1052:
        raise ValueError("Truncated LND header")
    count = struct.unpack_from("<I", data)[0] - 1
    lookup = data[4:1028]
    tiles, regions, block, tile, region, thumbnails = struct.unpack_from("<6I", data, 1028)
    if (block, tile, region) != (2520, 131074, 3076):
        raise ValueError("Unsupported LND record sizes")
    if not (1 <= count <= 255 and 1 <= regions <= 16 and tiles == len(LAYERS)):
        raise ValueError("Unsupported LND counts")
    if sorted(filter(bool, lookup)) != list(range(1, count + 1)):
        raise ValueError("Invalid LND block index")

    start = 1052
    for _ in range(thumbnails):
        if start + 20 > len(data):
            raise ValueError("Missing thumbnail header")
        length = struct.unpack_from("<I", data, start + 16)[0]
        if length < 4:
            raise ValueError("Invalid thumbnail size")
        start += 16 + length
    tables = start + count * block
    noise = tables + regions * region + tiles * tile
    end = noise + 2 * 65536
    if end > len(data):
        raise ValueError("Incomplete LND payload")

    if source is not None:
        source["tiles"] = [data[offset+2:offset+tile]
                           for offset in range(tables+regions*region, noise, tile)]
        source["nodes"] = {}
    cells = {}
    for i in range(count):
        base = start + i * block
        number, mx, my, bx, by = struct.unpack_from("<IffII", data, base + 2312)
        if (bx >= 32 or by >= 32 or number != i + 1 or lookup[bx * 32 + by] != number
                or mx != bx * 16 * STEP or my != by * 16 * STEP):
            raise ValueError(f"Inconsistent coordinates in block {i + 1}")
        # An adjacent block owns the shared seventeenth row/column.
        for dx in range(16):
            for dy in range(16):
                x, y = bx * 16 + dx, by * 16 + dy
                pos = base + (dx * 17 + dy) * 8
                level, flags = data[pos + 4], data[pos + 6]
                country = flags & 15
                if country >= regions:
                    raise ValueError("Invalid country")
                jitter = data[noise + (x % 256) * 256 + y % 256]
                entry = tables + country * region + 4 + 12 * min(255, level + jitter)
                a, b, ratio = struct.unpack_from("<III", data, entry)
                if max(a, b) >= tiles or ratio > 255:
                    raise ValueError("Invalid surface blend")
                if source is not None:
                    slot = tables + country*region + 4 + 12*((level+jitter) % 256)
                    first, second, blend = struct.unpack_from("<III", data, slot)
                    if max(first, second) >= tiles or blend > 255:
                        raise ValueError("Invalid source blend")
                    source["nodes"][x, y] = (first, second, blend, flags >> 7)
                cells[x, y] = (level, flags, LAYERS[a], LAYERS[b], ratio)
    stats = dict(blocks=count, thumbnails=thumbnails, countries=regions, tiles=tiles,
                 unparsed_tail_bytes=len(data) - end)
    return cells, stats


def smooth(lo, hi, value):
    t = min(1.0, max(0.0, (value - lo) / (hi - lo)))
    return t * t * (3 - 2 * t)


def surface(z, slope, a, b, ratio):
    """Blend each table pair with cliff and beach masks, quantize to 255."""
    cliff = smooth(0.38, 1.05, slope)
    beach = (1 - smooth(2.0, 5.0, z)) * (1 - cliff)
    base = 1 - cliff - beach
    weights = [0.0, 0.0, 255 * beach, 255 * cliff]
    weights[a] += ratio * base
    weights[b] += (255 - ratio) * base
    result = list(map(round, weights))
    result[weights.index(max(weights))] += 255 - sum(result)
    return result


def convert(data):
    digest = hashlib.sha256(data).hexdigest()
    if digest != LAND_SHA256:
        raise ValueError(f"Unknown Land1.lnd revision ({digest}). Verify texture slots before import.")
    cells, report = decode(data)
    xs, ys = zip(*cells)
    left, top = min(xs), min(ys)
    width, height = max(xs) - left + 2, max(ys) - top + 2
    output = bytearray(HEADER.pack(b"EDN1", width, height, left * STEP, top * STEP, STEP, SEA))
    splits = bytearray()
    empty = (0, 0, SAND, SAND, 255)
    dominant = Counter()
    water = Counter()

    def level(x, y):
        return cells.get((x, y), empty)[0]

    for y in range(top, top + height):
        for x in range(left, left + width):
            altitude, flags, first, second, ratio = cells.get((x, y), empty)
            slope = math.hypot(level(x+1, y) - level(x-1, y),
                               level(x, y+1) - level(x, y-1)) * RISE / (2 * STEP)
            z = altitude * RISE
            weights = surface(z, slope, first, second, ratio)
            output.extend(VERTEX.pack(z, *weights))
            splits.append(flags >> 7)
            if (x, y) in cells:
                water["wet" if flags & 0x50 else "coast" if flags & 0x20 else "dry"] += 1
                if z > SEA:
                    dominant[weights.index(max(weights))] += 1
    output.extend(splits)
    peak = max(cells, key=lambda p: cells[p][0])
    report.update(source=LAND.as_posix(), source_sha256=digest, grid=[width, height],
                  origin_m=[left * STEP, top * STEP], step_m=STEP, water_level_m=SEA,
                  peak_m=[peak[0] * STEP, peak[1] * STEP, round(level(*peak) * RISE, 2)],
                  source_cells=len(cells), source_water_flags=dict(water),
                  land_dominant={name: dominant[i] for i, name in enumerate(("grass", "dirt", "sand", "rock"))},
                  split_one=sum(splits), output_sha256=hashlib.sha256(output).hexdigest(),
                  unsupported=["legacy lighting", "unparsed LND trailer"])
    return output, report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", "--root", type=Path, default=GAME, help="Original game directory")
    args = parser.parse_args()
    result, report = convert((args.game / LAND).read_bytes())
    target = ROOT / "Content/Local/Island.bin"
    target.parent.mkdir(parents=True, exist_ok=True)
    temp = target.with_suffix(".tmp")
    temp.write_bytes(result)
    temp.replace(target)
    summary = json.dumps(report, indent=2)
    saved = ROOT / "Saved/Terrain.json"
    saved.parent.mkdir(parents=True, exist_ok=True)
    saved.write_text(summary + "\n", encoding="utf-8")
    print(summary)
    print("Bay view (m): camera (1800, 2110, 180), focus (1840, 2600, 28)")
    print("Overview (m): camera (1960, 1240, 670), focus (2180, 2580, 30)")


if __name__ == "__main__":
    main()
