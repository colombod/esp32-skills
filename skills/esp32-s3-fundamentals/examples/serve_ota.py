"""Serve one ESP-IDF app binary over HTTPS for a development update."""

import argparse
from functools import partial
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
import shutil
import ssl


class ImageHandler(BaseHTTPRequestHandler):
    def __init__(self, *args, image, **kwargs):
        self.image = image
        super().__init__(*args, **kwargs)

    def send_image(self, include_body):
        if self.path != "/candidate.bin":
            self.send_error(404)
            return
        with self.image.open("rb") as source:
            self.send_response(200)
            self.send_header("Content-Type", "application/octet-stream")
            self.send_header("Content-Length", str(self.image.stat().st_size))
            self.end_headers()
            if include_body:
                shutil.copyfileobj(source, self.wfile)
                self.server.image_sent = True

    def do_HEAD(self):
        self.send_image(False)

    def do_GET(self):
        self.send_image(True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path)
    parser.add_argument("--cert", type=Path, required=True)
    parser.add_argument("--key", type=Path, required=True)
    parser.add_argument("--bind", required=True, help="IPv4 address reachable by the board")
    parser.add_argument("--port", type=int, default=8070)
    args = parser.parse_args()
    if not args.image.is_file() or args.image.stat().st_size == 0:
        parser.error("expected a nonempty application binary")

    tls = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    tls.load_cert_chain(args.cert, args.key)
    with HTTPServer((args.bind, args.port), partial(ImageHandler, image=args.image)) as server:
        server.socket = tls.wrap_socket(server.socket, server_side=True)
        server.image_sent = False
        print(f"Serving one download at https://{args.bind}:{args.port}/candidate.bin", flush=True)
        while not server.image_sent:
            server.handle_request()


if __name__ == "__main__":
    main()
