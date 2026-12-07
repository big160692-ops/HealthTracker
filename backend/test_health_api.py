"""Focused tests for sample data, dashboard operations, and the HTTP API."""

import json
import os
import tempfile
import threading
import unittest
from urllib.error import HTTPError
from urllib.request import Request, urlopen
from unittest.mock import patch

from backend.health_api import HealthHTTPServer, HealthRequestHandler
from backend.health_data import HealthData


class HealthDataTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.data_path = self.temporary.name + "/health.json"
        self.data = HealthData(self.data_path)

    def test_dashboard_returns_independent_snapshot_and_completion(self):
        snapshot = self.data.dashboard()
        self.assertEqual(snapshot["task_completion"], 64)
        snapshot["tasks"][0]["done"] = False
        self.assertTrue(self.data.dashboard()["tasks"][0]["done"])

    def test_toggle_task_updates_completion(self):
        result = self.data.toggle_task("stretch")
        self.assertTrue(result["tasks"][3]["done"])
        self.assertEqual(result["task_completion"], 82)
        self.assertIsNone(self.data.toggle_task("not-a-task"))

    def test_add_water_validates_amount(self):
        self.assertEqual(self.data.add_water(250)["hydration"]["intake_ml"], 1850)
        for invalid in (0, 2001, True, 12.5, "250"):
            with self.subTest(amount=invalid), self.assertRaises(ValueError):
                self.data.add_water(invalid)

    def test_records_goals_bmi_score_and_persistence(self):
        self.data.update_profile({"height_cm": 175, "weight_kg": 68})
        self.data.update_goals({"steps": 8000, "hydration_ml": 1800, "sleep_hours": 7})
        self.data.add_record("exercise", {
            "name": "Cycling", "duration_min": 30, "calories": 250
        })
        self.data.add_record("weight", {"weight_kg": 67.5})
        self.data.add_record("sleep", {"sleep_hours": 8, "bedtime": "22:30", "wake_time": "06:30"})
        self.data.add_record("mood", {"mood": 4, "note": "Good day"})
        self.data.add_record("meal", {
            "meal": "Snack", "description": "Fruit", "calories": 120
        })
        self.data.update_reminder({
            "id": "water", "time": "11:15", "enabled": True
        })
        self.data.set_theme("dark")

        snapshot = self.data.dashboard()
        self.assertEqual(snapshot["bmi"]["category"], "Normal")
        self.assertEqual(snapshot["steps"]["goal"], 8000)
        self.assertEqual(snapshot["health_score"], 98)
        self.assertEqual(snapshot["theme"], "dark")
        self.assertTrue(snapshot["reminders"][0]["enabled"])
        self.assertEqual(snapshot["exercise_week"][-1]["minutes"], 55)

        reopened = HealthData(self.data_path).dashboard()
        self.assertEqual(reopened["profile"]["weight_kg"], 67.5)
        self.assertEqual(reopened["mood_records"][-1]["mood"], 4)
        self.assertEqual(reopened["bmi"], snapshot["bmi"])

    def test_invalid_records_and_goals_are_rejected(self):
        for kind, record in (
            ("exercise", {"name": "", "duration_min": 30, "calories": 0}),
            ("weight", {"weight_kg": 10}),
            ("sleep", {"sleep_hours": 30}),
            ("mood", {"mood": 6}),
            ("steps", {"count": -1}),
        ):
            with self.subTest(kind=kind), self.assertRaises(ValueError):
                self.data.add_record(kind, record)
        with self.assertRaises(ValueError):
            self.data.update_goals({"steps": 12000, "hydration_ml": 0})
        self.assertEqual(self.data.dashboard()["goals"]["steps"], 10000)
        with self.assertRaises(ValueError):
            self.data.update_profile({"height_cm": 180, "unknown": "invalid"})
        self.assertEqual(self.data.dashboard()["profile"]["height_cm"], 170)

    def test_calendar_and_report_summaries(self):
        self.data.add_record("exercise", {
            "name": "Walk", "duration_min": 20, "calories": 80
        })
        report = self.data.report("week")
        self.assertEqual(report["exercise_sessions"], 2)
        self.assertEqual(report["exercise_minutes"], 45)
        calendar = self.data.calendar()
        self.assertIn(self.data.dashboard()["today"], calendar["days"])

    def test_custom_report_contains_chart_series_and_comparison(self):
        today = self.data.dashboard()["today"]
        self.data.add_record("exercise", {
            "name": "Ride", "duration_min": 40, "calories": 200, "date": today
        })
        report = self.data.report("custom", start=today, end=today)
        self.assertEqual(report["exercise_minutes"], 65)
        self.assertEqual(report["chart"]["exercise_minutes"][today], 65)
        self.assertEqual(report["chart"]["dates"], [today])
        self.assertIn("exercise_minutes_change", report["comparison"])
        with self.assertRaisesRegex(ValueError, "require start and end"):
            self.data.report("custom")
        with self.assertRaisesRegex(ValueError, "on or after"):
            self.data.report("custom", start="2026-02-02", end="2026-02-01")

    def test_backup_restore_and_automatic_previous_snapshot(self):
        self.data.add_water(250)
        self.assertTrue(os.path.isfile(self.data_path + ".bak"))
        backup = self.data.export_backup()
        self.data.add_water(250)
        restored = self.data.restore_backup(backup)
        self.assertEqual(restored["hydration"]["intake_ml"], 1850)
        with self.assertRaisesRegex(ValueError, "not a HealthTracker"):
            self.data.restore_backup({"data": {}})
        self.assertEqual(self.data.dashboard()["hydration"]["intake_ml"], 1850)

    def test_history_search_archive_pagination_and_csv_formula_safety(self):
        self.data.add_record("journal", {
            "date": "2020-01-02", "entry": "=SUM(1,2)"
        })
        self.data.add_record("journal", {
            "date": "2020-01-03", "entry": "Private archive note"
        })
        results = self.data.history(query="archive", before="2021-01-01")
        self.assertEqual(results["total"], 1)
        self.assertEqual(results["items"][0]["kind"], "journal")
        self.assertEqual(results["items"][0]["date"], "2020-01-03")
        self.assertEqual(self.data.history(before="2020-01-03")["total"], 1)
        water = self.data.history(query="water")
        self.assertEqual(water["total"], 1)
        self.assertIn("1600 mL", water["items"][0]["summary"])

        self.data._dashboard["journal_entries"] = [
            {"date": "2020-01-02", "entry": "entry %s" % index}
            for index in range(501)
        ]
        self.data._save()
        first_page = self.data.history(before="2021-01-01", limit=500)
        second_page = self.data.history(before="2021-01-01", limit=500, offset=500)
        self.assertEqual(first_page["total"], 501)
        self.assertTrue(first_page["has_more"])
        self.assertFalse(second_page["has_more"])
        self.assertEqual(len(second_page["items"]), 1)

        self.data._dashboard["journal_entries"] = [
            {"date": "2020-01-02", "entry": "=SUM(1,2)" + ("x" * 300)}
        ]
        csv_export = self.data.export_history_csv(before="2021-01-01")
        self.assertIn(b"'=SUM(1,2)", csv_export)
        self.assertIn(("x" * 300).encode("utf-8"), csv_export)

    def test_delete_all_data_requires_confirmation_and_removes_recovery_snapshot(self):
        self.data.add_record("journal", {"entry": "private journal note"})
        self.assertTrue(os.path.isfile(self.data_path + ".bak"))
        with self.assertRaisesRegex(ValueError, "confirmation"):
            self.data.delete_all_data(False)
        cleared = self.data.delete_all_data(True)
        self.assertEqual(cleared["journal_entries"], [])
        self.assertEqual(cleared["weight_records"], [])
        self.assertIsNone(cleared["profile"]["height_cm"])
        self.assertEqual(cleared["hydration"]["intake_ml"], 0)
        self.assertFalse(os.path.exists(self.data_path + ".bak"))
        reopened = HealthData(self.data_path).dashboard()
        self.assertEqual(reopened["journal_entries"], [])
        self.assertIsNone(reopened["bmi"]["value"])

    def test_appointments_can_be_updated_and_deleted_by_id(self):
        self.data.add_record("appointment", {
            "title": "Checkup", "date": "2030-01-02", "time": "10:00"
        })
        appointment = self.data.dashboard()["appointments"][-1]
        self.assertTrue(appointment["id"])
        updated = self.data.update_appointment(appointment["id"], {
            "title": "Annual checkup", "date": "2030-01-03", "notes": "Bring list"
        })
        self.assertEqual(updated["appointments"][-1]["title"], "Annual checkup")
        self.assertEqual(updated["appointments"][-1]["date"], "2030-01-03")
        deleted = self.data.delete_appointment(appointment["id"])
        self.assertFalse(any(item["id"] == appointment["id"] for item in deleted["appointments"]))
        with self.assertRaisesRegex(ValueError, "Unknown appointment"):
            self.data.delete_appointment(appointment["id"])

    def test_daily_totals_and_tasks_roll_over(self):
        self.data._dashboard["hydration"]["intake_ml"] = 1950
        self.data._dashboard["hydration_date"] = "2000-01-01"
        self.data._dashboard["calories"]["burned"] = 900
        self.data._dashboard["calories_date"] = "2000-01-01"
        self.data._dashboard["tasks"][0]["done"] = True
        self.data._dashboard["tasks_date"] = "2000-01-01"
        snapshot = self.data.dashboard()
        self.assertEqual(snapshot["hydration"]["intake_ml"], 0)
        self.assertEqual(snapshot["calories"]["burned"], 0)
        self.assertFalse(any(task["done"] for task in snapshot["tasks"]))
        self.assertEqual(snapshot["today"], snapshot["hydration_date"])


