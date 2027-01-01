"""Tests for the local playback manifest. All WAVE data here is synthetic."""
import tempfile
import unittest
import zipfile
from pathlib import Path
import zlib

if __package__:
    from .audio_events import events, archive_miracles, GAME_SFX, SPELLS, SPELL_DIALOGUE
    from .test_eden_audio import wave, bank, row
else:
    from audio_events import events, archive_miracles, GAME_SFX, SPELLS, SPELL_DIALOGUE
    from test_eden_audio import wave, bank, row


class AudioEventsTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        self.raw = wave(bytes(64))
        self.bank = self.root / "sample.sad"
        self.bank.write_bytes(b"test" + self.raw)
        self.record = dict(id=3, name="Test_1", rate=22050, channels=1, codec="pcm",
                           length=len(self.raw), offset=4)
        self.index = dict(banks=[dict(path=self.bank.name, bytes=4+len(self.raw), samples=[self.record])])
        self.bind = [("RockS", self.bank.name, 3, 3, "Test_", "test")]

    def read(self):
        return events(self.index, self.root, self.bind)

    def archive(self, heal=b"S_Heal", food_voice=b"HELP_TEXT_ANNOUNCER_VOICE_FOOD_01",
                gesture=b"G_SpellGestureRecognise", cancel=b"G_ShakeHand_01"):
        package = self.root / "input.zip"
        size = len(self.raw)
        with zipfile.ZipFile(package, "w") as bundle:
            for name, entries in [(SPELLS, {17: heal, 18: b"S_SprinkleFood"}),
                                  (GAME_SFX, {34: b"G_SpellPowerUpBand", 35: gesture, 36: b"G_SpellCastFailure",
                                              41: b"G_ClickOnSpell_01", 118: cancel, 134: b"G_WorshipDrain_01"}),
                                  (SPELL_DIALOGUE, {4: food_voice, 6: b"HELP_TEXT_ANNOUNCER_VOICE_HEAL_01"})]:
                rows = [bytes(640)] * (1 + max(entries))
                for i, (number, stem) in enumerate(entries.items()):
                    rows[number] = row(number, i * size, size, name=stem)
                bundle.writestr(name, bank(self.raw * len(entries), *rows))
        return package

    def test_archive_miracles_and_local_conflict(self):
        source = self.archive()
        targets = [self.root / "editor", self.root / "game"]
        groups = archive_miracles(source, targets)
        self.assertEqual([(g["event"], g["clips"][0]["id"]) for g in groups],
                         [("MiracleHeal", 17), ("MiracleFood", 18), ("MiracleSelect", 41), ("MiracleFail", 36),
                          ("MiracleCharge", 134), ("MiracleReady", 34), ("MiracleGesture", 35), ("MiracleCancel", 118),
                          ("MiracleFoodVoice", 4), ("MiracleHealVoice", 6)])
        self.assertEqual([g["bank"] for g in groups[-2:]], [SPELL_DIALOGUE, SPELL_DIALOGUE])
        self.assertEqual(archive_miracles(source, targets), groups)
        conflict = targets[1] / SPELLS
        conflict.write_bytes(b"keep")
        with self.assertRaises(ValueError):
            archive_miracles(source, targets)
        self.assertEqual(conflict.read_bytes(), b"keep")

    def test_heal_variant_does_not_match(self):
        with self.assertRaises(ValueError):
            archive_miracles(self.archive(b"S_HealChakra"), [self.root])
        self.assertFalse((self.root / SPELLS).exists())

    def test_gesture_confirmation_cannot_use_hand_motion(self):
        source = self.archive(gesture=b"G_HandGesture_02")
        with self.assertRaisesRegex(ValueError, "MiracleGesture"):
            archive_miracles(source, [self.root])
        self.assertFalse((self.root / GAME_SFX).exists())

    def test_dismissal_is_distinct_from_menu_and_failed_cast(self):
        for sample in (b"G_MenuButton", b"G_SpellCastFailure"):
            with self.subTest(sample=sample):
                source = self.archive(cancel=sample)
                with self.assertRaisesRegex(ValueError, "MiracleCancel"):
                    archive_miracles(source, [self.root])
                self.assertFalse((self.root / GAME_SFX).exists())

    def test_wrong_announcer_line_rejects_bundle_before_writing(self):
        source = self.archive(food_voice=b"HELP_TEXT_ANNOUNCER_VOICE_HEAL_01")
        with self.assertRaisesRegex(ValueError, "MiracleFoodVoice"):
            archive_miracles(source, [self.root])
        for path in (SPELLS, GAME_SFX, SPELL_DIALOGUE):
            self.assertFalse((self.root / path).exists())

    def test_only_metadata(self):
        groups, audit, missing = self.read()
        self.assertEqual(groups[0]["clips"], [dict(id=3, offset=4, length=len(self.raw), crc=zlib.crc32(self.raw))])
        self.assertFalse(missing)
        self.assertEqual(audit[0]["ids"], [3])

    def test_different_case_keys_and_missing_row(self):
        self.bind.append(("Rocks", self.bank.name, 2, 3, "Test_", "test"))
        groups, _, missing = self.read()
        self.assertEqual([g["event"] for g in groups], ["RockS", "Rocks"])
        self.assertEqual(missing, ["Rocks/2"])
        self.assertEqual(groups[-1]["clips"][0]["id"], 3)

    def test_reject_out_of_bounds(self):
        self.record["offset"] = 5
        with self.assertRaises(ValueError):
            self.read()

    def test_no_guessing_from_row_number(self):
        for field, value in [("name", "Other"), ("channels", 3), ("rate", 0), ("codec", "other")]:
            with self.subTest(field=field):
                old = self.record[field]
                self.record[field] = value
                self.assertEqual(self.read(), ([], [], ["RockS/3"]))
                self.record[field] = old

    def test_missing_or_changed_bank(self):
        self.bank.write_bytes(b"new")
        self.assertEqual(self.read(), ([], [], ["RockS"]))
        self.bank.unlink()
        self.assertEqual(self.read(), ([], [], ["RockS"]))
