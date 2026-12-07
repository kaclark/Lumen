import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location(
    "english", Path(__file__).resolve().parents[1] / "server/english.py"
)
english = importlib.util.module_from_spec(spec)
spec.loader.exec_module(english)


class EnglishTests(unittest.TestCase):
    def test_lectionary_reference_and_psalm_numbering(self):
        self.assertEqual(english.reference("Is 40, 1-5.9-11"), "Isaiah 40:1-5,9-11")
        self.assertEqual(
            english.reference("Ps 84 (85), 9ab.10, 11-12, 13-14"),
            "Psalms 85:9,10,11-12,13-14",
        )
        self.assertEqual(english.reference("2 Co 5, 1-4"), "2 Corinthians 5:1-4")
        for ref in ["Is 1, 2 ou 5", "Is 1, 2 ; 3, 4", "unknown 1, 2"]:
            with self.assertRaises(ValueError):
                english.reference(ref)

    def test_psalm_preserves_vulgate_heading_numbers(self):
        urls = []

        def retrieve(url):
            urls.append(url)
            return {
                "translation_id": "dra",
                "verses": [{"chapter": 84, "verse": i} for i in range(9, 15)],
                "text": "I will hear what the Lord God will speak in me.",
            }

        result = english.translate(
            [{"type": "psaume", "ref": "84 (85), 9ab.10, 11-12, 13-14"}], retrieve
        )
        self.assertEqual(result[0]["reference"], "Psalms 84:9,10,11-12,13-14")
        self.assertTrue(urls[0].endswith("translation=dra"))
        self.assertIn("Douay-Rheims", result[0]["translation"])

    def test_translation_identity_and_unavailable_text(self):
        rows = [{"type": "evangile", "ref": "Jn 3, 16"}]
        result = english.translate(
            rows,
            lambda url: {
                "translation_id": "web",
                "verses": [{"chapter": 3, "verse": 16}],
                "text": "For God so loved the world.",
            },
        )
        self.assertEqual(result[0]["reference"], "John 3:16")
        self.assertIn("translation=web", result[0]["source"])
        self.assertIn("not the approved", result[0]["note"])
        result = english.translate(
            rows,
            lambda url: {
                "translation_id": "kjv",
                "verses": [{}],
                "text": "wrong version",
            },
        )
        self.assertNotIn("text", result[0])
        self.assertIn("error", result[0])
        result = english.translate(
            rows,
            lambda url: {
                "translation_id": "web",
                "verses": [{"chapter": 4, "verse": 16}],
                "text": "wrong chapter",
            },
        )
        self.assertNotIn("text", result[0])
