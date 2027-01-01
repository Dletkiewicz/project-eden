import struct
import unittest

import trees
from props import Archive, GAME, TILE


@unittest.skipUnless((GAME / "Data/AllMeshes.g3d").exists(), "no retail data")
class TreeImportTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.scene, cls.atlas = trees.convert(GAME)
        cls.source = Archive((GAME / "Data/AllMeshes.g3d").read_bytes())

    def test_types_and_geometry(self):
        meshes = self.scene["meshes"]
        self.assertEqual({m["name"] for m in meshes}, {f"Tree_{i}" for i in [0, 1, *range(3, 16), 22]})
        self.assertEqual(sum(len(m["indices"]) for m in meshes), 329*3)
        for mesh in meshes:
            vertices = mesh["vertices"]
            self.assertEqual(mesh["height"], max(p[2] for p in vertices))
            self.assertTrue(all(0 <= i < len(vertices) for i in mesh["indices"]))
            self.assertTrue(all(len(p) == 8 and all(0 <= v <= 1 for v in p[6:]) for p in vertices))

    def test_palm_uv_and_winding(self):
        mesh = next(m for m in self.scene["meshes"] if m["name"] == "Tree_8")
        tex, points, faces = next(self.source.parts(586, {0xe0000800, 0x20000800}))
        left, top = trees.origin(self.scene["atlasSlots"].index(tex))
        for p, (x, y, z, u, v, *_) in zip(mesh["vertices"], points, strict=True):
            self.assertEqual(p[:3], [x, z, y])
            self.assertAlmostEqual((p[6]*trees.SIZE-left)/TILE, u)
            self.assertAlmostEqual((p[7]*trees.SIZE-top)/TILE, v)
        self.assertEqual(mesh["indices"], [i for a, b, c in faces for i in (a, c, b)])

    def test_pick_mask_matches_every_atlas_texel(self):
        mask = trees.pick_mask(self.atlas)
        self.assertEqual(len(mask), trees.SIZE ** 2)
        self.assertIn(0, mask)
        self.assertIn(255, mask)
        self.assertEqual(mask, self.atlas[18:][3::4])

    def test_atlas_color_alpha_and_padding(self):
        size = trees.SIZE
        self.assertEqual(len(self.atlas), 18+size*size*4)
        self.assertEqual(struct.unpack_from("<HHBB", self.atlas, 12), (size, size, 32, 0x28))
        self.assertEqual(set(self.atlas[21::4]), set(range(0, 256, 17)))
        self.assertEqual(len(self.scene["atlasSlots"]), 9)
        for slot, tex in enumerate(self.scene["atlasSlots"]):
            left, top = trees.origin(slot)
            for x, y in ((-1, -3), (0, 0), (35, 122), (100, 99), (255, 255), (256, 260)):
                offset = 18+4*((top+y)*size+left+x)
                r, g, b, a = self.source.sample(tex, x/TILE, y/TILE)
                self.assertEqual(self.atlas[offset:offset+4], bytes((b, g, r, a)))
