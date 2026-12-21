#!/usr/bin/env python3
"""Run the web level editor on localhost and expose read-only level examples."""
import argparse
import json
import threading
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlsplit

HERE = Path(__file__).resolve().parent
LEVELS = HERE.parent.parent / "levels"
ASSETS = {
    "/": ("index.html", "text/html"),
    "/index.html": ("index.html", "text/html"),
    "/style.css": ("style.css", "text/css"),
    "/model.js": ("model.js", "text/javascript"),
    "/engine-level.js": ("engine-level.js", "text/javascript"),
    "/app.js": ("app.js", "text/javascript"),
}

class Editor(BaseHTTPRequestHandler):
    def do_GET(self):
        path = urlsplit(self.path).path
        if path == "/engine-levels.js":
            data = []
            for item in sorted(LEVELS.glob("*.json")):
                try:
                    if item.is_symlink() or item.stat().st_size > 1024 * 1024:
                        continue
                    d = json.loads(item.read_text(encoding="utf-8-sig"))
                    if isinstance(d, dict) and d.get("version") == 1 and isinstance(d.get("map"), dict):
                        data.append((item.name, d))
                except (OSError, ValueError):
                    continue
            body = ("const LOCAL_LEVELS=" + json.dumps(data, ensure_ascii=True) + ";").encode()
            mime = "text/javascript"
        elif path in ASSETS:
            name, mime = ASSETS[path]
            body = (HERE / name).read_bytes()
        else:
            self.send_error(404)
            return
        self.send_response(200)
        self.send_header("Content-Type", mime + "; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("Content-Security-Policy", "default-src 'self'; style-src 'self' 'unsafe-inline'; img-src 'self' data:; object-src 'none'; base-uri 'none'; frame-ancestors 'none'")
        self.end_headers()
        self.wfile.write(body)

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=8765)
    parser.add_argument("--no-open", action="store_true")
    args = parser.parse_args()
    with ThreadingHTTPServer(("127.0.0.1", args.port), Editor) as server:
        url = f"http://127.0.0.1:{server.server_port}/"
        print(f"Редактор: {url}", flush=True)
        if not args.no_open:
            threading.Thread(target=webbrowser.open, args=(url,), daemon=True).start()
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass
