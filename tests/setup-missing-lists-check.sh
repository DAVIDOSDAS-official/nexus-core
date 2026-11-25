#!/usr/bin/env bash
#
# `nexus setup` on a machine where dnf has downloaded the package list
# of some repositories and not others (0.2.12, the Acer, 25 Nov 2026).
#
#     tests/setup-missing-lists-check.sh build/cli/nexus
#
# On a fresh install of 0.2.10 `nexus setup` said "Satisfied: 9 of 44"
# and "nothing available provides this" for git, make, cmake, ... --
# all in Fedora 44. Every package it did find is in the `updates`
# repository; every one it missed is in `fedora`, or needs something
# that is only there. Nexus read whatever was in /var/cache/libdnf5
# and took it for every repository there is, because it never asked
# dnf which repositories are switched on.
#
# This builds a dnf cache holding only `updates`, and puts a stand-in
# dnf (which says `fedora` and `updates` are enabled) and a stand-in
# rpm (one installed package) first on PATH. What it pins down:
#   - setup names the repository whose list is missing (`fedora`),
#     and says what to run;
#   - it no longer says "nothing available provides this" when it
#     cannot know that;
#   - what is in the list it did read (gcc) is still offered;
#   - `nexus install make` does not say "No package named make";
#   - with every list there, none of that is said.
#
# Changes nothing: setup without --apply only reads, and everything it
# reads here is in a scratch folder. Run as an ordinary user (as root,
# setup would ask the stand-in dnf to fetch the lists, which is the
# other half of the fix and is checked on real hardware).
set -u
NEXUS="${1:-}"
if [ -z "${NEXUS}" ] || [ ! -x "${NEXUS}" ]; then
    echo "Use: $0 <path to the nexus program>" >&2
    exit 2
fi
if [ "$(id -u)" = 0 ]; then
    echo "SKIPPED: run as an ordinary user (as root setup fetches lists)."
    exit 77
fi
NEXUS="$(cd "$(dirname "${NEXUS}")" && pwd)/$(basename "${NEXUS}")"

WORK="$(mktemp -d)"
trap 'rm -rf "${WORK}"' EXIT
mkdir -p "${WORK}/bin" "${WORK}/profiles" "${WORK}/aliases" \
         "${WORK}/home" "${WORK}/cache"

# dnf: only `repo list --enabled --json` is answered, the way dnf5
# 5.4 does in a fedora:44 container (checked 25 Nov). Anything else
# fails, so a call this test does not expect shows up as a failure.
cat > "${WORK}/bin/dnf" <<'EOF'
#!/bin/sh
# Options first (Nexus sends --setopt=logdir=...), then the command.
while [ "${1#--}" != "$1" ]; do shift; done
if [ "$1 $2" = "repo list" ]; then
    cat <<'JSON'
[
  {
    "id":"updates",
    "name":"Fedora 44 - x86_64 - Updates",
    "is_enabled":true
  },
  {
    "id":"fedora",
    "name":"Fedora 44 - x86_64",
    "is_enabled":true
  }
]
JSON
    exit 0
fi
echo "stand-in dnf: not expected: $*" >&2
exit 1
EOF

# rpm: one installed package, in the format rpm_database.cpp asks for;
# the second question (one dot per package) gets one dot.
cat > "${WORK}/bin/rpm" <<'EOF'
#!/bin/sh
case "$*" in
    *"%{NAME}"*) printf 'PKG\tfilesystem\t(none)\t3.18\t1.fc44\tx86_64\t0\n' ;;
    *"--qf"*)    printf '.\n' ;;
    *)           exit 1 ;;
esac
EOF
chmod +x "${WORK}/bin/dnf" "${WORK}/bin/rpm"

# No aliases: the profile names packages directly.
: > "${WORK}/aliases/rpm.aliases"

cat > "${WORK}/profiles/acer.profile" <<'EOF'
Profile: acer
Description: Two packages, one from each repository
Requires: gcc,
 make
EOF

# A repository's cache folder as dnf5 names it: id, a dash, 16 hex.
repository() {
    local folder="${WORK}/cache/$1/repodata"
    mkdir -p "${folder}"
    printf '<repomd><data type="primary"><location href="repodata/primary.xml"/></data></repomd>' \
        > "${folder}/repomd.xml"
    printf '<metadata><package type="rpm"><name>%s</name><arch>x86_64</arch><version epoch="0" ver="1.0" rel="1.fc44"/><format></format></package></metadata>' \
        "$2" > "${folder}/primary.xml"
}
repository updates-3cc07c89a20302f2 gcc

run_setup() {
    PATH="${WORK}/bin:${PATH}" HOME="${WORK}/home" \
    NEXUS_PROFILES="${WORK}/profiles" NEXUS_ALIASES="${WORK}/aliases" \
        "${NEXUS}" setup acer --rpm --rpm-cache "${WORK}/cache" 2>&1
}

failures=0
fail() {
    echo "FAILED: $1"
    echo "    what it printed:"
    printf '%s\n' "${OUTPUT}" | sed 's/^/        /'
    failures=$((failures + 1))
}

OUTPUT="$(run_setup)"
printf '%s\n' "${OUTPUT}" | grep -q "nothing available provides this" &&
    fail "with fedora's list missing, setup still says nothing provides make"
printf '%s\n' "${OUTPUT}" | grep -q "fedora" ||
    fail "setup does not name the repository whose list is missing (fedora)"
printf '%s\n' "${OUTPUT}" | grep -q "sudo dnf makecache" ||
    fail "setup does not say what to run (sudo dnf makecache)"
printf '%s\n' "${OUTPUT}" | grep -q "\[install\] gcc" ||
    fail "gcc, in the list that was read, is not offered"

# `nexus install make` used to say "No package named make".
OUTPUT="$(PATH="${WORK}/bin:${PATH}" HOME="${WORK}/home" \
    NEXUS_PROFILES="${WORK}/profiles" NEXUS_ALIASES="${WORK}/aliases" \
    "${NEXUS}" install make --rpm --rpm-cache "${WORK}/cache" 2>&1)"
printf '%s\n' "${OUTPUT}" | grep -q "No package named make" &&
    fail "with fedora's list missing, install says there is no package named make"
printf '%s\n' "${OUTPUT}" | grep -q "list of fedora is not downloaded" ||
    fail "install does not say fedora's list is not downloaded"

# Every list there: make is offered and no repository is called missing.
repository fedora-cff72538bc9825a4 make
OUTPUT="$(run_setup)"
printf '%s\n' "${OUTPUT}" | grep -q "\[install\] make" ||
    fail "with every list there, make is not offered"
printf '%s\n' "${OUTPUT}" | grep -qi "not downloaded\|missing list\|lists of" &&
    fail "with every list there, setup still says a list is missing"

if [ "${failures}" -ne 0 ]; then
    echo "${failures} problem(s)."
    exit 1
fi
echo "setup names a missing repository list and offers what it can read."
