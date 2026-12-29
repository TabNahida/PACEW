"""Run the users example on an ephemeral loopback port and check its responses."""

import http.client
import json
import select
import subprocess
import sys
from pathlib import Path
from urllib.parse import urlsplit


def check(conn, path, status, expected=None, body=None, media="application/json"):
    headers = {"Content-Type": media} if body is not None else {}
    conn.request("POST" if body is not None else "GET", path, body, headers)
    response = conn.getresponse()
    data = response.read()
    if response.status != status or response.getheader("Content-Type") != "application/json":
        raise AssertionError((path, response.status, response.headers, data))
    obj = json.loads(data)
    if (expected is not None and obj != expected) or (status >= 400 and not obj.get("error")):
        raise AssertionError((path, obj))


def run(binary):
    with subprocess.Popen([binary, "--ephemeral"], stdout=subprocess.PIPE, text=True) as server:
        try:
            if not select.select([server.stdout], [], [], 10)[0]:
                raise TimeoutError("Example did not start within 10 seconds")
            url = urlsplit(server.stdout.readline().strip())
            if url.hostname != "127.0.0.1" or not url.port:
                raise RuntimeError("Example did not report a loopback listener")
            conn = http.client.HTTPConnection(url.hostname, url.port, timeout=3)
            try:
                check(conn, "/users/42?expand=1", 200, {"id": 42, "name": "Ada"})
                for value in ["42x", "-1", "18446744073709551616"]:
                    check(conn, "/users/" + value, 400)
                name = '世界 "PACEW"'
                check(conn, "/greet", 200, {"message": "Hello, " + name},
                      json.dumps({"name": name}), "Application/JSON; charset=utf-8")
                for body in ["{", "{}", '{"name":1}', '{"name":"Ada"} extra']:
                    check(conn, "/greet", 400, body=body)
                check(conn, "/greet", 415, body="{}", media="text/plain")
            finally:
                conn.close()
        finally:
            server.terminate()
            try:
                server.wait(timeout=5)
            except subprocess.TimeoutExpired:
                server.kill()
                raise
    print("PACEW passed 10 HTTP checks")


if __name__ == "__main__":
    run(Path(sys.argv[1]).resolve())
