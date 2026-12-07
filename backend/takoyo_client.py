"""Opt-in client for Takoyo Engine's loopback Local API."""

import json
import os
from pathlib import Path
from urllib.error import HTTPError, URLError
from urllib.parse import urlsplit
from urllib.request import (
    HTTPRedirectHandler,
    ProxyHandler,
    Request,
    build_opener,
)


class _NoRedirectHandler(HTTPRedirectHandler):
    def redirect_request(self, request, file_pointer, code, message, headers, new_url):
        raise HTTPError(request.full_url, code, "Takoyo redirects are disabled", headers, file_pointer)


class TakoyoClient:
    """Call the Takoyo Local API without sending credentials off-device."""

    def __init__(self, base_url=None, token=None, timeout=4):
        self.base_url = (base_url or os.environ.get(
            "HEALTHTRACKER_TAKOYO_URL", "http://127.0.0.1:8765"
        )).rstrip("/")
        self.token = token or os.environ.get("HEALTHTRACKER_TAKOYO_TOKEN") or self._config_token()
        self.timeout = timeout
        parsed = urlsplit(self.base_url)
        if (parsed.scheme != "http" or parsed.hostname not in ("127.0.0.1", "localhost", "::1")
                or parsed.username or parsed.password or parsed.query or parsed.fragment):
            raise ValueError("Takoyo API URL must use HTTP on this device's loopback interface")

    @staticmethod
    def _config_token():
        config_path = Path(os.environ.get(
            "TAKOYO_CONFIG_PATH", Path.home() / ".takoyo" / "config.json"
        ))
        try:
            config = json.loads(config_path.read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError):
            return None

        accepted = {"localapitoken", "takoyoapitoken"}

        def find_token(value, parent_key=""):
            if isinstance(value, dict):
                for key, child in value.items():
                    normalized = key.replace("-", "").replace("_", "").lower()
                    if normalized in accepted or (
                        normalized == "token" and "local" in parent_key and "api" in parent_key
                    ):
                        if isinstance(child, str) and child.strip():
                            return child.strip()
                    if isinstance(child, (dict, list)):
                        result = find_token(child, normalized)
                        if result:
                            return result
            elif isinstance(value, list):
                for child in value:
                    result = find_token(child, parent_key)
                    if result:
                        return result
            return None

        return find_token(config)

    def _request(self, path, payload=None):
        if not self.token:
            raise RuntimeError(
                "Takoyo Local API token is not configured. Set HEALTHTRACKER_TAKOYO_TOKEN "
                "or add the local API token in Takoyo settings."
            )
        headers = {
            "Authorization": "Bearer " + self.token,
            "Accept": "application/json",
        }
        data = None
        if payload is not None:
            headers["Content-Type"] = "application/json"
            data = json.dumps(payload).encode("utf-8")
        request = Request(self.base_url + path, data=data, headers=headers)
        try:
            opener = build_opener(ProxyHandler({}), _NoRedirectHandler())
            with opener.open(request, timeout=self.timeout) as response:
                body = response.read(256 * 1024 + 1)
                if len(body) > 256 * 1024:
                    raise RuntimeError("Takoyo Local API response exceeded the size limit")
                return json.loads(body.decode("utf-8"))
        except HTTPError as error:
            if error.code in (401, 403):
                raise RuntimeError(
                    "Takoyo Local API rejected its token. Check Takoyo Settings."
                ) from error
            raise RuntimeError(
                "Takoyo Local API returned HTTP %s" % error.code
            ) from error
        except URLError as error:
            raise RuntimeError(
                "Takoyo Local API is not reachable. Start Takoyo and enable its Local API."
            ) from error
        except (UnicodeDecodeError, json.JSONDecodeError) as error:
            raise RuntimeError("Takoyo Local API returned an invalid response") from error

    def health(self):
        result = self._request("/health")
        return isinstance(result, dict) and result.get("status", "ok") == "ok"

    def recommend(self, message):
        if not self.health():
            raise RuntimeError("Takoyo Local API health check failed")
        result = self._request("/chat", {"message": message, "provider": "local"})
        if isinstance(result, str):
            text = result
        elif isinstance(result, dict):
            text = result.get("response") or result.get("reply") or result.get("content") or result.get("text")
            if not text and isinstance(result.get("message"), str):
                text = result["message"]
            if not text and isinstance(result.get("choices"), list) and result["choices"]:
                choice = result["choices"][0]
                if isinstance(choice, dict):
                    message_data = choice.get("message", {})
                    text = message_data.get("content") if isinstance(message_data, dict) else None
        else:
            text = None
        if not isinstance(text, str) or not text.strip():
            raise RuntimeError("Takoyo Local API returned no recommendation text")
        return text.strip()[:12000]
