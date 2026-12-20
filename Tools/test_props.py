"""Run with python -m unittest discover -s Tools -p test_props.py -v."""
import math
import re
import struct
import tempfile
import unittest
from pathlib import Path

if __package__:
    from . import props
else:
    import props


class CodecTests(unittest.TestCase):
    def test_bc1_endpoints_interpolation_and_hole(self):
        indices = 0b11100100
        block = struct.pack("<HHI", 0xf800, 0x001f, indices)
        self.assertEqual(props.decode_block(block, False)[:4],
                         [(255, 0, 0, 255), (0, 0, 255, 255),
                          (170, 0, 85, 255), (85, 0, 170, 255)])
        block = struct.pack("<HHI", 0, 0xffff, indices)
        self.assertEqual(props.decode_block(block, False)[3][-1], 0)

    def test_bc2_uses_independent_alpha_and_four_colors(self):
        data = struct.pack("<QHHI", 0xf3, 0, 0xffff, 15)
        self.assertEqual(props.decode_block(data, True)[:2],
                         [(170, 170, 170, 51), (170, 170, 170, 255)])

    def test_invalid_pack_sizes(self):
        with self.assertRaises(ValueError):
            list(props.sections(b"garbage"))
        with self.assertRaises(ValueError):
            list(props.sections(b"LiOnHeAd" + struct.pack("<32sI", b"Info", 1)))

    def test_subdivision_shares_edges(self):
        points = [(0, 0), (1, 0), (1, 1), (0, 1)]
        faces = props.refine(points, [(0, 1, 2), (0, 2, 3)])
        self.assertEqual(len(faces), 8)
        self.assertEqual(len(points), 9)
        self.assertEqual(points.count((0.5, 0.5)), 1)


