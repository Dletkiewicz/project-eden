"""Synthetic tests for the optional locale-specific voice cache."""
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
try:
    from .role_voice import prepare_voice
except ImportError:
    from role_voice import prepare_voice


class RoleVoiceTests(unittest.TestCase):
    def test_missing_install(self):
        with tempfile.TemporaryDirectory() as path:
            root = Path(path)
            self.assertEqual(prepare_voice(root / "Audio", root), ([], None))

    def test_other_locale(self):
        with tempfile.TemporaryDirectory() as path:
            root = Path(path)
            (root / "country.txt").write_text("EN", encoding="ascii")
            self.assertEqual(prepare_voice(root / "Audio", root), ([], None))

    def test_polish_without_decoder(self):
        with tempfile.TemporaryDirectory() as path:
            root = Path(path)
            (root / "country.txt").write_text("PL\nhelp.hlp", encoding="ascii")
            bank = root / "Audio/Dialogue/Guidance.sad"
            bank.parent.mkdir(parents=True)
            bank.write_bytes(b"synthetic")
            with patch("shutil.which", return_value=None):
                self.assertEqual(prepare_voice(root / "Audio", root), ([], None))
