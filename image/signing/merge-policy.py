#!/usr/bin/env python3
"""Require the Nexus key for Nexus images; leave every other rule alone.

Run once in image/Containerfile. Merges into Fedora's policy rather
than replacing it, so registries this project knows nothing about keep
the rules Fedora gave them.

Where Fedora's policy is (0.2.26, the Fedora 45 move): up to Fedora 44
it was /etc/containers/policy.json. Fedora 45's containers-common
(0.70) ships it as /usr/share/containers/policy.json instead and has
no /etc copy, so this script stopped the build with FileNotFoundError
(5 Dec 2026). containers/image reads /etc/containers/policy.json first
when it exists, and every part of Nexus that checks the policy (nexus
rebase, doctor, update) reads that path. So: start from /etc if it is
there, otherwise from Fedora's /usr/share copy, and always write the
merged result to /etc/containers/policy.json. Fedora's /usr/share
file is left as Fedora shipped it.

The top-level default becomes "reject", with an explicit accept-anything
entry for every transport that did not already have a rule. The result
for everything except Nexus images is the same as Fedora's -- but the
machine's update tool (ostree's container support) refuses to verify
signatures at all while the top-level default is insecureAcceptAnything,
on the grounds that such a policy verifies nothing. So the permissive
rule moves from the top level to each transport, where it still applies
and no longer trips that check.
"""

import json
import os

# A root folder in front of both paths, for tests/merge-policy-check.sh
# only; the image build sets nothing and works on /. The key path
# inside the policy is not prefixed: it is read on the machine.
ROOT = os.environ.get("NEXUS_POLICY_TEST_ROOT", "").rstrip("/")
PATH = ROOT + "/etc/containers/policy.json"            # written, and read first
FEDORA_DEFAULT = ROOT + "/usr/share/containers/policy.json"  # Fedora 45 and later
SCOPE = "ghcr.io/davidosdas-official"
KEY = "/etc/pki/containers/nexus-core.pub"

# Every transport containers/image knows. Any left out would go from
# "accept" to "reject" with the default change.
TRANSPORTS = [
    "docker", "atomic", "containers-storage", "dir", "docker-archive",
    "docker-daemon", "oci", "oci-archive", "sif", "tarball",
]

ACCEPT = [{"type": "insecureAcceptAnything"}]

SOURCE = PATH if os.path.exists(PATH) else FEDORA_DEFAULT
with open(SOURCE) as f:
    policy = json.load(f)
print("Fedora's policy:", SOURCE)

old_default = policy.get("default")
print("Fedora's policy default:", old_default)

transports = policy.setdefault("transports", {})

if old_default == ACCEPT:
    for name in TRANSPORTS:
        transports.setdefault(name, {}).setdefault("", ACCEPT)
    policy["default"] = [{"type": "reject"}]
elif old_default != [{"type": "reject"}]:
    raise SystemExit(f"Unexpected policy default {old_default!r}; "
                     f"look at {SOURCE} before merging.")

transports.setdefault("docker", {})[SCOPE] = [{
    "type": "sigstoreSigned",
    "keyPath": KEY,
    "signedIdentity": {"type": "matchRepository"},
}]

with open(PATH, "w") as f:
    json.dump(policy, f, indent=4)
    f.write("\n")

print(f"Signing: {SCOPE} requires the Nexus key")
