#!/usr/bin/env python3
"""Local HTTP server for the Colonization WebAssembly & Multi-Patch-Set web app."""
import http.server
import os
import sys

PORT = int(sys.argv[1]) if len(sys.argv) > 1 else 8080
WEB_DIR = os.path.dirname(os.path.abspath(__file__))


class WasmHandler(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=WEB_DIR, **kwargs)

    extensions_map = {
        **http.server.SimpleHTTPRequestHandler.extensions_map,
        ".wasm": "application/wasm",
        ".js": "application/javascript",
        ".bps": "application/octet-stream",
    }

    def end_headers(self):
        self.send_header("Cross-Origin-Opener-Policy", "same-origin")
        self.send_header("Cross-Origin-Embedder-Policy", "require-corp")
        self.send_header("Cache-Control", "no-store")
        super().end_headers()


if __name__ == "__main__":
    os.chdir(WEB_DIR)
    with http.server.ThreadingHTTPServer(("127.0.0.1", PORT), WasmHandler) as httpd:
        print(f"Serving Colonization WebAssembly host at http://127.0.0.1:{PORT}/")
        httpd.serve_forever()
