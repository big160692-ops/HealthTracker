"""Loopback-only HTTP API for the HealthTracker desktop application."""

import json
import hmac
import os
import re
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse

from backend.health_data import HealthData
from backend.takoyo_client import TakoyoClient


class HealthHTTPServer(ThreadingHTTPServer):
    def __init__(
        self, address, handler=BaseHTTPRequestHandler, store=None, shutdown_token=None
    ):
        self.store = store or HealthData()
        self.shutdown_token = shutdown_token
        super().__init__(address, handler)


class HealthRequestHandler(BaseHTTPRequestHandler):
    server_version = "HealthTracker/1.0"

    def do_GET(self):
        parsed = urlparse(self.path)
        path = parsed.path
        if path == "/api/health":
            self._send_json(200, {"status": "ok"})
        elif path == "/api/auth/status":
            self._send_json(200, self.server.store.auth_status())
        elif path == "/api/dashboard":
            self._send_json(200, self.server.store.dashboard())
        elif path == "/api/report":
            from urllib.parse import parse_qs
            query = parse_qs(parsed.query)
            period = query.get("period", ["week"])[0]
            day = query.get("date", [None])[0]
            start = query.get("start", [None])[0]
            end = query.get("end", [None])[0]
            self._send_store_result(
                lambda: self.server.store.report(period, day, start, end)
            )
        elif path == "/api/calendar":
            from urllib.parse import parse_qs
            month = parse_qs(parsed.query).get("month", [None])[0]
            self._send_store_result(lambda: self.server.store.calendar(month))
        elif path in ("/api/history.csv", "/api/archive.csv"):
            from urllib.parse import parse_qs
            query = parse_qs(parsed.query)
            before = query.get("before", [None])[0]
            if path == "/api/archive.csv" and before is None:
                self._send_json(400, {"error": "archive export requires a before date"})
                return
            self._send_store_result(lambda: self.server.store.export_history_csv(
                query=query.get("q", [""])[0],
                before=before if path == "/api/archive.csv" else None,
                start=query.get("start", [None])[0],
                end=query.get("end", [None])[0],
            ))
        elif path in ("/api/history", "/api/archive"):
            from urllib.parse import parse_qs
            query = parse_qs(parsed.query)
            before = query.get("before", [None])[0]
            if path == "/api/archive" and before is None:
                self._send_json(400, {"error": "archive browsing requires a before date"})
                return
            self._send_store_result(lambda: self.server.store.history(
                query=query.get("q", [""])[0],
                before=before if path == "/api/archive" else None,
                start=query.get("start", [None])[0],
                end=query.get("end", [None])[0],
                limit=int(query.get("limit", ["100"])[0]),
                offset=int(query.get("offset", ["0"])[0]),
            ))
        elif path == "/api/backup":
            self._send_json(200, self.server.store.export_backup())
        else:
            self._send_json(404, {"error": "Not found"})

    def do_POST(self):
        path = urlparse(self.path).path
        if path == "/api/shutdown":
            supplied_token = self.headers.get("X-HealthTracker-Shutdown", "")
            if not self.server.shutdown_token or not hmac.compare_digest(
                self.server.shutdown_token, supplied_token
            ):
                self._send_json(403, {"error": "Forbidden"})
                return
            self._send_json(202, {"status": "stopping"})
            self.server.shutdown()
            return

        appointment_match = re.fullmatch(
            r"/api/appointments/([a-f0-9-]{36})(/delete)?", path
        )
        if appointment_match:
            appointment_id, delete_suffix = appointment_match.groups()
            if delete_suffix:
                self._send_store_result(
                    lambda: self.server.store.delete_appointment(appointment_id)
                )
            else:
                self._send_store_result(
                    lambda: self.server.store.update_appointment(
                        appointment_id, self._read_json()
                    )
                )
            return

        if path == "/api/auth/register":
            self._send_auth_result(
                lambda: self.server.store.register_account(self._read_json()), 201)
            return

        if path == "/api/auth/login":
            self._send_auth_result(
                lambda: self.server.store.login_account(self._read_json()), 200)
            return

        if path == "/api/auth/update":
            self._send_auth_result(
                lambda: self.server.store.update_account(self._read_json()), 200)
            return

        if path == "/api/backup/restore":
            self._send_store_result(
                lambda: self.server.store.restore_backup(
                    self._read_json(max_bytes=10 * 1024 * 1024)
                )
            )
            return

        if path == "/api/data/delete":
            self._send_store_result(
                lambda: self.server.store.delete_all_data(
                    self._read_json().get("confirm")
                )
            )
            return

        task_match = re.fullmatch(r"/api/tasks/([a-z0-9-]+)/toggle", path)
        if task_match:
            dashboard = self.server.store.toggle_task(task_match.group(1))
            if dashboard is None:
                self._send_json(404, {"error": "Task not found"})
            else:
                self._send_json(200, dashboard)
            return

        if path == "/api/hydration":
            self._send_store_result(
                lambda: self.server.store.add_water(self._read_json().get("amount_ml"))
            )
            return

        record_match = re.fullmatch(r"/api/records/([a-z_]+)", path)
        if record_match:
            kind = record_match.group(1)
            self._send_store_result(
                lambda: self.server.store.add_record(kind, self._read_json())
            )
            return

        if path == "/api/goals":
            self._send_store_result(
                lambda: self.server.store.update_goals(self._read_json())
            )
            return

        if path == "/api/profile":
            self._send_store_result(
                lambda: self.server.store.update_profile(self._read_json())
            )
            return

        if path == "/api/reminders":
            self._send_store_result(
                lambda: self.server.store.update_reminder(self._read_json())
            )
            return

        if path == "/api/theme":
            self._send_store_result(
                lambda: self.server.store.set_theme(self._read_json().get("theme"))
            )
            return

        if path == "/api/recommendations":
            self._send_store_result(self._wellness_recommendations)
            return

        self._send_json(404, {"error": "Not found"})

    def _wellness_recommendations(self):
        body = self._read_json()
        if not isinstance(body, dict) or body.get("consent") is not True:
            raise ValueError("Explicit opt-in is required before requesting local AI ideas")
        dashboard = self.server.store.dashboard()
        exercise_minutes = sum(
            item["duration_min"] for item in dashboard["exercise_records"]
            if item["date"] == dashboard["today"]
        )
        message = (
            "Give three concise, general wellness ideas for today. This is not medical advice; "
            "do not diagnose, predict illness, recommend medication changes, or set clinical targets. "
            "Use only these self-reported daily totals: "
            "steps %s of goal %s; water %s mL of goal %s mL; sleep %.1f hours of goal %.1f; "
            "exercise %s minutes; meals logged %s. If anything is missing, say so plainly."
        ) % (
            dashboard["steps"]["today"], dashboard["goals"]["steps"],
            dashboard["hydration"]["intake_ml"], dashboard["goals"]["hydration_ml"],
            dashboard["sleep"]["today_hours"], dashboard["goals"]["sleep_hours"],
            exercise_minutes, len([
                item for item in dashboard["meal_records"]
                if item["date"] == dashboard["today"]
            ]),
        )
        return {"recommendation": TakoyoClient().recommend(message)}

    def _send_auth_result(self, operation, success_status):
        try:
            result = operation()
        except ValueError as error:
            message = str(error)
            if "already exists" in message:
                status = 409
            elif "Invalid username or password" in message or "incorrect" in message:
                status = 401
            elif "No login account" in message:
                status = 404
            else:
                status = 400
            self._send_json(status, {"error": message})
            return
        self._send_json(success_status, result)

    def _send_store_result(self, operation):
        try:
            result = operation()
        except ValueError as error:
            status = 404 if str(error).startswith("Unknown ") else 400
            self._send_json(status, {"error": str(error)})
            return
        except (json.JSONDecodeError, UnicodeDecodeError, AttributeError) as error:
            self._send_json(400, {"error": str(error) or "Invalid request body"})
            return
        except RuntimeError as error:
            self._send_json(502, {"error": str(error)})
            return
        if isinstance(result, bytes):
            self._send_csv(200, result)
        else:
            self._send_json(200, result)

    def _read_json(self, max_bytes=65536):
        try:
            length = int(self.headers.get("Content-Length", "0"))
        except ValueError as error:
            raise ValueError("Invalid content length") from error
        if length < 1 or length > max_bytes:
            raise ValueError("Request body must be between 1 and %s bytes" % max_bytes)
        try:
            return json.loads(self.rfile.read(length))
        except (json.JSONDecodeError, UnicodeDecodeError) as error:
            raise ValueError("Request body must be valid JSON") from error

    def _send_json(self, status, payload):
        encoded = json.dumps(payload).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(encoded)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(encoded)

    def _send_csv(self, status, payload):
        self.send_response(status)
        self.send_header("Content-Type", "text/csv; charset=utf-8")
        self.send_header("Content-Length", str(len(payload)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(payload)

    def log_message(self, _format, *_args):
        return


def main():
    port = int(os.environ.get("HEALTH_TRACKER_PORT", "8765"))
    shutdown_token = os.environ.get("HEALTH_TRACKER_SHUTDOWN_TOKEN")
    server = HealthHTTPServer(
        ("127.0.0.1", port),
        HealthRequestHandler,
        shutdown_token=shutdown_token,
    )
    print("HealthTracker API listening on http://127.0.0.1:%s" % port, flush=True)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()


if __name__ == "__main__":
    main()
