#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
# SPDX-License-Identifier: GPL-3.0-or-later
"""
Rauchtest fuer die Web-Version: startet build/wasm in einem Headless-Chromium,
wartet bis die Uhr gezeichnet ist und prueft, dass weisse (leuchtende)
Buchstaben sichtbar sind und keine Fehler in der Browser-Konsole stehen.

    pip install playwright pillow && playwright install --with-deps chromium
    python3 packaging/smoke-test-wasm.py build/wasm build/wasm-screenshot.png
"""
import functools
import http.server
import io
import sys
import threading
import time

from PIL import Image
from playwright.sync_api import sync_playwright

WEB_DIR, SCREENSHOT = sys.argv[1], sys.argv[2]
TIMEOUT_S = 90
MIN_WHITE_PIXELS = 500     # ein paar leuchtende Buchstaben


class Handler(http.server.SimpleHTTPRequestHandler):
    extensions_map = {**http.server.SimpleHTTPRequestHandler.extensions_map,
                      ".wasm": "application/wasm", ".js": "text/javascript"}

    def log_message(self, *args):
        pass


def white_pixels(png: bytes) -> int:
    img = Image.open(io.BytesIO(png)).convert("RGB")
    return sum(1 for r, g, b in img.getdata() if r > 230 and g > 230 and b > 230)


def main() -> int:
    server = http.server.ThreadingHTTPServer(
        ("127.0.0.1", 0), functools.partial(Handler, directory=WEB_DIR))
    threading.Thread(target=server.serve_forever, daemon=True).start()
    url = f"http://127.0.0.1:{server.server_port}/index.html"

    errors = []
    with sync_playwright() as p:
        browser = p.chromium.launch()
        page = browser.new_page(viewport={"width": 900, "height": 800})
        page.on("console", lambda m: errors.append(m.text) if m.type == "error" else None)
        page.on("pageerror", lambda e: errors.append(str(e)))
        page.goto(url)

        start, white, png = time.time(), 0, b""
        while time.time() - start < TIMEOUT_S:
            time.sleep(2)
            png = page.screenshot()
            white = white_pixels(png)
            if white >= MIN_WHITE_PIXELS:
                break

        time.sleep(1)
        png = page.screenshot()
        white = white_pixels(png)
        open(SCREENSHOT, "wb").write(png)
        browser.close()
    server.shutdown()

    print(f"Startzeit: {time.time() - start:.1f} s, weisse Pixel: {white}")
    for e in errors:
        print(f"Konsolenfehler: {e}")

    if white < MIN_WHITE_PIXELS:
        print("FEHLER: keine leuchtenden Buchstaben sichtbar")
        return 1
    if errors:
        print("FEHLER: Fehler in der Browser-Konsole")
        return 1
    print("OK: Web-Version startet und zeigt die Uhrzeit")
    return 0


if __name__ == "__main__":
    sys.exit(main())
