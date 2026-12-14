
import json
import re
import subprocess
from pathlib import Path
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

HOST = "127.0.0.1"
PORT = 8765
QNX_HOST = "root@192.168.56.101"
LOG_PATH = "/tmp/medguard_audit.log"
SSH_KEY = Path.home() / ".ssh" / "id_ed25519"

ROOT = Path(__file__).resolve().parent
FRONTEND = ROOT / "frontend" / "index.html"


def get_audit_data():
    command = [
        "ssh",
        "-m", "hmac-sha2-256",
        "-o", "MACs=hmac-sha2-256",
        "-i", str(SSH_KEY),
        "-o", "BatchMode=yes",
        "-o", "ConnectTimeout=5",
        QNX_HOST,
        f"cat {LOG_PATH}"
    ]

    result = subprocess.run(
        command,
        capture_output=True,
        text=True,
        timeout=15
    )

    if result.returncode != 0:
        raise RuntimeError(result.stderr.strip() or "SSH connection failed")

    events = []

    for line in result.stdout.splitlines():
        match = re.search(
            r"Sequence=(\d+)\s*\|\s*Command=(.*?)\s*\|\s*"
            r"Value=(.*?)\s*\|\s*Result=(\S+)",
            line
        )

        if match:
            events.append({
                "sequence": int(match.group(1)),
                "command": match.group(2).strip(),
                "value": match.group(3).strip(),
                "result": match.group(4).strip()
            })

    summary = re.search(
        r"SUMMARY\s*\|\s*Total=(\d+)\s*\|\s*"
        r"Approved=(\d+)\s*\|\s*Blocked=(\d+)",
        result.stdout
    )

    if not summary:
        raise RuntimeError("No complete session summary found")

    total, approved, blocked = map(int, summary.groups())

    return {
        "connected": True,
        "source": "QNX audit log via SSH",
        "total": total,
        "approved": approved,
        "blocked": blocked,
        "blocked_percentage": round(blocked / total * 100, 2) if total else 0,
        "events": events[-10:]
    }


class Handler(BaseHTTPRequestHandler):

    def send_data(self, status, content, content_type):
        body = content.encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        if self.path == "/":
            if not FRONTEND.is_file():
                return self.send_data(404, "Frontend not found", "text/plain")

            return self.send_data(
                200,
                FRONTEND.read_text(encoding="utf-8"),
                "text/html; charset=utf-8"
            )

        if self.path == "/api/status":
            try:
                data = get_audit_data()
                return self.send_data(
                    200, json.dumps(data), "application/json"
                )
            except Exception as error:
                return self.send_data(
                    503,
                    json.dumps({"connected": False, "error": str(error)}),
                    "application/json"
                )

        self.send_data(404, "Not found", "text/plain")

    def log_message(self, format, *args):
        print("[SERVER]", format % args)


if __name__ == "__main__":
    print("MEDGUARD dashboard server")
    print("Open http://127.0.0.1:8765")
    print("Connected to QNX through SSH key authentication.")
    ThreadingHTTPServer((HOST, PORT), Handler).serve_forever()
