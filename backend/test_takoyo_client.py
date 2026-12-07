"""Tests for safe opt-in use of the Takoyo loopback API."""

import json
import os
import tempfile
import unittest
from unittest.mock import patch

from backend.takoyo_client import TakoyoClient


class MockResponse:
    def __init__(self, value):
        self._data = json.dumps(value).encode("utf-8")

    def __enter__(self):
        return self

    def __exit__(self, *_args):
        return False

    def read(self, _limit):
        return self._data


class TakoyoClientTests(unittest.TestCase):
    def test_refuses_non_loopback_url(self):
        with self.assertRaises(ValueError):
            TakoyoClient("https://example.com", token="not-a-real-token")

    def test_requires_token_without_making_request(self):
        with tempfile.TemporaryDirectory() as directory:
            config = os.path.join(directory, "config.json")
            with patch.dict(os.environ, {
                "HEALTHTRACKER_TAKOYO_TOKEN": "",
                "TAKOYO_CONFIG_PATH": config,
            }):
                client = TakoyoClient()
                with patch("backend.takoyo_client.build_opener") as request:
                    with self.assertRaisesRegex(RuntimeError, "token is not configured"):
                        client.recommend("private metrics")
                    request.assert_not_called()

    def test_reads_local_api_token_from_config_without_exposing_it(self):
        with tempfile.TemporaryDirectory() as directory:
            config = os.path.join(directory, "config.json")
            with open(config, "w", encoding="utf-8") as output:
                json.dump({"local_api": {"token": "test-token"}}, output)
            with patch.dict(os.environ, {
                "HEALTHTRACKER_TAKOYO_TOKEN": "",
                "TAKOYO_CONFIG_PATH": config,
            }):
                self.assertEqual(TakoyoClient().token, "test-token")

    def test_calls_health_and_local_chat_with_bearer_auth(self):
        calls = []

        def fake_urlopen(request, timeout):
            calls.append((request, timeout))
            if request.full_url.endswith("/health"):
                return MockResponse({"status": "ok"})
            return MockResponse({"response": "Take a short walk and keep your routine gentle."})

        client = TakoyoClient("http://127.0.0.1:8765", token="test-token")
        opener = type("MockOpener", (), {"open": staticmethod(fake_urlopen)})()
        with patch("backend.takoyo_client.build_opener", return_value=opener):
            result = client.recommend("steps 5000; water 1000 mL")

        self.assertIn("short walk", result)
        self.assertEqual(len(calls), 2)
        self.assertEqual(calls[0][0].full_url, "http://127.0.0.1:8765/health")
        self.assertEqual(calls[0][0].get_header("Authorization"), "Bearer test-token")
        self.assertEqual(calls[1][0].full_url, "http://127.0.0.1:8765/chat")
        self.assertEqual(calls[1][0].get_header("Authorization"), "Bearer test-token")
        payload = json.loads(calls[1][0].data.decode("utf-8"))
        self.assertEqual(payload["provider"], "local")
        self.assertEqual(payload["message"], "steps 5000; water 1000 mL")


if __name__ == "__main__":
    unittest.main()