@unittest.skipUnless((props.GAME / "Data/AllMeshes.g3d").exists(), "no retail data")
class LocalImportTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "Buildings.tga"
            cls.scene, cls.report = props.convert(props.GAME, path)
            cls.atlas = path.read_bytes()

    def test_atlas_placement_and_wrapping(self):
        size = props.ATLAS_SIZE
        self.assertEqual(len(self.atlas), 18 + size * size * 3)
        self.assertEqual(self.atlas[2], 2)
        self.assertEqual(struct.unpack_from("<HHBB", self.atlas, 12), (size, size, 24, 32))
        arc = props.Archive((props.GAME / "Data/AllMeshes.g3d").read_bytes())
        self.assertEqual(len(set(self.report["atlasSlots"])), 26)
        for i, texture in enumerate(self.report["atlasSlots"]):
            for dx, dy in [(13, 61), (243, 16), (-3, 10), (258, 254), (1, -3), (275, 258)]:
                x = (i % 6) * 320 + 32 + dx
                y = (i // 6) * 320 + 32 + dy
                offset = 18 + (y * size + x) * 3
                rgb = arc.sample(texture, dx / 256, dy / 256)[:3]
                self.assertEqual(self.atlas[offset:offset+3], bytes(rgb[::-1]))

    def test_atlas_uv(self):
        arc = props.Archive((props.GAME / "Data/AllMeshes.g3d").read_bytes())
        tex, vertices, _ = next(arc.parts(207, {0xe0000800}))
        self.assertEqual(tex, self.report["atlasSlots"][0])
        points = self.scene["meshes"][0]["vertices"]
        for point, original in zip(points, vertices):
            for uv, local in zip(point[6:], original[3:5]):
                self.assertAlmostEqual(uv * 2048, 32 + local * 256, places=5)
        self.assertEqual({len(p) for p in points}, {6, 8})
        for mesh in self.scene["meshes"]:
            self.assertTrue(all(0 <= uv <= 1 for p in mesh["vertices"] for uv in p[6:]))

    def test_retail_placements(self):
        self.assertEqual(len(self.scene["meshes"]), 50)
        self.assertEqual(len(self.scene["instances"]), 354)
        self.assertEqual(len(self.scene["trees"]), 1395)
        self.assertEqual(len(self.scene["treeTypes"]), 1395)
        self.assertEqual(self.report["exported"]["CREATE_MOBILE_STATIC"], 241)
        self.assertEqual(self.report["exported"]["CREATE_MOBILEOBJECT"], 51)
        index, x, y, angle, scale = self.scene["instances"][0]
        self.assertEqual(self.scene["meshes"][index]["name"], "MSH_B_NORS_3")
        self.assertEqual((x, y, scale), (1755.09, 2692.52, 0.99))
        self.assertAlmostEqual(angle, math.degrees(4.710), places=5)

    def test_exact_script_anchors(self):
        source = (props.GAME / "Scripts/Land1.txt").read_text("latin1")
        props_xy, trees_xy = [], []
        commands = {"CREATE_MOBILE_STATIC", "CREATE_ABODE", "CREATE_TOWN_CENTRE",
                    "CREATE_NEW_FEATURE", "CREATE_ANIMATED_STATIC", "CREATE_BONFIRE",
                    "CREATE_MOBILEOBJECT"}
        for line in source.splitlines():
            op = line.partition("(")[0]
            if op in commands or op == "CREATE_NEW_TREE":
                x, y = re.search(r'"([0-9.]+),([0-9.]+)"', line).groups()
                target = props_xy if op in commands else trees_xy
                target.append([float(x), float(y)])
        self.assertEqual(props_xy, [v[1:3] for v in self.scene["instances"]])
        self.assertEqual(trees_xy, [v[:2] for v in self.scene["trees"]])

    def test_gate_bind_pose(self):
        meshes = {m["name"]: m for m in self.scene["meshes"]}
        gate = meshes["MSH_B_NORS_GATE"]["vertices"]
        self.assertAlmostEqual(max(p[2] for p in gate), 32.756, places=3)
        self.assertGreater(min(p[2] for p in gate), -0.1)
        self.assertLess(max(abs(p[1]) for p in gate), 2.5)

    def test_norse_side_plinths(self):
        homes = {"MSH_B_NORS_" + key for key in ("1", "2", "2_A", "3", "4", "5")}
        found = set()
        for mesh in self.scene["meshes"]:
            points = mesh["vertices"]
            tops = [p for p in points if len(p) == 6 and p[2] == 0.22]
            if not tops:
                continue
            found.add(mesh["name"])
            self.assertEqual(len(tops) % 4, 0)
            self.assertTrue(all(abs(p[0]) > 1 for p in tops))
            self.assertEqual(max(p[2] for p in points), max(p[2] for p in points if len(p) == 8))
        self.assertEqual(found, homes)

    def test_mobile_static_pose(self):
        mobile = [row for row in self.scene["instances"] if len(row) == 8]
        self.assertEqual(len(mobile), 241)
        self.assertEqual(sum(len(row) == 5 for row in self.scene["instances"]), 113)
        self.assertEqual(mobile[0][1:3], [1325.97, 2431.08])
        self.assertAlmostEqual(mobile[0][3], math.degrees(-3.112364), places=5)
        self.assertEqual(mobile[0][4:], [0.267, 0.372027, 0.155651, 0.081321])

    def test_geometry_and_winding(self):
        for mesh in self.scene["meshes"]:
            with self.subTest(mesh=mesh["name"]):
                points, indices = mesh["vertices"], mesh["indices"]
                self.assertEqual(len(indices) % 3, 0)
                self.assertTrue(0 <= min(indices) <= max(indices) < len(points))
                self.assertTrue(all(0 <= c <= 255 for p in points for c in p[3:6]))
                # Positive aggregate orientation is a sanity check, even for
                # open meshes. It does not imply a watertight solid.
                volume = 0
                for a, b, c in zip(*[iter(indices)] * 3):
                    p, q, r = points[a], points[b], points[c]
                    u, v, w = (q[i] - p[i] for i in range(3))
                    x, y, z = (r[i] - p[i] for i in range(3))
                    normal = (v*z - w*y, w*x - u*z, u*y - v*x)
                    self.assertGreater(math.hypot(*normal), 1e-8)
                    volume += sum(i*j for i, j in zip(p, normal))
                if "_FENCE_" in mesh["name"]:
                    self.assertAlmostEqual(volume, 0, places=4)  # double-sided sheets
                else:
                    self.assertGreater(volume, 0)


if __name__ == "__main__":
    unittest.main()
