#!/usr/bin/env python3
"""Minimal local server for Devil Approaches full-screen 3D beta viewer.

Serves:
  /               -> tools/beta_viewer/index.html
  /masters/...    -> M:\\DevilApproaches_Masters\\...
"""
from __future__ import annotations

import functools
import http.server
import mimetypes
import os
import sys
from pathlib import Path

VIEWER_DIR = Path(__file__).resolve().parent
MASTERS_ROOT = Path(os.environ.get("DEVIL_MASTERS_ROOT", r"M:\DevilApproaches_Masters"))
PORT = int(sys.argv[1]) if len(sys.argv) > 1 else 8787

mimetypes.add_type("model/gltf-binary", ".glb")
mimetypes.add_type("image/png", ".png")
mimetypes.add_type("application/json", ".json")


class Handler(http.server.SimpleHTTPRequestHandler):
    def translate_path(self, path: str) -> str:
        clean = path.split("?", 1)[0].split("#", 1)[0]
        if clean.startswith("/masters/"):
            rel = clean[len("/masters/"):].lstrip("/")
            candidate = (MASTERS_ROOT / rel).resolve()
            if str(candidate).startswith(str(MASTERS_ROOT.resolve())):
                return str(candidate)
        return super().translate_path(path)

    def log_message(self, format: str, *args) -> None:
        pass


def main() -> int:
    handler = functools.partial(Handler, directory=str(VIEWER_DIR))
    with http.server.ThreadingHTTPServer(("127.0.0.1", PORT), handler) as httpd:
        print(f"Devil Approaches 3D Beta Viewer serving at http://127.0.0.1:{PORT}/ (masters: {MASTERS_ROOT})", flush=True)
        httpd.serve_forever()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
