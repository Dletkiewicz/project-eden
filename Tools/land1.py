"""Read the retail tutorial shot and source terrain palette without executing LHVM."""
import argparse
import hashlib
import json
import struct
from pathlib import Path
from terrain import GAME, LAND, ROOT, LAND_SHA256, decode

CHL = "0cc4cf1c0a84a3aefef3f091cb5bddbe4b036d4b451579a9e9099531ed7ff9b9"


def camera(data):
    if hashlib.sha256(data).hexdigest() != CHL or data[:8] != b"LHVM" + struct.pack("<I", 7):
        raise ValueError("Unsupported tutorial script revision")
    offset = 12
    for _ in range(struct.unpack_from("<I", data, 8)[0]):
        offset = data.index(0, offset)+1
    offset += 4

    def vector(start, line, call):
        values = []
        for j in range(7):
            pos = offset + 20*(start+j)
            op, mode, kind, value, row = struct.unpack_from("<5I", data, pos)
            if row != line or mode != 0:
                raise ValueError("Unexpected camera instruction")
            if j < 6 and j % 2 == 0 and op == 2 and kind == 2:
                values.append(struct.unpack_from("<f", data, pos+12)[0])
            elif j == 6 and op == 5 and value == call and len(values) == 3:
                return [values[0], values[2], values[1]]
            elif op != 23 or kind != 3:
                raise ValueError("Unexpected camera command")
        raise ValueError("Missing camera command")

    return dict(eye=vector(11105, 281, 27), target=vector(11115, 282, 27))


def export(game):
    data = (game / LAND).read_bytes()
    if hashlib.sha256(data).hexdigest() != LAND_SHA256:
        raise ValueError("Unsupported terrain revision")
    shot = camera((game / "Scripts/Quests/challenge.chl").read_bytes())
    source = {}
    decode(data, source)
    pixels = bytearray(1024*1024*3)
    nodes = bytearray(512*512*4)
    for i, tile in enumerate(source["tiles"]):
        for j, (v,) in enumerate(struct.iter_unpack("<H", tile)):
            pos = ((256*(i//4)+j//256)*1024 + 256*(i%4)+j%256)*3
            pixels[pos:pos+3] = bytes(((v >> shift) & 31)*255//31 for shift in (0, 5, 10))
    for (x, y), (a, b, ratio, split) in source["nodes"].items():
        pos = (y*512+x)*4
        nodes[pos:pos+4] = bytes((ratio, b, a, 255*split))
    for name, size, channels, raw in (("Land1Tiles", 1024, 3, pixels), ("Land1Nodes", 512, 4, nodes)):
        header = struct.pack("<BBB9xHHBB", 0, 0, 2, size, size, channels*8, 40 if channels == 4 else 32)
        (ROOT / f"Saved/{name}.tga").write_bytes(header + raw)
    (ROOT / "Content/Local/Opening.json").write_text(json.dumps(shot))
    print("Land1 tutorial camera", shot)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", type=Path, default=GAME)
    export(parser.parse_args().game)
