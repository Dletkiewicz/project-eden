import math
import struct
import unittest

import hand


class HandFormatTests(unittest.TestCase):
    def test_child_then_parent_rotation(self):
        root = (0, 1, 0, -1, 0, 0, 0, 0, 1, 3, 0, 0)
        child = (1, 0, 0, 0, 1, 0, 0, 0, 1, 5, 0, 0)
        result = hand.skin([(1, 2, 3)], [1], [-1, 0], [root, child])
        self.assertEqual(result, [[1, 6, 3]])

    def test_invalid_inputs(self):
        with self.assertRaises(ValueError):
            hand.geometry(b"L3D0", {})
        with self.assertRaises(ValueError):
            hand.texture(bytes(125))


@unittest.skipUnless((hand.GAME / "Data/CTR/hh.HBN").exists(), "no retail hand")
class HandRetailTests(unittest.TestCase):
    def test_source_geometry_and_poses(self):
        from hand_anim import poses

        source = (hand.GAME / "Data/CreatureMesh/Hand_Boned_Base2.l3d").read_bytes()
        mesh = hand.geometry(source, poses(hand.GAME))
        self.assertEqual(len(mesh["vertices"]), 141)
        self.assertEqual(mesh["indices"], struct.unpack_from("<507H", source, 5984))
        for i, vertex in enumerate(mesh["vertices"]):
            self.assertEqual(tuple(vertex[3:]), struct.unpack_from("<2f", source, 1484+32*i))
        neutral = [vertex[:3] for vertex in mesh["vertices"]]
        for name in ("point", "grip", "drag", "hover"):
            self.assertEqual(len(mesh[name]), len(neutral))
            self.assertEqual(mesh[name][124:], neutral[124:])
            self.assertGreater(max(math.dist(p, q) for p, q in zip(neutral, mesh[name])), 1)

    def test_texture_channels_and_origin(self):
        raw = (hand.GAME / "Data/hand.raw").read_bytes()
        tga = hand.texture(raw)
        self.assertEqual(struct.unpack_from("<HHBB", tga, 12), (64, 64, 24, 32))
        for i in range(0, len(raw), 3):
            self.assertEqual(raw[i:i+3], tga[18+i:21+i][::-1])
