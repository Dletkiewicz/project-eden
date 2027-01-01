"""Verify the raw effect planes and visible frames without exporting assets."""
import struct
import unittest
import zlib
from io import BytesIO
from zipfile import ZipFile

if __package__:
    from . import props, temple_fx
else:
    import props
    import temple_fx


class EffectPageTests(unittest.TestCase):
    def read_page(self, rgb, alpha):
        with ZipFile(BytesIO(), "w") as z:
            z.writestr("test.raw", rgb)
            if alpha is not None:
                z.writestr("testa.raw", alpha)
            return temple_fx._page(z, "test.raw", 2)

    def test_parameters_are_scoped_by_emitter(self):
        text = (b"BEGINCLASS Emitter One\r\nPROPERTY Speed FLOAT 0.3\r\nENDCLASS\r\n"
                b"BEGINCLASS Emitter Two\r\nPROPERTY Speed FLOAT 0.9\r\nENDCLASS\r\n")
        with ZipFile(BytesIO(), "w") as z:
            z.writestr("Data/Spells/ZSpellFiles/SF_Test_txt.zzz",
                       struct.pack("<I", len(text)) + zlib.compress(text))
            propset = temple_fx._properties(z, "Test")
            self.assertEqual(propset, {("One", "Speed"): "0.3", ("Two", "Speed"): "0.9"})

    def test_broken_effect_streams_are_rejected(self):
        raw = struct.pack("<I", 8) + zlib.compress(b"12345678")
        for bad in (raw[:-1], raw + b"x", struct.pack("<I", 7) + raw[4:],
                    struct.pack("<I", 65537) + raw[4:], b"12345"):
            with self.subTest(size=len(bad)), ZipFile(BytesIO(), "w") as z:
                z.writestr("Data/Spells/ZSpellFiles/SF_Test_txt.zzz", bad)
                with self.assertRaises(ValueError):
                    temple_fx._properties(z, "Test")

    def test_row_order_and_straight_alpha(self):
        side, rgba = self.read_page(bytes(range(12)), bytes([255, 0, 64, 128]))
        self.assertEqual(side, 2)
        self.assertEqual(rgba, bytes([0, 1, 2, 255, 3, 4, 5, 0, 6, 7, 8, 64, 9, 10, 11, 128]))

    def test_invalid_or_missing_planes_are_rejected(self):
        for rgb, alpha in [(11, 4), (13, 4), (12, 3), (12, 5)]:
            with self.subTest(rgb=rgb, alpha=alpha), self.assertRaises(ValueError):
                self.read_page(bytes(rgb), bytes(alpha))
        with self.assertRaises(KeyError):
            self.read_page(bytes(12), None)


@unittest.skipUnless((props.PROJECT / "Data.zip").is_file(), "no supplied model bundle")
class LocalEffectTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with ZipFile(props.PROJECT / "Data.zip") as z:
            cls.pages = temple_fx.pages(z)

    def test_native_sizes_and_alpha(self):
        self.assertEqual(set(self.pages), {"sprites", "mana", "ground", "beam", "volume", "ring"})
        for name, (side, rgba) in self.pages.items():
            with self.subTest(name=name):
                self.assertEqual(side, {"ground": 144, "ring": 64}.get(name, 256))
                self.assertEqual(len(rgba), side * side * 4)
                if name == "ground":
                    self.assertEqual(set(rgba[3::4]), {255})
                else:
                    self.assertEqual(min(rgba[3::4]), 0)
                    self.assertGreater(max(rgba[3::4]), 0)

    def test_band_is_white_with_a_hollow_alpha_mask(self):
        side, rgba = self.pages["ring"]
        for channel in range(3):
            self.assertEqual(set(rgba[channel::4]), {255})
        alpha = rgba[3::4]
        self.assertEqual(alpha[(side // 2) * side + side // 2], 0)
        self.assertGreater(max(alpha[side // 2::side]), 0)

    def test_effect_frames_are_visible_in_additive_mode(self):
        # The ground animation has a dark tail. Test the active part only.
        for name, width, height, frames in [
            ("beam", 64, 256, [1]),
            ("mana", 32, 32, range(40, 48)),
            ("sprites", 32, 32, range(48, 56)),
            ("sprites", 32, 32, range(57, 64)),
            ("ground", 24, 24, range(16)),
        ]:
            side, rgba = self.pages[name]
            for frame in frames:
                with self.subTest(name=name, frame=frame):
                    y, x = divmod(frame, side // width)
                    starts = (4 * (r * side + x * width) for r in range(y * height, (y + 1) * height))
                    light = [max(rgba[i:i + 3]) * rgba[i + 3]
                             for start in starts for i in range(start, start + width * 4, 4)]
                    self.assertGreater(max(light), min(light))


if __name__ == "__main__":
    unittest.main()
