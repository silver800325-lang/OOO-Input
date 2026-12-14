# SPDX-License-Identifier: MIT
import json
from pathlib import Path
import tempfile
import unittest

from tools.check_translation import audit
from tools.layout import pack, wrap


class TranslationTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.src = Path(temp.name) / "source"
        self.dst = Path(temp.name) / "translated"
        self.src.mkdir()
        self.dst.mkdir()
        self.doc = dict(schema_version=1, event_id="demo", event_title="Demo",
                        block_count=1, rows=[
                            dict(id="a", speaker_jp="客", text_jp="こんにちは。", voice_id="001"),
                            dict(id="b", speaker_jp="", text_jp="雨。", source_encoding_issue=True)
                        ])
        self.write(self.src)
        self.doc["rows"][0].update(speaker_cn="客人", text_cn="你好。", translation_status="reviewed")
        self.doc["rows"][1].update(text_cn="下雨了。", translation_status="reviewed", review_note="OK")

    def write(self, folder):
        (folder / "event.json").write_text(json.dumps(self.doc), encoding="utf-8")

    def result(self):
        self.write(self.dst)
        return audit(self.src, self.dst)

    def test_valid(self):
        result = self.result()
        self.assertTrue(result["ok"])
        self.assertEqual(result["reviewed"], 2)

    def test_content_and_metadata(self):
        a, b = self.doc["rows"]
        a.update(speaker_cn="", text_cn=" ", voice_id="002", translation_status="draft")
        b["review_note"] = None
        result = self.result()
        self.assertEqual(set(result["issues"]), {"speaker_missing", "translation_missing",
                         "changed.voice_id", "not_reviewed", "review_note_missing"})
        self.assertNotIn(a["text_jp"], str(result))

    def test_order_and_duplicates(self):
        self.doc["rows"].reverse()
        self.assertIn("row_order_or_set_changed", self.result()["issues"])
        self.doc["rows"][0]["id"] = "a"
        self.assertIn("duplicate_return_id", self.result()["issues"])

    def test_missing_or_invalid_file(self):
        self.assertIn("missing_file", audit(self.src, self.dst)["issues"])
        (self.dst / "event.json").write_text("{", encoding="utf-8")
        self.assertIn("invalid_return", audit(self.src, self.dst)["issues"])
        self.assertFalse(audit(self.src / "missing", self.dst)["ok"])


class LayoutTest(unittest.TestCase):
    def test_pause(self):
        self.assertEqual(wrap("下雨了，去\r\n  拿伞吧。", len, 6, 2), "下雨了，\r\n去拿伞吧。")

    def test_terms_and_overflow(self):
        self.assertEqual(wrap("到星光站了", len, 4, 2, ["星光站"], "|"), "到星光站|了")
        with self.assertRaises(ValueError):
            wrap("到星光站了", len, 2, 3, ["星光站"])
        with self.assertRaises(ValueError):
            wrap("哈哈哈", len, 2, 2, ["哈哈"])

    def test_metrics(self):
        self.assertEqual(wrap("a中b", {"a": 1, "中": 2, "b": 1}.__getitem__, 3, 2),
                         "a中\r\nb")
        with self.assertRaises(ValueError):
            wrap("a", lambda _: float("nan"))

    def test_one_pixel_gap(self):
        glyphs = {str(i): (i % 4 + 1, i % 3 + 1) for i in range(27)}
        result = pack(glyphs, 24, 24)
        self.assertEqual(result, pack(dict(reversed(list(glyphs.items()))), 24, 24))
        occupied = set()
        for key, (w, h) in glyphs.items():
            x, y = result[key]
            self.assertTrue(0 <= x < 24 - w and 0 <= y < 24 - h)
            pixels = {(u, v) for u in range(x, x+w+1) for v in range(y, y+h+1)}
            self.assertTrue(occupied.isdisjoint(pixels))
            occupied.update(pixels)

    def test_packing_failure(self):
        with self.assertRaises(ValueError):
            pack({"a": (3, 3), "b": (1, 1)}, 4, 4)
        self.assertEqual(pack({}, 4, 4), {})
