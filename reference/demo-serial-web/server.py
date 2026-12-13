"""Backend demo kontrol pompa ESP32 lewat USB serial.

Jalankan:  python server.py --port COM6 --http 8080
API:
  GET  /api/status            -> {"connected", "pump", "on_seconds", "last_event", "log"}
  POST /api/pump {"action"}   -> action: "on" | "off" | "toggle"
Butuh: pip install pyserial
"""
import argparse
import json
import re
import threading
import time
from collections import deque
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

import serial

STATIC_DIR = Path(__file__).parent / "static"
RE_EVENT = re.compile(r"\[POMPA\] (ON|OFF) \((.+)\)")
RE_STATUS = re.compile(r"\[STATUS\] (ON|OFF)")


class PumpLink:
    """Satu koneksi serial ke ESP32: thread pembaca + polling status."""

    def __init__(self, port: str, baud: int = 115200):
        self.port, self.baud = port, baud
        self.ser = None
        self.lock = threading.Lock()
        self.state = {"connected": False, "pump": None, "last_event": None}
        self.on_since = None  # waktu (backend) pompa mulai menyala
        self.log = deque(maxlen=30)
        threading.Thread(target=self._reader, daemon=True).start()
        threading.Thread(target=self._poller, daemon=True).start()

    def _open(self):
        s = serial.Serial()
        s.port, s.baudrate, s.timeout = self.port, self.baud, 0.5
        s.dtr = False  # jangan reset ESP32 saat port dibuka
        s.rts = False
        s.open()
        self.ser = s
        self.state["connected"] = True
        self._add_log(f"Terhubung ke {self.port}")

    def _close(self, why):
        if self.ser:
            try:
                self.ser.close()
            except Exception:
                pass
        self.ser = None
        if self.state["connected"]:
            self._add_log(f"Koneksi putus: {why}")
        self.state.update(connected=False, pump=None)
        self.on_since = None

    def _add_log(self, text):
        self.log.appendleft({"t": time.strftime("%H:%M:%S"), "msg": text})

    def send(self, cmd: str) -> bool:
        with self.lock:
            if not self.ser:
                return False
            try:
                self.ser.write((cmd + "\n").encode())
                return True
            except serial.SerialException as e:
                self._close(e)
                return False

    def _reader(self):
        while True:
            if not self.ser:
                try:
                    self._open()
                    self.send("status")
                except serial.SerialException:
                    time.sleep(2)
                    continue
            try:
                raw = self.ser.readline()
            except (serial.SerialException, AttributeError, TypeError) as e:
                self._close(e)
                continue
            line = raw.decode(errors="replace").strip()
            if line:
                self._parse(line)

    def _set_pump(self, on: bool):
        if on and self.state["pump"] is not True:
            self.on_since = time.time()
        elif not on:
            self.on_since = None
        self.state["pump"] = on

    def _parse(self, line):
        if m := RE_EVENT.search(line):
            self._set_pump(m.group(1) == "ON")
            self.state["last_event"] = m.group(2)
            self._add_log(f"Pompa {m.group(1)} ({m.group(2)})")
        elif m := RE_STATUS.search(line):
            self._set_pump(m.group(1) == "ON")

    def _poller(self):
        while True:
            time.sleep(2)
            self.send("status")

    def snapshot(self):
        on_seconds = int(time.time() - self.on_since) if self.on_since else 0
        return {**self.state, "on_seconds": on_seconds, "port": self.port, "log": list(self.log)}


class Handler(SimpleHTTPRequestHandler):
    link: PumpLink = None

    def __init__(self, *a, **kw):
        super().__init__(*a, directory=str(STATIC_DIR), **kw)

    def log_message(self, *a):
        pass

    def _json(self, code, obj):
        body = json.dumps(obj).encode()
        self.send_response(code)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        if self.path == "/api/status":
            return self._json(200, self.link.snapshot())
        return super().do_GET()

    def do_POST(self):
        if self.path != "/api/pump":
            return self._json(404, {"error": "not found"})
        try:
            n = int(self.headers.get("Content-Length", 0))
            action = json.loads(self.rfile.read(n) or b"{}").get("action")
        except (ValueError, json.JSONDecodeError):
            return self._json(400, {"error": "body harus JSON"})
        if action not in ("on", "off", "toggle"):
            return self._json(400, {"error": "action harus on/off/toggle"})
        if not self.link.send(action):
            return self._json(503, {"error": "ESP32 tidak terhubung"})
        time.sleep(0.3)  # beri waktu ESP32 membalas
        self.link.send("status")
        time.sleep(0.2)
        return self._json(200, self.link.snapshot())


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", default="COM6", help="port serial ESP32")
    ap.add_argument("--http", type=int, default=8080, help="port web")
    args = ap.parse_args()
    Handler.link = PumpLink(args.port)
    srv = ThreadingHTTPServer(("127.0.0.1", args.http), Handler)
    print(f"Kontrol pompa: http://127.0.0.1:{args.http}  (ESP32 di {args.port})")
    srv.serve_forever()


if __name__ == "__main__":
    main()
