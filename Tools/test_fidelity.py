"""Regression cases for independent script matching."""
from pathlib import Path
import tempfile
import unittest

from fidelity import placements


class PlacementAudit(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.script = Path(folder.name) / "sample.txt"
        self.script.write_text('CREATE_NEW_TREE(0,"1.25,2",3,0,0,1,0)\n')
        self.props = dict(instances=[], trees=[[1.25, 2, 0, 1]], treeTypes=[3])

    def test_species_and_coordinates(self):
        self.assertFalse(placements(self.script, self.props)["missing"])
        self.props["treeTypes"][0] = 4
        report = placements(self.script, self.props)
        self.assertEqual(report["missing"]["CREATE_NEW_TREE"], 1)
        self.assertEqual(report["unmatched_output"], 1)

    def test_duplicate_consumed_once(self):
        self.props["trees"] *= 2
        self.props["treeTypes"] *= 2
        self.assertEqual(placements(self.script, self.props)["unmatched_output"], 1)

    def test_reject_incomplete_types(self):
        self.props["treeTypes"].clear()
        with self.assertRaises(ValueError):
            placements(self.script, self.props)
