#!/usr/bin/env python3
"""One-shot Quickddit OAuth handoff for a trusted private Wi-Fi network."""
import argparse
import hashlib
import ipaddress
import re
import socket
import ssl
import subprocess
import tempfile
import time
import webbrowser
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlsplit

PORT = 38471
PREFIX = "https://www.reddit.com/api/v1/authorize?"
NETWORKS = [ipaddress.ip_network(n) for n in ("10.0.0.0/8", "172.16.0.0/12", "192.168.0.0/16")]


def private(addr):
    return any(ipaddress.IPv4Address(addr) in network for network in NETWORKS)


def local_ip():
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as route:
        route.connect(("192.0.2.1", 9))  # Route lookup only, no datagram
        return route.getsockname()[0]


def validate(link):
    if not link.startswith(PREFIX) or not link.isascii() or any(ord(c) <= 32 for c in link) or "#" in link:
        raise ValueError("Invalid authorization request")
    fields = parse_qs(link[len(PREFIX):], strict_parsing=True, keep_blank_values=True)
    if fields.pop("scope", None) not in (["read"], ["read identity"]):
        raise ValueError("Unexpected Reddit permissions")
    expected = {"response_type": ["code"], "duration": ["permanent"]}
    if any(fields.pop(k, None) != v for k, v in expected.items()):
        raise ValueError("Only read-only authorization is supported")
    if set(fields) != {"state", "client_id", "redirect_uri"} or any(len(v) != 1 for v in fields.values()):
        raise ValueError("Invalid authorization fields")
    state, client, redirect = (fields[k][0] for k in ("state", "client_id", "redirect_uri"))
    if not re.fullmatch("[0-9a-f]{32}", state) or not re.fullmatch("[A-Za-z0-9_-]{5,128}", client):
        raise ValueError("Invalid authorization fields")
    if not re.fullmatch(r"http://(?:127[.]0[.]0[.]1|localhost):[1-9][0-9]{3,4}(?:/[A-Za-z0-9._~/-]*)?", redirect):
        raise ValueError("Expected a loopback callback")
    url = urlsplit(redirect)
    if url.port < 1024 or any(p in (".", "..") for p in url.path.split("/")):
        raise ValueError("Invalid callback")
    return url, state


class Callback(BaseHTTPRequestHandler):
    def setup(self):
        self.request.settimeout(4)
        super().setup()

    def log_message(self, *args):
        pass  # Never record codes, states or request targets

    def do_GET(self):
        url, state = self.server.expected
        path, _, query = self.path.partition("?")
        fields = parse_qs(query, keep_blank_values=True)
        if (self.headers.get("Host") != url.netloc or path != (url.path or "/")
                or fields.get("state") != [state] or "#" in query or not query.isascii()
                or len(query) > 7000 or any(ord(c) < 33 for c in query)
                or not ("error" in fields or len(fields.get("code", [])) == 1)):
            self.send_error(400, "Unexpected callback")
            return
        self.server.result = url.geturl() + "?" + query
        self.send_response(200)
        self.send_header("Content-Type", "text/plain")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Referrer-Policy", "no-referrer")
        self.end_headers()
        self.wfile.write(b"Return to Quickddit on the N9 to check sign-in. You can close this tab.")


def authorize(link, open_browser=webbrowser.open, duration=540):
    url, state = validate(link)
    with HTTPServer(("127.0.0.1", url.port), Callback) as server:
        server.expected = url, state
        server.result = None
        server.timeout = 1
        end = time.monotonic() + duration
        if not open_browser(link):
            raise RuntimeError("Could not open the default browser.")
        while not server.result and time.monotonic() < end:
            server.handle_request()
        if not server.result:
            raise TimeoutError("No callback")
        return server.result


def context():
    ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    ctx.minimum_version = ssl.TLSVersion.TLSv1_2
    with tempfile.TemporaryDirectory() as folder:
        key, cert = (Path(folder) / name for name in ("key.pem", "cert.pem"))
        subprocess.run(["openssl", "req", "-x509", "-newkey", "rsa:2048", "-nodes",
                        "-days", "1", "-subj", "/CN=Quickddit", "-keyout", str(key),
                        "-out", str(cert)], check=True, stderr=subprocess.DEVNULL)
        ctx.load_cert_chain(cert, key)
        fingerprint = hashlib.sha256(ssl.PEM_cert_to_DER_cert(cert.read_text())).hexdigest()[:20].upper()
    return ctx, " ".join(fingerprint[i:i+4] for i in range(0, 20, 4))


def serve(address):
    if not private(address):
        raise ValueError("Use --bind with your private Wi-Fi IPv4 address.")
    ctx, code = context()
    with socket.socket() as listener:
        listener.bind((address, PORT))
        listener.listen(1)
        listener.settimeout(300)
        print("In Quickddit choose Wi-Fi sign-in and enter", address, flush=True)
        raw, (peer, _) = listener.accept()
    with raw:
        if not private(peer):
            return
        raw.settimeout(20)
        with ctx.wrap_socket(raw, server_side=True) as phone:
            phone.settimeout(120)
            print("Phone at", peer, "   Pairing code", code, flush=True)
            if input("Check both screens. If the codes match, type yes here and confirm on the N9: ").strip().lower() != "yes":
                return
            with phone.makefile("rb") as channel:
                line = channel.readline(8192)
                if not line.endswith(b"\n"):
                    raise ValueError("No request")
                result = authorize(line[:-1].decode("ascii"))
                phone.sendall(result.encode("ascii") + b"\n")
                print("Callback sent. Check Quickddit.", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bind", help="Computer's private Wi-Fi IPv4 address")
    args = parser.parse_args()
    try:
        serve(args.bind or local_ip())
    except FileNotFoundError:
        raise SystemExit("Install the OpenSSL command line tool and retry.")
    except (ValueError, OSError, subprocess.CalledProcessError, RuntimeError, EOFError):
        raise SystemExit("Sign-in stopped. Check Wi-Fi, ports, browser and pairing, then retry.")
