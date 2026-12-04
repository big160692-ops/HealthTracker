"""Loopback-only HTTP API for the HealthTracker desktop application."""

import json
import hmac
import os
import re
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse

from backend.health_data import HealthData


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
        path = urlparse(self.path).path
        if path == "/api/health":
            self._send_json(200, {"status": "ok"})
        elif path == "/api/dashboard":
            self._send_json(200, self.server.store.dashboard())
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

        task_match = re.fullmatch(r"/api/tasks/([a-z0-9-]+)/toggle", path)
        if task_match:
            dashboard = self.server.store.toggle_task(task_match.group(1))
            if dashboard is None:
                self._send_json(404, {"error": "Task not found"})
            else:
                self._send_json(200, dashboard)
            return

        if path == "/api/hydration":
            try:
                body = self._read_json()
                dashboard = self.server.store.add_water(body.get("amount_ml"))
            except (ValueError, json.JSONDecodeError, AttributeError) as error:
                self._send_json(400, {"error": str(error)})
                return
            self._send_json(200, dashboard)
            return

        self._send_json(404, {"error": "Not found"})

    def _read_json(self):
        try:
            length = int(self.headers.get("Content-Length", "0"))
        except ValueError as error:
            raise ValueError("Invalid content length") from error
        if length < 1 or length > 4096:
            raise ValueError("Request body must be between 1 and 4096 bytes")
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
