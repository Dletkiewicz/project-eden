"""Run with python -m unittest discover -s Tools -p test_terrain.py -v."""
import struct
import unittest

if __package__:
    from . import terrain as t
else:
    import terrain as t


def fixture():
    # One block at (2,3) with one country and a deterministic blend.
    data = bytearray(1052 + 2520 + 3076 + 14 * 131074 + 131072)
    data[0] = 2
    data[4 + 2 * 32 + 3] = 1
    struct.pack_into("<6I", data, 1028, 14, 1, 2520, 131074, 3076, 0)
    struct.pack_into("<IffII", data, 1052 + 2312, 1, 320, 480, 2, 3)
    loc = 1052 + 8 * (17 * 6 + 9)
    data[loc+4] = 33
    data[loc+6] = 128
    data[-131072 + 38 * 256 + 57] = 2
    struct.pack_into("<III", data, 1052 + 2520 + 4 + 35 * 12, 1, 6, 145)
    return data


class GridTests(unittest.TestCase):
    def test_sparse_coordinates_and_noise(self):
        cells, stats = t.decode(fixture())
        self.assertEqual(len(cells), 256)
        self.assertEqual(stats["unparsed_tail_bytes"], 0)
        self.assertEqual(cells[38, 57], (33, 128, t.GRASS, t.SAND, 145))
        self.assertNotIn((48, 48), cells)

    def test_wrong_version(self):
        with self.assertRaisesRegex(ValueError, "revision"):
            t.convert(fixture())

    def test_reject_damaged_file(self):
        for size in (0, 1051, 1100, -1):
            with self.subTest(size=size), self.assertRaises(ValueError):
                t.decode(fixture()[:size])
        for offset in (4, 1028, 1036, 1048, 1052 + 2312, 1052 + 6, 1052 + 2520 + 4):
            data = fixture()
            data[offset] = 255
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                t.decode(data)

    def test_surface_masks(self):
        self.assertEqual(t.surface(1, 0, t.GRASS, t.DIRT, 10), [0, 0, 255, 0])
        self.assertEqual(t.surface(10, 0, t.GRASS, t.DIRT, 10), [10, 245, 0, 0])
        self.assertEqual(t.surface(10, 2, t.GRASS, t.DIRT, 10), [0, 0, 0, 255])
        for ratio in range(256):
            weights = t.surface(3.1, 0.63, t.GRASS, t.DIRT, ratio)
            self.assertEqual(sum(weights), 255)
            self.assertGreaterEqual(min(weights), 0)


@unittest.skipUnless((t.GAME / t.LAND).is_file(), "Local installation unavailable")
class IslandTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = (t.GAME / t.LAND).read_bytes()
        cls.grid, cls.report = t.convert(cls.data)

    def test_layout_and_weights(self):
        self.assertEqual(struct.unpack_from("<4sIIfff", self.grid), (b"EDN1", 225, 209, 1120, 1600, 10))
        self.assertEqual(len(self.grid), 28 + 225 * 209 * 9)
        self.assertEqual(self.report["peak_m"], [2390, 2470, 166.16])
        self.assertEqual(self.report["source_cells"], 25600)
        self.assertEqual(self.report["split_one"], 16215)
        self.assertTrue(all(self.report["land_dominant"].values()))
        for z, *weights in struct.iter_unpack("<f4B", self.grid[28:28+225*209*8]):
            self.assertEqual(sum(weights), 255)
            self.assertTrue(0 <= z < 167)

    def test_all_heights_splits_and_shoreline(self):
        # Independent traversal from LND lookup, without using parsed coordinates.
        water = struct.unpack_from("<f", self.grid, 24)[0]
        for i in range(225 * 209):
            x, y = 112 + i % 225, 160 + i // 225
            block = self.data[4 + 32 * (x // 16) + y // 16]
            raw, flags = 0, 0x10
            if block:
                pos = 460812 + (block-1)*2520 + 8*((x%16)*17 + y%16)
                raw, flags = self.data[pos+4], self.data[pos+6]
            z = struct.unpack_from("<f", self.grid, 28 + i * 8)[0]
            self.assertAlmostEqual(z, raw * 0.67, delta=0.00001)
            self.assertEqual(self.grid[28 + 225*209*8 + i], int(bool(flags & 128)))
            self.assertEqual(z < water, bool(flags & 16))


if __name__ == "__main__":
    unittest.main()
