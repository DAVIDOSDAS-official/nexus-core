#!/usr/bin/env bash
#
# The Nexus signing rule is merged into Fedora's container policy on
# both Fedora 44 and Fedora 45 layouts, and lands where Nexus and
# containers/image read it: /etc/containers/policy.json.
#
#     tests/merge-policy-check.sh <source dir>
#
# 0.2.27, the Fedora 45 move: Fedora 45's containers-common (0.70)
# ships the policy as /usr/share/containers/policy.json and no
# /etc/containers/policy.json; image/signing/merge-policy.py opened the
# /etc path and stopped both image builds with FileNotFoundError
# (5 Dec 2026). What this pins down, on fake root folders, with the
# policy files Fedora ships (default insecureAcceptAnything):
#   - Fedora 44 layout (/etc only): merged in place;
#   - Fedora 45 layout (/usr/share only): merged into a new
#     /etc/containers/policy.json, and Fedora's /usr/share copy is left
#     byte for byte as it was;
#   - in both: default "reject", every transport keeps accept-anything
#     for everything else, Red Hat's own rules survive, and
#     ghcr.io/davidosdas-official needs the Nexus key;
#   - no policy anywhere is an error, not an empty pass;
#   - an unexpected default (neither accept-anything nor reject) stops it.
set -u
SRC="${1:-}"
SCRIPT="${SRC}/image/signing/merge-policy.py"
if [ ! -f "${SCRIPT}" ]; then
    echo "Use: $0 <source dir>" >&2
    exit 2
fi

WORK="$(mktemp -d)"
trap 'rm -rf "${WORK}"' EXIT

failures=0
fail() { echo "FAILED: $1"; failures=$((failures + 1)); }
pass() { echo "ok: $1"; }

# Fedora's policy, as fedora-bootc:45 ships it (shortened: one Red Hat
# registry rule kept, to see that other rules survive the merge).
fedora_policy() {
    mkdir -p "$(dirname "$1")"
    cat > "$1" <<'JSON'
{
    "default": [{"type": "insecureAcceptAnything"}],
    "transports": {
        "docker": {
            "registry.redhat.io": [{
                "type": "sigstoreSigned",
                "keyPath": "/etc/pki/sigstore/SIGSTORE-redhat-release3"
            }]
        },
        "docker-daemon": {"": [{"type": "insecureAcceptAnything"}]}
    }
}
JSON
}

merge() {   # merge <root>
    NEXUS_POLICY_TEST_ROOT="$1" python3 "${SCRIPT}" > "${WORK}/out.txt" 2>&1
}

# Is the merged policy at <file> what Nexus needs?
judge() {
    python3 - "$1" <<'PY'
import json, sys
p = json.load(open(sys.argv[1]))
problems = []
if p.get("default") != [{"type": "reject"}]:
    problems.append(f"default is {p.get('default')!r}")
t = p.get("transports", {})
for name in ["docker", "atomic", "containers-storage", "dir", "docker-archive",
             "docker-daemon", "oci", "oci-archive", "sif", "tarball"]:
    if t.get(name, {}).get("") != [{"type": "insecureAcceptAnything"}]:
        problems.append(f"transport {name} lost accept-anything")
rule = t.get("docker", {}).get("ghcr.io/davidosdas-official")
if not rule or rule[0].get("type") != "sigstoreSigned" \
        or rule[0].get("keyPath") != "/etc/pki/containers/nexus-core.pub":
    problems.append(f"Nexus rule is {rule!r}")
if "registry.redhat.io" not in t.get("docker", {}):
    problems.append("Fedora's registry.redhat.io rule was dropped")
print("; ".join(problems))
sys.exit(1 if problems else 0)
PY
}

# --- Fedora 44: /etc only
root="${WORK}/f44"
fedora_policy "${root}/etc/containers/policy.json"
if merge "${root}" && why="$(judge "${root}/etc/containers/policy.json")"; then
    pass "Fedora 44 layout: merged in /etc/containers/policy.json"
else
    fail "Fedora 44 layout: $(cat "${WORK}/out.txt") ${why:-}"
fi

# --- Fedora 45: /usr/share only
root="${WORK}/f45"
fedora_policy "${root}/usr/share/containers/policy.json"
mkdir -p "${root}/etc/containers"
before="$(sha256sum < "${root}/usr/share/containers/policy.json")"
if merge "${root}" && [ -f "${root}/etc/containers/policy.json" ] &&
   why="$(judge "${root}/etc/containers/policy.json")"; then
    pass "Fedora 45 layout: merged into a new /etc/containers/policy.json"
else
    fail "Fedora 45 layout: $(cat "${WORK}/out.txt") ${why:-}"
fi
if [ "$(sha256sum < "${root}/usr/share/containers/policy.json")" = "${before}" ]; then
    pass "Fedora 45 layout: Fedora's /usr/share copy unchanged"
else
    fail "Fedora 45 layout: /usr/share/containers/policy.json was changed"
fi

# --- run twice (a rebuilt layer): still right, no error
if merge "${WORK}/f45" && judge "${WORK}/f45/etc/containers/policy.json" > /dev/null; then
    pass "a second run keeps the merged policy"
else
    fail "a second run: $(cat "${WORK}/out.txt")"
fi

# --- no policy anywhere
root="${WORK}/none"
mkdir -p "${root}/etc/containers" "${root}/usr/share/containers"
if merge "${root}"; then
    fail "no policy file anywhere, and it still succeeded"
else
    pass "no policy file anywhere is an error"
fi

# --- an unexpected default
root="${WORK}/odd"
mkdir -p "${root}/usr/share/containers"
echo '{"default": [{"type": "signedBy", "keyPath": "/x"}]}' \
    > "${root}/usr/share/containers/policy.json"
if merge "${root}"; then
    fail "an unexpected default was merged over"
else
    pass "an unexpected default stops the merge"
fi

if [ "${failures}" -ne 0 ]; then
    echo "${failures} failed"
    exit 1
fi
echo "all passed"
