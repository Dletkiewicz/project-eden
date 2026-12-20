"""Check the first playable location against the independent retail boundary."""
import struct
import unittest

from land1 import camera, GAME
from terrain import decode, LAND


@unittest.skipUnless((GAME / LAND).exists(), "no retail data")
class OpeningTests(unittest.TestCase):
    def test_drag_camera_inside_begin_zone(self):
        raw = (GAME / "Data/Zones/land1begin.exc").read_bytes()
        count = struct.unpack_from("<I", raw, 72)[0]
        self.assertEqual(count, 39)
        polygon = [(x, y) for x, _, y in struct.iter_unpack("<fff", raw[76:76+count*12])]

        def inside(x, y):
            return sum((ay > y) != (by > y) and x < ax+(y-ay)*(bx-ax)/(by-ay)
                       for (ax, ay), (bx, by) in zip(polygon, polygon[1:]+polygon[:1])) % 2

        shot = camera((GAME / "Scripts/Quests/challenge.chl").read_bytes())
        for x, y, _ in shot.values():
            self.assertTrue(inside(x, y))
        self.assertFalse(inside(1441.56, 2081.76))
        self.assertAlmostEqual(shot["target"][2], 6.726, places=4)

    def test_original_materials(self):
        source = {}
        grid, _ = decode((GAME / LAND).read_bytes(), source)
        self.assertEqual(len(source["tiles"]), 14)
        self.assertEqual(len(source["nodes"]), len(grid))
        for point, (a, b, ratio, split) in source["nodes"].items():
            self.assertLess(max(a, b), 14)
            self.assertLessEqual(ratio, 255)
            self.assertEqual(split, grid[point][1] >> 7)

    def test_unrecognized_script(self):
        with self.assertRaises(ValueError):
            camera(b"LHVM")
