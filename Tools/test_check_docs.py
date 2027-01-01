"""Use a small standalone repository so edits in progress do not block import tests."""
from pathlib import Path
import tempfile
import unittest

from check_docs import RELEASE_DOCS, check


class DocumentationChecks(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        (self.root / "Config").mkdir()
        (self.root / "Config/DefaultGame.ini").write_text("ProjectVersion=1.2.3\n", encoding="utf-8")
        for doc in RELEASE_DOCS:
            (self.root / doc).write_text("# Eden\n## 1.2.3\n## 1.2.2\n", encoding="utf-8")
        (self.root / "Docs").mkdir()
        self.page = self.root / "Docs/Index.md"

    def test_links_relative_to_page_and_polish_fragments(self):
        self.page.write_text(
            "## Gesty dłoni\n[gest](#gesty-dłoni) [stan](../PROJECT_STATE.md#123)\n"
            "[web](https://example.org) `[example](missing)`\n```md\n[x](missing)\n```\n",
            encoding="utf-8")
        self.assertEqual(list(check(self.root)), [])

    def test_broken_target_and_fragment_report_lines(self):
        self.page.write_text("[x](../missing.cpp)\n[y](../README.md#old)\n", encoding="utf-8")
        first, second = check(self.root)
        self.assertIn("Index.md:1: ../missing.cpp missing", first)
        self.assertIn("Index.md:2: ../README.md#old unknown heading", second)

    def test_index_flags_must_match_whole_names_in_source(self):
        src = self.root / "Source/ProjectEden"
        src.mkdir(parents=True)
        (src / "Input.cpp").write_text('TEXT("EdenLearningTest")', encoding="utf-8")
        self.page.write_text("Test with `-EdenLearningTest -EdenLearning -FPS=30`", encoding="utf-8")
        self.assertEqual(list(check(self.root)), ["Docs/Index.md: -EdenLearning missing from game sources"])

    def test_mismatch_and_old_release_heading(self):
        (self.root / "README.md").write_text("# 1.2.4\n## 1.2.3\n", encoding="utf-8")
        self.assertEqual(list(check(self.root)), ["README.md: expected first release heading for 1.2.3"])
