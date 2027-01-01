"""Verify the gesture fixture format and the hand recording's screen axes."""
from collections import Counter
import struct
import unittest

from gesture_samples import ARCHIVE, _line, _templates, samples


class GestureSampleTests(unittest.TestCase):
    def test_corner_stride_and_independent_axes(self):
        blob = bytearray(4 + 1628)
        struct.pack_into("<I", blob, 0, 1)
        struct.pack_into("<II", blob, 1604, 3, 13)
        for i, (x, y) in enumerate([(4., 7.), (2., 4.), (3., 1.)]):
            struct.pack_into("<fff", blob, 4 + 20 * i, x, 99., y)
        record, = _templates(blob)
        name, shape, *coords = _line(*record).split()
        self.assertEqual((name, shape), ("Jty00", "1"))
        self.assertEqual(list(map(float, coords)), [1, 1, 0, .5, .5, 0])

    def test_bad_record_or_stroke(self):
        for length in (0, 81):
            blob = bytearray(4 + 1628)
            struct.pack_into("<I", blob, 0, 1)
            blob[1604] = length
            with self.assertRaisesRegex(ValueError, "point count"):
                list(_templates(blob))
        with self.assertRaisesRegex(ValueError, "record count"):
            list(_templates(blob[:-1]))
        for point in [(0, 5), (float("nan"), 1)]:
            with self.assertRaises(ValueError):
                _line("Bad", 1, [(0, 0), point])

    @unittest.skipUnless(ARCHIVE.is_file(), "Local Data.zip unavailable")
    def test_recorded_strokes(self):
        lines = samples(ARCHIVE)
        self.assertEqual(len(lines), 19)
        self.assertEqual(Counter(row.split()[1] for row in lines), {"1": 10, "3": 1, "4": 3, "5": 5})
        paths = {}
        for row in lines:
            name, shape, *raw = row.encode("ascii").decode().split()
            self.assertNotIn(name, paths)
            self.assertEqual(len(raw) % 2, 0)
            xs, ys = (list(map(float, raw[offset::2])) for offset in range(2))
            for axis in (xs, ys):
                self.assertEqual((min(axis), max(axis)), (0., 1.))
            paths[name] = shape, xs, ys
        shape, xs, ys = paths["DemoSpiral"]
        self.assertEqual((shape, len(xs)), ("4", 75))
        self.assertLess(xs.index(1), ys.index(1))
        self.assertLess(ys.index(1), xs.index(0))
        shape, xs, ys = paths["DemoFood"]
        self.assertEqual((shape, len(xs)), ("5", 53))
        self.assertGreater(xs[0] - xs[-1], .75)
        self.assertGreater(ys[-1] - ys[0], .75)
