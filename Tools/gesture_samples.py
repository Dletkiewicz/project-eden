"""Export local gesture traces for the UE regression test, never for gameplay."""
import hashlib
import math
from pathlib import Path
import struct
from zipfile import ZipFile


ROOT = Path(__file__).resolve().parents[1]
ARCHIVE = ROOT / "Data.zip"
OUTPUT = ROOT / "Saved/GestureSamples.txt"
# IDs refer to the shapes in Eden, independent of the current selection mode.
EDEN = {1: 4, 3: 5, 13: 1, 15: 3}
SOURCES = {
    "Data/Gestures.jty": (131872, "4020997779c03f34b00a9b01aee5701ee2277796911d701085d1ea13ea3f7bad"),
    "Data/HandDemo/Gestures.hnd": (54064, "c0e030dcddb380d3a016a628672906357d19039cfb563c8ded7585ae688b5268"),
}


def _read(bundle, name):
    size, digest = SOURCES[name]
    if bundle.getinfo(name).file_size != size:
        raise ValueError(f"Unexpected size of {name}")
    data = bundle.read(name)
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f"Unverified version of {name}")
    return data


def _templates(data):
    count, = struct.unpack_from("<I", data)
    if len(data) != 4 + count * 1628:
        raise ValueError("Unexpected gesture record count")
    for i in range(count):
        base = 4 + 1628 * i
        length, gesture = struct.unpack_from("<B3xB", data, base + 1600)
        if not 2 <= length <= 80:
            raise ValueError(f"Invalid point count in template {i}")
        if gesture in EDEN:
            points = [struct.unpack_from("<f4xf", data, base + 20 * j) for j in range(length)]
            yield f"Jty{i:02d}", EDEN[gesture], points


def _line(name, shape, points):
    if not all(math.isfinite(v) for p in points for v in p):
        raise ValueError(f"Invalid point in {name}")
    xs, ys = zip(*points)
    x0, y0 = min(xs), min(ys)
    width, height = max(xs) - x0, max(ys) - y0
    if not width or not height:
        raise ValueError(f"Empty gesture axis in {name}")
    values = (f"{(x-x0)/width:.8f} {(y-y0)/height:.8f}" for x, y in points)
    return f"{name} {shape} " + " ".join(values)


def samples(archive):
    with ZipFile(archive) as bundle:
        templates = _read(bundle, "Data/Gestures.jty")
        demo = _read(bundle, "Data/HandDemo/Gestures.hnd")
    rows = [_line(*record) for record in _templates(templates)]
    # Zero-based frames of the two strokes. Exclude the cursor repositioning
    # and long pauses between them. The .hnd recording includes repeated points.
    for name, shape, first, last in [("DemoSpiral", 4, 44, 118), ("DemoFood", 5, 229, 281)]:
        points = [struct.unpack_from("<ff", demo, i * 124 + 52) for i in range(first, last + 1)]
        rows.append(_line(name, shape, points))
    return rows


if __name__ == "__main__":
    lines = samples(ARCHIVE)
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_text("\n".join(lines) + "\n", encoding="ascii", newline="\n")
    print(f"EDEN_GESTURE_SAMPLES count={len(lines)} output={OUTPUT.name}")
