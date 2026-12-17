"""Read Wallpaper Engine media on this PC for a single blog session."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import secrets
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

BLOG = "https://hckwhr.github.io"
IMAGES = {".jpg": "image/jpeg", ".jpeg": "image/jpeg", ".webp": "image/webp",
          ".gif": "image/gif", ".png": "image/png", ".avif": "image/avif"}
VIDEOS = {".mp4": "video/mp4", ".webm": "video/webm", ".m4v": "video/mp4"}
TYPES = {**IMAGES, **VIDEOS}


def libraries():
    roots = {Path(letter + ":/") / folder for letter in "CDEFGHIJKLMNOPQRSTUVWXYZ"
             for folder in ("Steam", "SteamLibrary")}
    for env in ("ProgramFiles", "ProgramFiles(x86)", "ProgramW6432"):
        if os.getenv(env):
            roots.add(Path(os.environ[env]) / "Steam")
    if os.name == "nt":
        import winreg
        for hive, path, value in [
            (winreg.HKEY_CURRENT_USER, r"Software\Valve\Steam", "SteamPath"),
            (winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\WOW6432Node\Valve\Steam", "InstallPath"),
            (winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\Valve\Steam", "InstallPath"),
        ]:
            try:
                with winreg.OpenKey(hive, path) as k:
                    roots.add(Path(winreg.QueryValueEx(k, value)[0]))
            except OSError:
                pass
    for root in list(roots):
        for folder in ("steamapps", "config"):
            try:
                data = (root / folder / "libraryfolders.vdf").read_text("utf-8-sig")
                for entry in re.findall(r'"(?:path|\d+)"\s+"([a-z]:[\\/][^"]+)"', data, re.I):
                    roots.add(Path(entry.replace("\\\\", "\\")))
            except (OSError, UnicodeError):
                continue
    return roots


def inside(folder, name, allowed):
    if not isinstance(name, str) or not name or ":" in name:
        return None
    path = Path(name)
    if path.is_absolute() or path.anchor or ".." in path.parts or path.suffix.lower() not in allowed:
        return None
    try:
        file = (folder / path).resolve(strict=True)
        if file.is_relative_to(folder) and file.is_file() and file.suffix.lower() in allowed:
            return file
    except (OSError, ValueError, RuntimeError):
        pass
    return None


def scan():
    items, media = [], {}
    for root in sorted(libraries()):
        for child in ("workshop/content/431960", "common/wallpaper_engine/projects/myprojects"):
            container = root / "steamapps" / child
            try:
                folders = list(container.iterdir())
            except OSError:
                continue
            for path in folders:
                try:
                    folder = path.resolve(strict=True)
                    if folder.parent != container.resolve() or not folder.is_dir():
                        continue
                    manifest = inside(folder, "project.json", {".json"})
                    if not manifest or manifest.stat().st_size > 1048576:
                        continue
                    data = json.loads(manifest.read_text("utf-8-sig"))
                    if not isinstance(data, dict):
                        continue
                    cover = None
                    for name in (data.get("preview"), data.get("cover"), data.get("poster"),
                                 "preview.jpg", "preview.gif", "preview.png", "preview.webp"):
                        cover = inside(folder, name, IMAGES)
                        if cover:
                            break
                    source = inside(folder, data.get("file"), TYPES)
                    if not (source or cover):
                        continue
                    key = hashlib.sha256(str(folder).casefold().encode()).hexdigest()[:24]
                    media[key] = source or cover
                    if cover:
                        media[key + "-cover"] = cover
                    items.append(dict(id=key, title=str(data.get("title") or path.name)[:180],
                                      tags=str(data.get("tags", ""))[:500], cover=bool(cover),
                                      kind=("video" if source.suffix.lower() in VIDEOS else "image")
                                      if source else "preview"))
                except (OSError, ValueError, UnicodeError, RuntimeError):
                    continue
    return items, media


class LocalMedia(BaseHTTPRequestHandler):
    # Only a temporary, unguessable URL can read a pre-indexed media file.
    def log_message(self, *args):
        pass

    def allowed(self):
        return (self.headers.get("Host") == self.server.host and
                self.headers.get("Origin") == BLOG and
                self.path.startswith(self.server.prefix))

    def end_headers(self):
        if self.allowed():
            self.send_header("Access-Control-Allow-Origin", BLOG)
            self.send_header("Access-Control-Allow-Private-Network", "true")
            self.send_header("Access-Control-Allow-Methods", "GET, OPTIONS")
            self.send_header("Access-Control-Allow-Headers", "Range")
            self.send_header("X-Content-Type-Options", "nosniff")
            self.send_header("Cache-Control", "no-store")
        super().end_headers()

    def do_OPTIONS(self):
        self.send_response(204 if self.allowed() else 403)
        self.end_headers()

    def do_GET(self):
        if not self.allowed():
            self.send_error(403)
            return
        key = self.path[len(self.server.prefix):]
        if key == "library":
            items, files = scan()
            self.server.files = files
            payload = json.dumps(items, ensure_ascii=False).encode()
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(payload)))
            self.end_headers()
            self.wfile.write(payload)
            return
        file = self.server.files.get(key)
        if not file or file.resolve() != file or not file.is_file():
            self.send_error(404)
            return
        size = file.stat().st_size
        header = self.headers.get("Range")
        start, stop = 0, size - 1
        if header:
            m = re.fullmatch(r"bytes=(\d+)-(\d*)", header)
            if not m or int(m[1]) >= size or (m[2] and int(m[2]) < int(m[1])):
                self.send_response(416)
                self.send_header("Content-Range", f"bytes */{size}")
                self.end_headers()
                return
            start = int(m[1])
            if m[2]:
                stop = min(stop, int(m[2]))
        self.send_response(206 if header else 200)
        self.send_header("Content-Type", TYPES[file.suffix.lower()])
        self.send_header("Accept-Ranges", "bytes")
        self.send_header("Content-Length", str(stop-start+1))
        if header:
            self.send_header("Content-Range", f"bytes {start}-{stop}/{size}")
        self.end_headers()
        with file.open("rb") as stream:
            stream.seek(start)
            remaining = stop - start + 1
            try:
                while remaining:
                    chunk = stream.read(min(remaining, 256 * 1024))
                    if not chunk:
                        break
                    self.wfile.write(chunk)
                    remaining -= len(chunk)
            except (ConnectionError, TimeoutError):
                pass


def start():
    server = ThreadingHTTPServer(("127.0.0.1", 0), LocalMedia)
    server.files = {}
    server.host = "127.0.0.1:" + str(server.server_port)
    server.prefix = "/" + secrets.token_hex(24) + "/"
    return server


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true")
    if parser.parse_args().check:
        items, _ = scan()
        print({k: sum(x["kind"] == k for x in items) for k in ("video", "image", "preview")})
    else:
        with start() as server:
            print("红尘客 · 本机壁纸库。请保留此窗口，关闭窗口即可断开。")
            address = BLOG + "/#wallpaper=" + str(server.server_port) + ":" + server.prefix.strip("/")
            webbrowser.open(address)
            try:
                server.serve_forever()
            except KeyboardInterrupt:
                pass