class HealthAPITests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.server = HealthHTTPServer(
            ("127.0.0.1", 0),
            HealthRequestHandler,
            store=HealthData(self.temporary.name + "/health.json"),
            shutdown_token="test-shutdown-token",
        )
        self.thread = threading.Thread(target=self.server.serve_forever)
        self.thread.start()
        self.base_url = "http://127.0.0.1:%s" % self.server.server_port

    def tearDown(self):
        self.server.shutdown()
        self.thread.join()
        self.server.server_close()

    def test_dashboard_endpoint(self):
        with urlopen(self.base_url + "/api/dashboard") as response:
            dashboard = json.load(response)
        self.assertEqual(dashboard["heart_rate"]["bpm"], 76)
        self.assertEqual(len(dashboard["steps"]["week"]), 7)

    def test_task_and_hydration_endpoints(self):
        request = Request(
            self.base_url + "/api/tasks/stretch/toggle",
            data=b"{}",
            method="POST",
            headers={"Content-Type": "application/json"},
        )
        with urlopen(request) as response:
            self.assertEqual(json.load(response)["task_completion"], 82)

        request = Request(
            self.base_url + "/api/hydration",
            data=b'{"amount_ml":300}',
            method="POST",
            headers={"Content-Type": "application/json"},
        )
        with urlopen(request) as response:
            self.assertEqual(json.load(response)["hydration"]["intake_ml"], 1900)

    def test_invalid_hydration_is_rejected(self):
        request = Request(
            self.base_url + "/api/hydration",
            data=b'{"amount_ml":0}',
            method="POST",
            headers={"Content-Type": "application/json"},
        )
        with self.assertRaises(HTTPError) as result:
            urlopen(request)
        self.assertEqual(result.exception.code, 400)

    def test_tracker_goal_profile_calendar_and_report_endpoints(self):
        def post(path, body):
            request = Request(
                self.base_url + path,
                data=json.dumps(body).encode("utf-8"),
                method="POST",
                headers={"Content-Type": "application/json"},
            )
            with urlopen(request) as response:
                return json.load(response)

        post("/api/records/exercise", {
            "name": "Cycling", "duration_min": 35, "calories": 280
        })
        dashboard = post("/api/goals", {"steps": 8500, "sleep_hours": 7.5})
        self.assertEqual(dashboard["goals"]["steps"], 8500)
        dashboard = post("/api/profile", {"height_cm": 180, "weight_kg": 80})
        self.assertEqual(dashboard["bmi"]["category"], "Normal")
        dashboard = post("/api/reminders", {
            "id": "workout", "time": "18:30", "enabled": True
        })
        self.assertTrue(dashboard["reminders"][1]["enabled"])
        dashboard = post("/api/theme", {"theme": "dark"})
        self.assertEqual(dashboard["theme"], "dark")

        with urlopen(self.base_url + "/api/report?period=week") as response:
            report = json.load(response)
        self.assertEqual(report["exercise_minutes"], 60)
        with urlopen(self.base_url + "/api/calendar") as response:
            calendar = json.load(response)
        self.assertIn(dashboard["today"], calendar["days"])

    def test_backup_restore_and_appointment_endpoints(self):
        def post(path, body):
            request = Request(
                self.base_url + path,
                data=json.dumps(body).encode("utf-8"),
                method="POST",
                headers={"Content-Type": "application/json"},
            )
            with urlopen(request) as response:
                return json.load(response)

        with urlopen(self.base_url + "/api/backup") as response:
            backup = json.load(response)
        dashboard = post("/api/records/appointment", {
            "title": "Dental visit", "date": "2030-02-01"
        })
        appointment = dashboard["appointments"][-1]
        edited = post("/api/appointments/" + appointment["id"], {
            "title": "Dentist", "date": "2030-02-02"
        })
        self.assertEqual(edited["appointments"][-1]["title"], "Dentist")
        deletable = post("/api/records/appointment", {
            "title": "Delete me", "date": "2030-02-03"
        })["appointments"][-1]
        deleted = post(
            "/api/appointments/" + deletable["id"] + "/delete", {}
        )
        self.assertFalse(any(
            item["id"] == deletable["id"] for item in deleted["appointments"]
        ))
        restored = post("/api/backup/restore", backup)
        self.assertFalse(any(
            item["id"] == appointment["id"] for item in restored["appointments"]
        ))

    def test_backup_restore_accepts_larger_health_histories(self):
        store = self.server.store
        today = store.dashboard()["today"]
        store._dashboard["journal_entries"] = [
            {"date": today, "entry": "private note " * 400}
            for _ in range(20)
        ]
        store._save()
        backup = store.export_backup()
        body = json.dumps(backup).encode("utf-8")
        self.assertGreater(len(body), 65536)
        request = Request(
            self.base_url + "/api/backup/restore",
            data=body,
            method="POST",
            headers={"Content-Type": "application/json"},
        )
        with urlopen(request) as response:
            restored = json.load(response)
        self.assertEqual(len(restored["journal_entries"]), 20)

    def test_history_archive_csv_and_confirmed_delete_endpoints(self):
        store = self.server.store

        def post(path, body):
            request = Request(
                self.base_url + path,
                data=json.dumps(body).encode("utf-8"),
                method="POST",
                headers={"Content-Type": "application/json"},
            )
            with urlopen(request) as response:
                return json.load(response)

        store.add_record("journal", {
            "date": "2020-01-02", "entry": "=HYPERLINK(\"https://example.test\")"
        })
        with urlopen(self.base_url + "/api/history?q=HYPERLINK") as response:
            history = json.load(response)
        self.assertEqual(history["total"], 1)
        with self.assertRaises(HTTPError) as missing_cutoff:
            urlopen(self.base_url + "/api/archive")
        self.assertEqual(missing_cutoff.exception.code, 400)
        with urlopen(self.base_url + "/api/archive?before=2021-01-01") as response:
            archive = json.load(response)
        self.assertEqual(archive["total"], 1)
        with urlopen(self.base_url + "/api/history.csv") as response:
            self.assertEqual(response.headers.get_content_type(), "text/csv")
            self.assertIn(b"'=HYPERLINK", response.read())

        with self.assertRaises(HTTPError) as unconfirmed:
            post("/api/data/delete", {"confirm": False})
        self.assertEqual(unconfirmed.exception.code, 400)
        deleted = post("/api/data/delete", {"confirm": True})
        self.assertEqual(deleted["journal_entries"], [])
        self.assertFalse(os.path.exists(store._path.with_name(store._path.name + ".bak")))

    def test_takoyo_requires_explicit_consent_and_reports_missing_configuration(self):
        def post(body):
            request = Request(
                self.base_url + "/api/recommendations",
                data=json.dumps(body).encode("utf-8"),
                method="POST",
                headers={"Content-Type": "application/json"},
            )
            try:
                with urlopen(request) as response:
                    return response.status, json.load(response)
            except HTTPError as error:
                return error.code, json.load(error)

        with patch.dict(os.environ, {
            "HEALTHTRACKER_TAKOYO_TOKEN": "",
            "TAKOYO_CONFIG_PATH": self.temporary.name + "/missing-config.json",
        }):
            status, result = post({"consent": False})
            self.assertEqual(status, 400)
            self.assertIn("opt-in", result["error"])
            status, result = post({"consent": True})
            self.assertEqual(status, 502)
            self.assertIn("token is not configured", result["error"])

    def test_shutdown_requires_token_and_stops_server_when_authorized(self):
        request = Request(
            self.base_url + "/api/shutdown",
            data=b"",
            method="POST",
        )
        with self.assertRaises(HTTPError) as result:
            urlopen(request)
        self.assertEqual(result.exception.code, 403)

        request = Request(
            self.base_url + "/api/shutdown",
            data=b"",
            method="POST",
            headers={"X-HealthTracker-Shutdown": "test-shutdown-token"},
        )
        with urlopen(request) as response:
            self.assertEqual(response.status, 202)
        self.thread.join(timeout=3)
        self.assertFalse(self.thread.is_alive())


if __name__ == "__main__":
    unittest.main()
