"""Loopback-only HTTP service with a distinct CIC Lab UI."""
import argparse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
import secrets
from urllib.parse import urlsplit
import webbrowser
import zipfile

from .backend import IDEmuBackend
from .lab import Lab, redact
from .review import MAX_ARCHIVE

WEB = Path(__file__).with_name("web")

def make_handler(lab, token, port):
    origin = f"http://127.0.0.1:{port}"
    host = f"127.0.0.1:{port}"
    class Handler(BaseHTTPRequestHandler):
        def log_message(self, fmt, *args):
            pass

        def _send(self, status, data, content_type="application/json; charset=utf-8", filename=None):
            self.send_response(status)
            self.send_header("Content-Type", content_type)
            self.send_header("Content-Length", str(len(data)))
            self.send_header("Cache-Control", "no-store")
            self.send_header("X-Content-Type-Options", "nosniff")
            self.send_header("Content-Security-Policy",
                             "default-src 'self'; img-src 'self' blob:; style-src 'self'; script-src 'self'; frame-ancestors 'none'; base-uri 'none'")
            if filename:
                self.send_header("Content-Disposition", f'attachment; filename="{filename}"')
            self.end_headers()
            self.wfile.write(data)

        def _json(self, status, obj):
            self._send(status, json.dumps(obj, ensure_ascii=False).encode("utf-8"))

        def _valid_host(self):
            if self.headers.get("Host") != host:
                self._json(403, {"error": "Loopback host required"})
                return False
            return True

        def do_GET(self):
            if not self._valid_host():
                return
            path = urlsplit(self.path).path
            if path == "/":
                payload = (WEB / "index.html").read_text(encoding="utf-8").replace("__LAB_TOKEN__", token)
                self._send(200, payload.encode(), "text/html; charset=utf-8")
            elif path in ("/app.css", "/app.js"):
                mime = "text/css" if path.endswith(".css") else "application/javascript"
                self._send(200, (WEB / path[1:]).read_bytes(), mime)
            elif path == "/api/status":
                self._json(200, lab.status())
            elif path == "/api/logs":
                self._json(200, lab.logs())
            elif path == "/api/screen":
                payload = lab.screen()
                if payload:
                    self._send(200, payload, "image/png")
                else:
                    self._send(404, b"")
            else:
                self._json(404, {"error": "Not found"})

        def _body(self, limit):
            if self.headers.get("Transfer-Encoding"):
                raise ValueError("Chunked requests are not supported")
            try:
                size = int(self.headers.get("Content-Length", "0"))
            except ValueError:
                raise ValueError("Invalid request length")
            if not 0 <= size <= limit:
                raise ValueError("Request too large")
            data = self.rfile.read(size)
            if len(data) != size:
                raise ValueError("Incomplete request")
            return data

        def do_POST(self):
            if not self._valid_host():
                return
            if (self.headers.get("Origin") != origin or
                    not secrets.compare_digest(self.headers.get("X-CIC-Lab-Token", ""), token)):
                self._json(403, {"error": "Local session token required"})
                return
            path = urlsplit(self.path).path
            try:
                if path == "/api/review":
                    self._json(200, lab.stage(self._body(MAX_ARCHIVE)))
                    return
                body = json.loads(self._body(16384) or b"{}")
                if not isinstance(body, dict):
                    raise ValueError("Expected object")
                if path == "/api/prepare":
                    lab.prepare(body.get("folder"))
                elif path == "/api/start":
                    lab.start()
                elif path == "/api/stop":
                    lab.stop()
                elif path == "/api/control":
                    lab.control(body.get("action"), body.get("value"))
                elif path == "/api/report":
                    name, report = lab.report(body.get("description", ""))
                    self._send(200, report, "application/zip", name)
                    return
                else:
                    self._json(404, {"error": "Not found"})
                    return
                self._json(200, {"ok": True})
            except (ValueError, OSError, zipfile.BadZipFile, KeyError, RuntimeError, TypeError) as exc:
                self._json(400, {"error": redact(exc)[:700]})

    return Handler

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--engine", type=Path, required=True)
    parser.add_argument("--work", type=Path, required=True)
    parser.add_argument("--port", type=int, default=8767)
    parser.add_argument("--no-browser", action="store_true")
    parser.add_argument("--headless", action="store_true", help="file-only virtual guest, no controller sockets")
    args = parser.parse_args()
    if not 1024 <= args.port <= 65535:
        parser.error("port outside 1024..65535")
    lab = Lab(IDEmuBackend(args.engine, args.work, headless=args.headless), args.work)
    server = ThreadingHTTPServer(("127.0.0.1", args.port),
                                make_handler(lab, secrets.token_urlsafe(32), args.port))
    url = f"http://127.0.0.1:{args.port}/"
    print("CIC Lab:", url, flush=True)
    try:
        if not args.no_browser:
            webbrowser.open(url)
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        try: lab.stop()
        except ValueError: pass
        server.server_close()

if __name__ == "__main__":
    main()
