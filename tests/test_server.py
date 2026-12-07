import os, tempfile, unittest, json, importlib.util, hashlib
from pathlib import Path
from unittest.mock import patch

TMP = tempfile.TemporaryDirectory()
os.environ["DATA_DIR"] = TMP.name
spec = importlib.util.spec_from_file_location(
    "app", Path(__file__).resolve().parents[1] / "server/app.py"
)
app = importlib.util.module_from_spec(spec)
spec.loader.exec_module(app)
SAMPLE = json.loads(
    (
        Path(__file__).resolve().parents[1] / "web/data/messes-2026-12-06.json"
    ).read_text()
)


class ServerTests(unittest.TestCase):
    def test_calendar_and_actual_readings(self):
        with patch.object(app, "retrieve", return_value=SAMPLE) as fetch:
            d = app.liturgy("2026-12-06")
            rs = app.readings(d)
            self.assertEqual(d["data"]["informations"]["annee"], "B")
            self.assertEqual(rs[0]["reference"], "Is 40, 1-5.9-11")
            self.assertIn("Consolez", rs[0]["text"])
            self.assertNotIn("<p>", rs[0]["text"])
            app.liturgy("2026-12-06")
            self.assertEqual(fetch.call_count, 1)

    def test_no_fabricated_readings_when_source_fails(self):
        with patch.object(app, "retrieve", side_effect=OSError("offline")):
            with self.assertRaisesRegex(
                RuntimeError, "No readings have been substituted"
            ):
                app.liturgy("2099-01-13")

    def test_invalid_inputs(self):
        for d in ["../../../secret", "1960-01-01", "2026-02-30"]:
            with self.assertRaises(ValueError):
                app.validate_date(d)
        with self.assertRaises(ValueError):
            app.liturgy("2026-12-06", "bogus")
        with self.assertRaises(ValueError):
            app.readings({"data": SAMPLE}, -1)

    def test_separate_analysis_then_synthesis_with_provenance(self):
        rs = app.readings({"data": SAMPLE})
        j = {
            "id": "test-sequential",
            "date": "2026-12-06",
            "context": SAMPLE["informations"],
            "readings": rs,
            "steps": [],
            "completed": 0,
            "total": len(rs) + 1,
            "status": "ready",
            "reflection": None,
            "error": None,
            "pending": True,
        }
        app.JOBS[j["id"]] = j
        prompts = []

        def fake(prompt):
            prompts.append(prompt)
            return {
                "text": "Test model output",
                "model": "fixture-model-v1",
                "createdAt": "test",
                "promptSha256": hashlib.sha256(prompt.encode()).hexdigest(),
                "prompt": prompt,
            }

        with patch.object(app, "model", side_effect=fake):
            app.work(j["id"], 0)
            self.assertEqual(j["completed"], 1)
            self.assertIsNone(j["reflection"])
            self.assertIn(rs[0]["reference"], prompts[0])
            self.assertNotIn(rs[-1]["reference"], prompts[0])
            for i in range(1, len(rs) + 1):
                app.work(j["id"], i)
        self.assertEqual(j["status"], "complete")
        self.assertEqual(j["reflection"], "Test model output")
        self.assertEqual(len(prompts), len(rs) + 1)
        self.assertIn("preparatoryNotes", prompts[-1])
        self.assertTrue(Path(TMP.name, "homily-test-sequential.json").exists())

    def test_model_failure_never_becomes_generated_text(self):
        j = {
            "id": "failure",
            "context": {},
            "readings": [{"text": "a"}],
            "steps": [],
            "completed": 0,
            "total": 2,
            "pending": True,
        }
        app.JOBS["failure"] = j
        with patch.object(app, "model", side_effect=RuntimeError("Unavailable")):
            app.work("failure", 0)
        self.assertEqual(j["status"], "unavailable")
        self.assertEqual(j["completed"], 0)
        self.assertEqual(j["steps"], [])


if __name__ == "__main__":
    unittest.main()
