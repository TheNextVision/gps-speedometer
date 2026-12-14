"""Lokale Vorschau der ESP8266-Webseite mit simulierten GPS-Daten."""

import argparse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import re
from urllib.parse import urlsplit


ROOT = Path(__file__).resolve().parents[1]


def render_page():
    source = (ROOT / "include" / "html_code.h").read_text(encoding="utf-8-sig")
    match = re.search(r'R"=====\((.*?)\)====="', source, re.DOTALL)
    if match is None:
        raise ValueError("HTML-Raw-String in html_code.h nicht gefunden.")
    return match.group(1).replace(
        "<head>",
        '<head>\n<meta charset="utf-8">\n<script src="/preview.js"></script>',
        1,
    ).encode("utf-8")


class PreviewHandler(BaseHTTPRequestHandler):
    def do_GET(self):
        path = urlsplit(self.path).path
        if path in ("/", "/startseite"):
            try:
                content = render_page()
            except (OSError, ValueError) as error:
                self.send_error(500, str(error))
                return
            content_type = "text/html; charset=utf-8"
        elif path in ("/apple-touch-icon.png", "/apple-touch-icon-precomposed.png", "/favicon.png"):
            content = (ROOT / "assets" / "icons" / "apple-touch-icon.png").read_bytes()
            content_type = "image/png"
        elif path == "/settings.js":
            content = b"window.rcDefaultLanguage=localStorage.getItem('gps-device-language')==='en'?'en':'de';"
            content_type = "application/javascript"
        elif path == "/preview.js":
            content = (ROOT / "tools" / "preview.js").read_bytes()
            content_type = "text/javascript; charset=utf-8"
        else:
            self.send_error(404)
            return
        self.send_response(200)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(content)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(content)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=8000)
    args = parser.parse_args()
    server = ThreadingHTTPServer(("127.0.0.1", args.port), PreviewHandler)
    print(f"GPS-Vorschau: http://127.0.0.1:{args.port}/startseite", flush=True)
    print("Beenden mit Strg+C. Änderungen in html_code.h: Seite neu laden.", flush=True)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()
