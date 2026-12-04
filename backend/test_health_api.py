"""Focused tests for sample data, dashboard operations, and the HTTP API."""

import json
import threading
import unittest
from urllib.error import HTTPError
from urllib.request import Request, urlopen

from backend.health_api import HealthHTTPServer, HealthRequestHandler
from backend.health_data import HealthData


class HealthDataTests(unittest.TestCase):
    def setUp(self):
        self.data = HealthData()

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


class HealthAPITests(unittest.TestCase):
    def setUp(self):
        self.server = HealthHTTPServer(
            ("127.0.0.1", 0),
            HealthRequestHandler,
            store=HealthData(),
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
        self.assertEqual(dashboard["heart_rate"]["bpm"], 121)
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
