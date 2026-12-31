#!/usr/bin/env python3
"""Ask the registry for every part of an image, until it has them all.

    check-blobs.py ghcr.io/owner/name sha256:<64 hex>

Why (0.2.45, 31 December 2026): `nexus update` failed on the Asus with
"GetBlob: blob unknown" right after a release. Measured: for a while
after an upload ghcr.io answered 404 BLOB_UNKNOWN to about 5% of the
requests for the new image's layers, different ones each time, and to
none of 2004 about 15 minutes later. The tags moved within two minutes
of the upload, so machines were sent straight into it.

So image/promote.sh runs this before it moves a tag. One round asks for
the first byte of every blob (a real GET: a HEAD can be answered by
another part of the registry), of the image and of its signature. The
image is ready after several clean rounds in a row, spread over a few
minutes; one missing part starts the count again. When the time limit
runs out this fails, and no tag is moved.

It asks without a login, as the machines do. Only if the registry
refuses that (a private image) does it use REGISTRY_AUTH_FILE.

Set with the environment: BLOB_ROUNDS (5 clean rounds), BLOB_PAUSE (60
seconds between rounds), BLOB_LIMIT (1500 seconds in all).

Exit: 0 every part answered; 1 it did not in time; 2 used wrongly.
"""

import base64
import concurrent.futures
import hashlib
import json
import os
import re
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

MANIFESTS = ", ".join((
    "application/vnd.oci.image.manifest.v1+json",
    "application/vnd.oci.image.index.v1+json",
    "application/vnd.docker.distribution.manifest.v2+json",
    "application/vnd.docker.distribution.manifest.list.v2+json",
))
DIGEST = re.compile(r"sha256:[0-9a-f]{64}")
AT_ONCE = 8
TIMEOUT = 30


class Problem(Exception):
    """One part that was not there, or one answer that was no answer."""


class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, *_args):
        return None


OPENER = urllib.request.build_opener(NoRedirect)


def is_local(host):
    return host.split(":")[0] in ("127.0.0.1", "localhost")


def get(url, headers, first_byte=False):
    """(status, headers, body). Redirects are followed by hand: a blob is
    handed over by a storage server that must not be sent our token."""
    headers = dict(headers)
    if first_byte:
        headers["Range"] = "bytes=0-0"
    for _ in range(5):
        parts = urllib.parse.urlsplit(url)
        if parts.scheme != "https" and not is_local(parts.netloc):
            raise Problem(f"refusing an address that is not https: {parts.netloc}")
        try:
            answer = OPENER.open(urllib.request.Request(url, headers=headers), timeout=TIMEOUT)
        except urllib.error.HTTPError as error:
            answer = error
        except (urllib.error.URLError, OSError) as error:
            raise Problem(f"no answer: {error}") from error
        with answer:
            if answer.code in (301, 302, 303, 307, 308):
                target = urllib.parse.urljoin(url, answer.headers.get("Location", ""))
                if urllib.parse.urlsplit(target).netloc != parts.netloc:
                    headers.pop("Authorization", None)
                url = target
                continue
            try:
                body = answer.read(1 if first_byte else 8 << 20)
            except OSError as error:
                raise Problem(f"the answer broke off: {error}") from error
            return answer.code, answer.headers, body
    raise Problem("too many redirects")


def error_word(status, body):
    found = re.search(rb'"code"\s*:\s*"([A-Z_]+)"', body or b"")
    return f"{status} {found.group(1).decode()}" if found else str(status)


