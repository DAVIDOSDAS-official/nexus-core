#!/usr/bin/env bash
#
# Count Me is turned off on both Fedora 44 and Fedora 45 layouts, and
# the build fails if it is still on anywhere.
#
#     tests/countme-check.sh <source dir>
#
# 0.2.26, the Fedora 45 move: Fedora 45 keeps its .repo files in
# /usr/share/dnf5/repos.d and leaves /etc/yum.repos.d empty (checked in
# fedora-bootc:45, 5 Dec 2026). The old Containerfile step only knew
# /etc/yum.repos.d. What this pins down, on fake root folders:
#   - the OLD step works on a Fedora 44 layout and FAILS on a Fedora 45
#     one (so this test would have caught the move);
#   - the old check alone, on a Fedora 45 layout with Count Me on,
#     PASSES -- grep exits 2 on the empty glob and `if` reads that as
#     "not found";
#   - image/countme/nexus-countme-off turns it off on Fedora 44, Fedora
#     45 and mixed layouts, "countme = 1" with spaces included, and
#     leaves countme=1 nowhere;
#   - it fails when Count Me survives (--check), when a file cannot be
#     read, and when there are no .repo files at all;
#   - the Containerfile runs the script and no longer has the old sed.
set -u
SRC="${1:-}"
SCRIPT="${SRC}/image/countme/nexus-countme-off"
CONTAINERFILE="${SRC}/image/Containerfile"
if [ ! -f "${SCRIPT}" ] || [ ! -f "${CONTAINERFILE}" ]; then
    echo "Use: $0 <source dir>" >&2
    exit 2
fi

WORK="$(mktemp -d)"
trap 'chmod -R u+rwx "${WORK}" 2>/dev/null; rm -rf "${WORK}"' EXIT

failures=0
fail() { echo "FAILED: $1"; failures=$((failures + 1)); }
pass() { echo "ok: $1"; }

repo() {    # repo <file> <countme line>
    mkdir -p "$(dirname "$1")"
    printf '[%s]\nname=test\nbaseurl=https://example.invalid/\n%s\nenabled=1\n' \
        "$(basename "$1" .repo)" "$2" > "$1"
}

layout() {  # layout <name> f44|f45|mixed|empty -> prints the root
    local root="${WORK}/$1"
    mkdir -p "${root}/etc/yum.repos.d" "${root}/usr/share/dnf5/repos.d"
    case "$2" in
        f44)
            repo "${root}/etc/yum.repos.d/fedora.repo" "countme=1"
            repo "${root}/etc/yum.repos.d/fedora-updates.repo" "countme=1"
            repo "${root}/etc/yum.repos.d/fedora-cisco-openh264.repo" "countme=0" ;;
        f45)
            repo "${root}/usr/share/dnf5/repos.d/fedora.repo" "countme=1"
            repo "${root}/usr/share/dnf5/repos.d/fedora-updates.repo" "countme=1"
            repo "${root}/usr/share/dnf5/repos.d/fedora-cisco-openh264.repo" "countme=0" ;;
        mixed)
            repo "${root}/usr/share/dnf5/repos.d/fedora.repo" "countme=1"
            repo "${root}/etc/yum.repos.d/mine.repo" "countme = 1" ;;
        empty) ;;
    esac
    echo "${root}"
}

count_on() {    # how many files under <root> still say countme=1
    grep -rlE '^[[:space:]]*countme[[:space:]]*=[[:space:]]*1[[:space:]]*$' \
        "$1" 2>/dev/null | wc -l
}

# The step as it was in image/Containerfile up to 0.2.25, word for word
# except for the root folder in front of each path.
old_step() {
    R="$1" sh -c '
        set -eu
        sed -i -e "s/^countme=1/countme=0/" "$R"/etc/yum.repos.d/*.repo
        if grep -l "^countme=1" "$R"/etc/yum.repos.d/*.repo; then
            echo "Count Me still on in the files above"; exit 1
        fi
        echo "Count Me: off"' > /dev/null 2>&1
}
old_check_only() {
    R="$1" sh -c '
        if grep -l "^countme=1" "$R"/etc/yum.repos.d/*.repo; then exit 1; fi
        exit 0' > /dev/null 2>&1
}

# --- the old step: right on 44, broken on 45
root="$(layout old44 f44)"
if old_step "${root}" && [ "$(count_on "${root}")" -eq 0 ]; then
    pass "old step on a Fedora 44 layout"
else
    fail "old step on a Fedora 44 layout should pass (it did before 0.2.26)"
fi

root="$(layout old45 f45)"
if old_step "${root}"; then
    fail "old step on a Fedora 45 layout passed; it is meant to show the break"
else
    pass "old step fails on a Fedora 45 layout (the break this test guards)"
fi

root="$(layout oldcheck45 f45)"
if old_check_only "${root}" && [ "$(count_on "${root}")" -gt 0 ]; then
    pass "old check alone passes with Count Me on (the silent miss)"
else
    fail "old check alone was expected to miss Count Me on a Fedora 45 layout"
fi

# --- the new script
for kind in f44 f45 mixed; do
    root="$(layout "new-${kind}" "${kind}")"
    if out="$(sh "${SCRIPT}" "${root}" 2>&1)" && [ "$(count_on "${root}")" -eq 0 ]; then
        pass "new script on a ${kind} layout: ${out}"
    else
        fail "new script on a ${kind} layout: ${out}; still on in $(count_on "${root}") files"
    fi
done

root="$(layout check45 f45)"
if sh "${SCRIPT}" --check "${root}" > /dev/null 2>&1; then
    fail "--check passed with Count Me on"
else
    pass "--check fails when Count Me survives"
fi
if [ "$(count_on "${root}")" -eq 2 ]; then
    pass "--check changed nothing"
else
    fail "--check changed files"
fi

root="$(layout empty empty)"
if sh "${SCRIPT}" "${root}" > /dev/null 2>&1; then
    fail "new script passed with no .repo files at all"
else
    pass "new script fails when there are no .repo files"
fi

if [ "$(id -u)" -ne 0 ]; then
    root="$(layout unreadable f45)"
    sh "${SCRIPT}" "${root}" > /dev/null 2>&1    # all off first
    chmod 000 "${root}/usr/share/dnf5/repos.d/fedora.repo"
    if sh "${SCRIPT}" --check "${root}" > /dev/null 2>&1; then
        fail "--check passed with a file it could not read"
    else
        pass "--check fails on a file it cannot read"
    fi
else
    echo "skipped: unreadable-file case (running as root reads anything)"
fi

# --- the Containerfile uses the script, not the old sed
if grep -q 'countme-off' "${CONTAINERFILE}" &&
   ! grep -qE "sed -i -e 's/\^countme=1/countme=0/' /etc/yum.repos.d/\*\.repo" "${CONTAINERFILE}"; then
    pass "Containerfile runs nexus-countme-off, old sed gone"
else
    fail "Containerfile must run nexus-countme-off and not the old sed"
fi

if [ "${failures}" -ne 0 ]; then
    echo "${failures} failed"
    exit 1
fi
echo "all passed"
