"""Verify reference lookups and optionally compare the local base campaign."""
import struct
import unittest

from creature_research import GAME, cow_body, cow_learning, help_index, model_index


class CreatureResearch(unittest.TestCase):
    def test_unknown_body_layout_rejected(self):
        with self.assertRaisesRegex(ValueError, "SHA-256"):
            cow_body(bytes(900))
        with self.assertRaisesRegex(ValueError, "SHA-256"):
            cow_learning(bytes(900))

    @unittest.skipUnless((GAME / "Scripts/info.dat").is_file(), "Local reference unavailable")
    def test_cow_learning_uses_balance_and_base_spells(self):
        raw = (GAME / "Scripts/info.dat").read_bytes()
        report = cow_learning(raw)
        self.assertEqual(report["multiplierOffset"], 64352)
        self.assertEqual(struct.pack("<f", report["multiplier"]), struct.pack("<f", 2.2))
        for name, record, base, threshold, casts in (("Food", 451388, 12, 26.400001525878906, 9),
                                                     ("Heal", 451004, 15, 33., 11)):
            spell = report["spells"][name]
            self.assertEqual((spell["record"], spell["base"], spell["minStage"]), (record, base, 8))
            self.assertEqual(spell["threshold"], threshold)
            self.assertEqual(spell["estimatedShowsOnLearningLeash"], casts)
        for index, action in (("1", 246), ("3", 48), ("42", 101)):
            row = report["mimic"][index]
            self.assertTrue(row["requiresLearningLeash"])
            self.assertEqual((row["noticeAction"], row["firstAction"]), (242, action))

    @unittest.skipUnless((GAME / "Scripts/info.dat").is_file(), "Local reference unavailable")
    def test_first_island_cow_body(self):
        raw = (GAME / "Scripts/info.dat").read_bytes()
        report = cow_body(raw)
        self.assertEqual(report["record"], 49776)
        expected = dict(initialSize=.22, initialEnergy=1., ageSeconds=3600, growthMinutes=200.,
                        lowEnergy=.2, exhaustionPerTurn=.00004, energyPerTurn=.0001162,
                        restPerTurn=.0025, walkFactor=.6, runFactor=.8, digest=1200.,
                        hungerThreshold=.4, tiredThreshold=.4)
        self.assertEqual(expected.keys(), report["values"].keys())
        for key, reference in expected.items():
            spec = "<I" if key == "ageSeconds" else "<f"
            offset = report["offsets"][key]
            self.assertEqual(raw[offset:offset+4], struct.pack(spec, reference), key)
            self.assertEqual(struct.pack(spec, report["values"][key]), struct.pack(spec, reference), key)

    def test_help_lines_without_dialogue(self):
        lines = ['ADD_TEXT(1, X, "HELP_TEXT_CREATURE_TEST_01", "private text")',
                 'ADD_TEXT(1, X, "HELP_TEXT_OTHER", "HELP_TEXT_CREATURE_TEST_02")']
        self.assertEqual(help_index(lines + lines), {"CREATURE_TEST_01": [1, 3]})

    def test_unrelated_source(self):
        with self.assertRaises(ValueError):
            help_index(["missing"])

    def test_variants_and_missing_candidates(self):
        files = {"Data/CTR/Example.cbn": dict(mesh="X_Base", spec=1, binary=2, spec_found=True)}
        for mesh in ("X_Base", "X_Base_Thin", "X_Evil2", "X_Strong"):
            files[f"Data/CreatureMesh/{mesh}.L3D"] = {"l3d0": True}
        files["Data/CreatureMesh/X_Fat.L3D"] = {"l3d0": False}
        model, = model_index(files)
        self.assertTrue(model["base"].endswith("X_Base.L3D"))
        for key in ("thin", "evil", "strong"):
            self.assertIsNotNone(model["variants"][key])
        self.assertIsNone(model["variants"]["fat"])
        self.assertIsNone(model["variants"]["weak"])
        files["Data/CreatureMesh/X_Evil.L3D"] = {"l3d0": True}
        with self.assertRaisesRegex(ValueError, "Ambiguous"):
            model_index(files)
