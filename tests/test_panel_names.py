# NEXUSWAVE-NODE-RDS - every reading and control the node gives the web panel has a name in the eight languages.
# Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class PanelNames(unittest.TestCase):
    def setUp(self):
        self.app = (ROOT / "core" / "rds_link_app.hpp").read_text(encoding="utf-8")
        script = (ROOT / "firmware" / "components" / "nexuswave_platform" / "panel.js").read_text(encoding="utf-8")
        self.texts = json.loads("{" + script.split("const TEXTS = {", 1)[1].split("\n};", 1)[0] + "}")

    def test_every_reading_has_a_name(self):
        # ps_frame_1, ps_frame_2 ... share "n_ps_frame" and are built from two pieces of text.
        shown = self.app.split("bool panel_view", 1)[1].split("std::vector<PanelControl> panel_controls")[0]
        shown += self.app.split("void simulated(PanelView", 1)[1]
        names = set(re.findall(r'\{"([a-z_]+)",', shown))
        self.assertGreater(len(names), 20)
        for language, table in self.texts.items():
            self.assertEqual([n for n in sorted(names) if "n_" + n not in table], [], language)

    def test_every_control_has_a_name(self):
        listed = self.app.split("std::vector<PanelControl> panel_controls", 1)[1].split("std::string set_control")[0]
        names = set(re.findall(r'toggle\("([a-z_]+)"', listed)) | set(re.findall(r'\{"([a-z_]+)", "(?:choice|text)"', listed))
        self.assertEqual(len(names), 16)
        for language, table in self.texts.items():
            self.assertEqual([n for n in sorted(names) if "c_" + n not in table], [], language)


if __name__ == "__main__":
    unittest.main()
