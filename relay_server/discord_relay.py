import json
from http.server import BaseHTTPRequestHandler, HTTPServer

HOST = "0.0.0.0"
PORT = 8765

class RelayHandler(BaseHTTPRequestHandler):
    def do_POST(self):
        if self.path == "/presence":
            length = int(self.headers.get("Content-Length", 0))
            raw_data = self.rfile.read(length).decode("utf-8", errors="replace")
            try:
                payload = json.loads(raw_data)
                game = payload.get("game", "Unknown Game")
                title_id = payload.get("title_id", "")
                platform = payload.get("platform", "PS3")
                print(f"[PS3 RPC] {platform} | {game} [{title_id}]")
                self.send_response(200)
                self.send_header("Content-Type", "application/json")
                self.end_headers()
                self.wfile.write(b'{"status":"ok"}')
            except Exception as e:
                self.send_response(400)
                self.end_headers()
                self.wfile.write(str(e).encode("utf-8"))
        else:
            self.send_response(404)
            self.end_headers()

    def log_message(self, format, *args):
        return

if __name__ == "__main__":
    print(f"Starting PS3 Discord Relay on http://{HOST}:{PORT}/presence ...")
    HTTPServer((HOST, PORT), RelayHandler).serve_forever()
