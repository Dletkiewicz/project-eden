"""Geometry checks for both artificial input and optional user-supplied meshes."""
import math
import struct
import unittest
import zlib
from pathlib import Path
from zipfile import ZipFile

if __package__:
    from . import temple_mesh as mesh
else:
    import temple_mesh as mesh


def triangle():
    # Header, submesh directory, submesh, primitive directory, material, geometry.
    data = bytearray(258)
    struct.pack_into("<4s4I", data, 0, b"L3D0", 0, len(data), 1, 76)
    struct.pack_into("<7I", data, 76, 80, 0x2800, 1, 100, 0, 0, 104)
    struct.pack_into("<8I", data, 104, 7, 0, 0xffffffff, 0xff452114, 3, 152, 1, 248)
    for i, (x, y) in enumerate(((0, 0), (1, 0), (0, 1))):
        struct.pack_into("<8f", data, 152 + i * 32, x, y, 0, x, y, 0, 0, 1)
    struct.pack_into("<3H", data, 248, 0, 1, 2)
    return data


def compress(raw):
    return struct.pack("<I", len(raw)) + zlib.compress(raw)


class MeshTests(unittest.TestCase):
    def test_round_trip_includes_skin_outside_mesh(self):
        raw = bytes(triangle()) + b"external skin"
        packed = compress(raw)
        self.assertEqual(mesh.unpack(packed), raw)
        self.assertEqual(mesh.parse(packed), mesh.parse(raw))
        item, = mesh.parse(raw)
        self.assertEqual((item["sub"], item["primitive"], item["flags"]), (0, 0, 0x2800))
        self.assertEqual((item["material"], item["texture"], item["color"]), (7, 0xffffffff, 0xff452114))
        self.assertEqual(item["vertices"][2], (0, 1, 0, 0, 1, 0, 0, 1))
        self.assertEqual(item["faces"], [(0, 1, 2)])
        self.assertEqual(mesh.matrices(raw), [])
        self.assertEqual(mesh.points(raw), [])

    def test_invalid_compression(self):
        packed = compress(triangle())
        for bad in (packed[:-1], packed + b"suffix", packed[:5] + b"bad",
                    b"\xff" * 4 + packed[4:], struct.pack("<I", 128) + packed[4:]):
            with self.assertRaises(ValueError):
                mesh.unpack(bad)

    def test_bounds_and_numeric_checks(self):
        for pos, fmt, value in ((8, "I", 10000), (12, "I", 100000), (16, "I", 0),
                                (84, "I", 0), (100, "I", 256), (120, "I", 1 << 20),
                                (132, "I", 257), (248, "H", 3), (152, "f", math.nan)):
            with self.subTest(offset=pos):
                data = triangle()
                struct.pack_into("<" + fmt, data, pos, value)
                with self.assertRaises(ValueError):
                    mesh.parse(bytes(data) + b"other bytes outside mesh")

    def test_markers_after_footprint(self):
        m = triangle() + bytearray(12 + 12 + 60)
        struct.pack_into("<2I", m, 4, 0x108000, len(m))
        struct.pack_into("<3I", m, 64, 1, 258, 270)
        struct.pack_into("<3f", m, 258, 6, 8, 10)
        struct.pack_into("<I", m, 278, 12)
        transform = (1, 0, 0, 0, 1, 0, 0, 0, 1, 8, 9, -4)
        struct.pack_into("<3I12f", m, 282, 60, 1, 294, *transform)
        self.assertEqual(mesh.points(m), [(6, 8, 10)])
        self.assertEqual(mesh.matrices(compress(m)), [transform])
        struct.pack_into("<I", m, 290, 300)
        with self.assertRaises(ValueError):
            mesh.matrices(m)


_ZIP = Path(__file__).resolve().parents[1] / "Data.zip"


@unittest.skipUnless(_ZIP.is_file(), "no supplied model bundle")
class BundleTests(unittest.TestCase):
    def test_citadel_components(self):
        with ZipFile(_ZIP) as archive:
            for name, primitives, faces, sockets in (
                    ("b_first_temple", 17, 1758, 16), ("Entrance", 1, 50, 0),
                    ("B_WORSHIP", 4, 131, 16), ("b_temple00", 17, 1758, 16)):
                with self.subTest(model=name):
                    raw = archive.read(f"Data/Citadel/OutsideMeshes/{name}_l3d.zzz")
                    parts = mesh.parse(raw)
                    self.assertEqual(len(parts), primitives)
                    self.assertEqual(sum(len(p["faces"]) for p in parts), faces)
                    self.assertEqual(len(mesh.matrices(raw)), sockets)
                    self.assertEqual(len(mesh.points(raw)), int(name == "B_WORSHIP"))
                    if name == "b_first_temple":
                        expanded = mesh.unpack(raw)
                        size = mesh.u32(expanded, 8)
                        self.assertEqual(mesh.u32(expanded, size), parts[0]["texture"])
