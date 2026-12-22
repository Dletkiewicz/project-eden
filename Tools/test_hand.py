import math
import struct
import unittest

import hand
import hand_anim


def apply_joint(point, transform):
    """Apply a unit quaternion using two cross products, then translate."""
    x, y, z, w, tx, ty, tz = transform
    a, b, c = point
    u, v, s = 2*(y*c-z*b), 2*(z*a-x*c), 2*(x*b-y*a)
    return (a+w*u+y*s-z*v+tx, b+w*v+z*u-x*s+ty, c+w*s+x*v-y*u+tz)


class HandFormatTests(unittest.TestCase):
    def test_child_then_parent_rotation(self):
        root = (0, 1, 0, -1, 0, 0, 0, 0, 1, 3, 0, 0)
        child = (1, 0, 0, 0, 1, 0, 0, 0, 1, 5, 0, 0)
        result = hand.skin([(1, 2, 3)], [1], [-1, 0], [root, child])
        self.assertEqual(result, [[1, 6, 3]])

    def test_invalid_inputs(self):
        with self.assertRaises(ValueError):
            hand.geometry(b"L3D0", hand.GAME)
        with self.assertRaises(ValueError):
            hand.texture(bytes(125))

    def test_bad_frame_span_and_duplicate_tracks(self):
        blob = b"_" + struct.pack("<I24x4I2I48x", 533, 2, 22, 2, 0, 3, 3)
        with self.assertRaisesRegex(ValueError, "frame span"):
            hand_anim.read_clip(blob, 1, len(blob)-1, [None]*22)
        with self.assertRaisesRegex(ValueError, "tracks"):
            hand_anim.read_clip(blob, 1, len(blob), [None]*22)


@unittest.skipUnless((hand.GAME / "Data/CTR/hh.HBN").exists(), "no retail hand")
class HandRetailTests(unittest.TestCase):
    def test_source_geometry_and_poses(self):
        source = (hand.GAME / "Data/CreatureMesh/Hand_Boned_Base2.l3d").read_bytes()
        mesh = hand.geometry(source, hand.GAME)
        self.assertEqual(len(mesh["vertices"]), 141)
        self.assertEqual(mesh["indices"], struct.unpack_from("<507H", source, 5984))
        for i, vertex in enumerate(mesh["vertices"]):
            self.assertEqual(tuple(vertex[3:]), struct.unpack_from("<2f", source, 1484+32*i))
        neutral = [vertex[:3] for vertex in mesh["vertices"]]
        for name in ("point", "grip", "drag", "hover"):
            self.assertEqual(len(mesh[name]), len(neutral))
            self.assertEqual(mesh[name][124:], neutral[124:])
            self.assertGreater(max(math.dist(p, q) for p, q in zip(neutral, mesh[name])), 1)

    def test_all_clip_frames_match_matrix_skin(self):
        source = (hand.GAME / "Data/CreatureMesh/Hand_Boned_Base2.l3d").read_bytes()
        mesh = hand.geometry(source, hand.GAME)
        rig = mesh["rig"]
        clips = rig["clips"]
        self.assertEqual(len(clips), 18)
        self.assertEqual(sum(len(c["frames"]) for c in clips.values()), 60)
        self.assertNotIn("point_lr", clips)
        self.assertEqual(clips["idle"]["duration"], 0.266)
        self.assertEqual(clips["drag_lr"]["times"], [0, 0.5, 1])
        self.assertEqual(clips["idle_fb"]["times"], [0, 0.25, 0.5, 0.75, 1])
        self.assertNotEqual(*clips["zoom"]["sourceRoot"][:2])
        bind = [struct.unpack_from("<12f", source, 112+60*i) for i in range(22)]
        raw = hand_anim.animations(hand.GAME, bind)
        original = [struct.unpack_from("<3f", source, 1472+32*i) for i in range(141)]
        bones = [v[3] for v in rig["vertices"]]
        for action, clip in clips.items():
            for index, frame in enumerate(clip["frames"]):
                self.assertEqual(len(frame), 22)
                for bone_index, transform in enumerate(frame):
                    self.assertAlmostEqual(math.hypot(*transform[:4]), 1)
                    if index:
                        previous = clip["frames"][index-1][bone_index]
                        self.assertGreaterEqual(sum(a*b for a, b in zip(previous[:4], transform[:4])), 0)
                matrices = [bind[0], *raw[action]["frames"][index][1:]]
                expected = hand.skin(original, bones, rig["parents"], matrices)
                for k, (x, y, z, bone) in enumerate(rig["vertices"]):
                    point = (x, y, z)
                    while bone != -1:
                        point = apply_joint(point, frame[bone])
                        bone = rig["parents"][bone]
                    self.assertLess(math.dist(expected[k], point), 0.002, (action, index, k))
                    if action in hand_anim.LEGACY and index == len(clip["frames"])-1:
                        self.assertLess(math.dist(mesh[action][k], point), 0.002)

    def test_texture_channels_and_origin(self):
        raw = (hand.GAME / "Data/hand.raw").read_bytes()
        tga = hand.texture(raw)
        self.assertEqual(struct.unpack_from("<HHBB", tga, 12), (64, 64, 24, 32))
        for i in range(0, len(raw), 3):
            self.assertEqual(raw[i:i+3], tga[18+i:21+i][::-1])
