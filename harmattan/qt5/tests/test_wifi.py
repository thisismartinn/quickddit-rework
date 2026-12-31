"""Run with the desktop smoke binary and a private network interface."""
import http.client
import os
from pathlib import Path
import socket
import subprocess
import sys
import threading
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "companion"))
import wifi_login as wifi

address = wifi.local_ip()
ctx, fingerprint = wifi.context()
with socket.socket() as probe:
    probe.bind(("127.0.0.1", 0))
    port = probe.getsockname()[1]


def browser(link):
    url, state = wifi.validate(link)
    assert url.port == port
    for invalid in (link.replace("scope=read", "scope=vote"), link.replace("localhost", "example.com"),
                    link.replace("www.reddit.com", "example.com"), link + "&state=bad"):
        try:
            wifi.validate(invalid)
        except ValueError:
            continue
        raise AssertionError("Invalid link accepted")

    def callback():
        for path, status in [("/bad?state=" + state, 400), ("/quickddit?state=bad", 400),
                             ("/quickddit?state=" + state + "&code=example", 200)]:
            conn = http.client.HTTPConnection("localhost", port, timeout=4)
            conn.request("GET", path)
            response = conn.getresponse()
            assert response.status == status
            response.read()
            conn.close()

    threading.Thread(target=callback).start()
    return True


real_authorize = wifi.authorize
with patch.object(wifi, "context", return_value=(ctx, fingerprint)), patch("builtins.input", return_value="yes"), \
        patch.object(wifi, "authorize", lambda link: real_authorize(link, browser, 6)):
    worker = threading.Thread(target=wifi.serve, args=(address,), daemon=True)
    worker.start()
    subprocess.run([sys.argv[1], "--wifi", address, str(port), fingerprint], check=True,
                   timeout=12, env=dict(os.environ, QT_QPA_PLATFORM="offscreen"))
    worker.join(2)
    assert not worker.is_alive()
print("Wi-Fi TLS pairing, callback checks and mock token exchange passed")
