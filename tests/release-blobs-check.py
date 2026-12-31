#!/usr/bin/env python3
"""No tag moves before the registry hands over every part of the image.

    release-blobs-check.py <source tree>

0.2.45: machines were sent to a new image while ghcr.io still answered
"blob unknown" to some requests. This runs the real image/promote.sh and
image/check-blobs.py against a pretend registry on this computer, with
stand-ins for cosign and skopeo that only write down what they were
asked. Nothing leaves the machine.
"""

import hashlib
import http.server
import json
import os
import pathlib
import subprocess
import sys
import tempfile
import threading

ROOT = pathlib.Path(sys.argv[1]).resolve()
FAILED = []


def digest(data):
    return "sha256:" + hashlib.sha256(data).hexdigest()


BLOBS = {digest(b"part %d" % n): b"part %d" % n for n in range(24)}
SIGNATURE_BLOB = b"the signature"


def manifest(blobs):
    names = list(blobs)
    return json.dumps({"schemaVersion": 2, "config": {"digest": names[0]},
                       "layers": [{"digest": name} for name in names[1:]]}).encode()


IMAGE = manifest(BLOBS)
IMAGE_DIGEST = digest(IMAGE)
SIGNATURE = manifest({digest(SIGNATURE_BLOB): b"", digest(b"part 0"): b""})
BLOBS[digest(SIGNATURE_BLOB)] = SIGNATURE_BLOB


class Storage(http.server.BaseHTTPRequestHandler):
    """Where the registry sends people for the bytes themselves."""

    def log_message(self, *_args):
        pass

    def do_GET(self):
        state = self.server.state
        state["storage"].append((self.headers.get("Authorization"), self.headers.get("Range")))
        body = BLOBS[self.path[1:]][:1]
        self.send_response(206)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)


class Registry(http.server.BaseHTTPRequestHandler):
    def log_message(self, *_args):
        pass

    def answer(self, status, body=b"", **headers):
        self.send_response(status)
        for name, value in headers.items():
            self.send_header(name.replace("_", "-"), value)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        if self.command != "HEAD":
            self.wfile.write(body)

    def do_HEAD(self):  # says yes to everything, as measured on ghcr.io
        self.answer(200)

    def do_GET(self):
        state = self.server.state
        here = f"http://127.0.0.1:{self.server.server_port}"
        if self.path.startswith("/token"):
            state["round"] += 1
            return self.answer(200, b'{"token": "secret"}')
        if self.headers.get("Authorization") != "Bearer secret":
            return self.answer(401, WWW_Authenticate=f'Bearer realm="{here}/token",service="x"')
        if "/manifests/" in self.path:
            wanted = self.path.rsplit("/", 1)[1]
            if wanted == IMAGE_DIGEST:
                return self.answer(200, IMAGE)
            if wanted == IMAGE_DIGEST.replace(":", "-") + ".sig" and state["signature"]:
                return self.answer(200, SIGNATURE)
            return self.answer(404, b'{"errors":[{"code":"MANIFEST_UNKNOWN"}]}')
        name = self.path.rsplit("/", 1)[1]
        if name in state["missing"](state["round"]):
            return self.answer(404, b'{"errors":[{"code":"BLOB_UNKNOWN"}]}')
        return self.answer(307, Location=f"http://127.0.0.1:{state['storage_port']}/{name}")


SKOPEO = """#!/usr/bin/env python3
import os, sys
a, log = sys.argv[1:], os.environ["STAND_IN_LOG"]
if a[0] == "copy":
    open(log, "a").write("moved " + a[-1].rsplit(":", 1)[1] + "\\n")
elif "--format" in a:
    print(os.environ["DIGEST"])
else:
    print('{"Labels": {"nexus.version": "0.2.45"}}')
"""
COSIGN = """#!/bin/sh
[ "$1" = version ] && echo 'GitVersion: v2.6.1'
[ "$1" = sign ] && echo signed >> "$STAND_IN_LOG"
exit 0
"""


def release(missing, signature=True, limit="20", rounds="3"):
    state = {"round": 0, "missing": missing, "signature": signature, "storage": []}
    servers = []
    for kind in (Storage, Registry):
        server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), kind)
        server.state = state
        servers.append(server)
        threading.Thread(target=server.serve_forever, daemon=True).start()
    state["storage_port"] = servers[0].server_port
    with tempfile.TemporaryDirectory() as folder:
        work = pathlib.Path(folder)
        for name, text in (("skopeo", SKOPEO), ("cosign", COSIGN)):
            (work / name).write_text(text)
            (work / name).chmod(0o755)
        (work / "key").write_text("not a key")
        (work / "auth.json").write_text("{}")
        (work / "log").write_text("")
        result = subprocess.run(
            ["bash", str(ROOT / "image/promote.sh")], capture_output=True, text=True, timeout=100,
            env={"PATH": f"{work}:{os.environ['PATH']}", "HOME": folder, "PROFILE": "kde",
                 "REGISTRY": f"127.0.0.1:{servers[1].server_port}/owner", "NAME": "image",
                 "DIGEST": IMAGE_DIGEST, "COSIGN_KEY": str(work / "key"),
                 "REGISTRY_AUTH_FILE": str(work / "auth.json"),
                 "STAND_IN_LOG": str(work / "log"),
                 "BLOB_ROUNDS": rounds, "BLOB_PAUSE": "1", "BLOB_LIMIT": limit})
        log = (work / "log").read_text().split("\n")[:-1]
    for server in servers:
        server.shutdown()
        server.server_close()
    return result, log, state


def expect(what, right, result):
    print(("ok: " if right else "FAILED: ") + what)
    if not right:
        FAILED.append(what)
        print(result.stdout + result.stderr)


NAMES = sorted(BLOBS)
MOVED = ["signed", "moved kde", "moved kde-0.2.45"]

result, log, state = release(lambda _round: ())
expect("a complete image is released after three clean rounds",
       result.returncode == 0 and log == MOVED and state["round"] == 3, result)
expect("every part is really fetched, one byte of it, the signature's too",
       len(state["storage"]) == 3 * len(BLOBS) and
       {asked for _, asked in state["storage"]} == {"bytes=0-0"}, result)
expect("the registry's token is not passed on to the storage server",
       {login for login, _ in state["storage"]} == {None}, result)

# A different part each time, then one clean round, then one more gap.
gaps = {1: NAMES[3:5], 2: NAMES[9:10], 4: NAMES[20:21]}
result, log, state = release(lambda number: gaps.get(number, ()))
expect("a gap starts the count again, and the release still follows",
       result.returncode == 0 and log == MOVED and state["round"] == 7, result)

result, log, state = release(lambda number: NAMES[number % 24:number % 24 + 1], limit="4")
expect("parts that stay missing: a clear failure, and no tag moves",
       result.returncode == 1 and log == ["signed"] and "no tag was moved" in result.stderr
       and "parts were still missing" in result.stderr and "BLOB_UNKNOWN" in result.stdout, result)

result, log, state = release(lambda _round: (), limit="2", rounds="9")
expect("too few clean rounds in the time: no tag moves, and it says so",
       result.returncode == 1 and log == ["signed"]
       and "of 9 clean rounds in a row" in result.stderr, result)

result, log, state = release(lambda _round: (), signature=False, limit="2")
expect("a signature that cannot be read: no tag moves",
       result.returncode == 1 and log == ["signed"] and "MANIFEST_UNKNOWN" in result.stdout, result)

sys.exit(1 if FAILED else 0)