class Registry:
    def __init__(self, name):
        self.host, _, self.path = name.partition("/")
        scheme = "http" if is_local(self.host) else "https"
        self.base = f"{scheme}://{self.host}/v2/{self.path}"
        self.headers = {}
        self.used_login = False

    def login(self):
        """Fresh for every round: a token lives for a few minutes."""
        self.headers = {}
        status, headers, _ = get(f"{self.base}/tags/list?n=1", {})
        if status != 401:
            return
        challenge = headers.get("WWW-Authenticate", "")
        fields = dict(re.findall(r'(\w+)="([^"]*)"', challenge))
        realm = fields.get("realm", "")
        if not challenge.lower().startswith("bearer") or not realm:
            raise Problem("the registry asks for a login this check does not know")
        url = realm + "?" + urllib.parse.urlencode(
            {"service": fields.get("service", ""), "scope": f"repository:{self.path}:pull"})
        status, _, body = get(url, {})
        if status in (401, 403):
            saved = self.saved_login()
            if saved and urllib.parse.urlsplit(realm).netloc == self.host:
                self.used_login = True
                status, _, body = get(url, {"Authorization": f"Basic {saved}"})
        if status != 200:
            raise Problem(f"no permission to read the image ({error_word(status, body)})")
        try:
            answer = json.loads(body)
            token = answer.get("token") or answer["access_token"]
        except (ValueError, KeyError, AttributeError) as error:
            raise Problem("the registry's login answer could not be read") from error
        self.headers = {"Authorization": f"Bearer {token}"}

    def saved_login(self):
        try:
            with open(os.environ.get("REGISTRY_AUTH_FILE", ""), encoding="utf-8") as file:
                saved = json.load(file)["auths"][self.host]["auth"]
            base64.b64decode(saved, validate=True)
            return saved
        except (OSError, ValueError, KeyError, TypeError):
            return ""

    def manifest(self, reference):
        status, _, body = get(f"{self.base}/manifests/{reference}",
                              {**self.headers, "Accept": MANIFESTS})
        if status != 200:
            raise Problem(f"manifest {reference[:19]}: {error_word(status, body)}")
        if DIGEST.fullmatch(reference) and \
                "sha256:" + hashlib.sha256(body).hexdigest() != reference:
            raise Problem(f"manifest {reference[:19]}: not the bytes its digest names")
        try:
            return json.loads(body)
        except ValueError as error:
            raise Problem(f"manifest {reference[:19]}: not JSON") from error

    def blobs(self, reference):
        manifest = self.manifest(reference)
        found = []
        for child in manifest.get("manifests", []):
            found += self.blobs(checked(child))
        if "config" in manifest:
            found.append(checked(manifest["config"]))
        found += [checked(layer) for layer in manifest.get("layers", [])]
        return found

    def ask(self, digest):
        """'' if the first byte came, else what came instead."""
        try:
            status, _, body = get(f"{self.base}/blobs/{digest}", self.headers, first_byte=True)
        except Problem as problem:
            return f"{digest[:19]}: {problem}"
        if status not in (200, 206):
            return f"{digest[:19]}: {status}{' BLOB_UNKNOWN' if status == 404 else ''}"
        return "" if body else f"{digest[:19]}: {status}, but empty"


def checked(entry):
    digest = entry.get("digest", "") if isinstance(entry, dict) else ""
    if not DIGEST.fullmatch(digest):
        raise Problem("the manifest names a part without a sha256 digest")
    return digest


def one_round(registry, digest):
    """(how many parts were asked for, what was wrong)."""
    try:
        registry.login()
        signature = digest.replace(":", "-") + ".sig"
        blobs = sorted(set(registry.blobs(digest)) | set(registry.blobs(signature)))
    except Problem as problem:
        return 0, [str(problem)]
    if not blobs:
        return 0, ["the manifest names no parts at all"]
    with concurrent.futures.ThreadPoolExecutor(AT_ONCE) as pool:
        return len(blobs), [answer for answer in pool.map(registry.ask, blobs) if answer]


def setting(name, default):
    value = os.environ.get(name, "") or str(default)
    if not value.isdigit():
        print(f"{name} '{value}' is not a number.", file=sys.stderr)
        sys.exit(2)
    return int(value)


def main(arguments):
    if len(arguments) != 2 or "/" not in arguments[0] or not DIGEST.fullmatch(arguments[1]):
        print("Use: check-blobs.py REGISTRY/NAME sha256:<64 hex>", file=sys.stderr)
        return 2
    wanted = max(1, setting("BLOB_ROUNDS", 5))
    pause = setting("BLOB_PAUSE", 60)
    limit = setting("BLOB_LIMIT", 1500)

    registry = Registry(arguments[0])
    start = time.monotonic()
    clean = number = 0
    print(f"Asking the registry for every part of the image: {wanted} clean rounds in a row,"
          f" {pause} seconds apart, at most {limit} seconds.", flush=True)
    while True:
        number += 1
        asked, wrong = one_round(registry, arguments[1])
        if wrong:
            clean = 0
            print(f"  Round {number}: {len(wrong)} of {asked or '?'} not there yet"
                  f" ({'; '.join(wrong[:3])}{'; ...' if len(wrong) > 3 else ''})", flush=True)
        else:
            clean += 1
            print(f"  Round {number}: all {asked} parts there"
                  f" ({clean} of {wanted} in a row)", flush=True)
        if clean >= wanted:
            if registry.used_login:
                print("Checked with the login: without one the registry refused.")
            return 0
        if time.monotonic() - start + pause > limit:
            print(f"Time is up after {int(time.monotonic() - start)} seconds: "
                  + ("parts were still missing in the last round."
                     if wrong else f"only {clean} of {wanted} clean rounds in a row."),
                  file=sys.stderr)
            return 1
        time.sleep(pause)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
