#!/usr/bin/env bash
#
# The image carries the firmware common laptops and desktops need
# (0.2.13, the Acer, 25 Nov 2026: an Intel AX211 had no Wi-Fi because
# iwlwifi-mvm-firmware was not in the image).
#
#     tests/firmware-in-image-check.sh image/Containerfile
#     tests/firmware-in-image-check.sh --self-test image/Containerfile
#
# What it pins down: the packages Nexus adds are installed by a `dnf
# install` in the Containerfile, and they and the ones Fedora's base
# brings are named in an `rpm -q`, so the build itself fails if one is
# not there. Removing a name from either place fails this test.
#
# --self-test removes iwlwifi-mvm-firmware from a copy, once from the
# install and once from the rpm -q, and requires both to be caught.
set -u

# Added by the Containerfile: not in Fedora's bootc base (checked in
# the published 0.2.10 image, 25 Nov 2026).
INSTALLED="
iwlwifi-mvm-firmware
iwlwifi-mld-firmware
iwlbluetooth-firmware
iwlwifi-dvm-firmware
iwlegacy-firmware
alsa-sof-firmware
"
# Checked with rpm -q at build time: the above, and those the base
# brings today, so the build fails if the base stops bringing one.
PRESENT="
${INSTALLED}
realtek-firmware
mt7xxx-firmware
atheros-firmware
brcmfmac-firmware
amd-gpu-firmware
intel-gpu-firmware
nvidia-gpu-firmware
intel-audio-firmware
cirrus-audio-firmware
"

# Each RUN instruction as one line (continuations joined), comments out.
instructions() {
    sed -e 's/[[:space:]]#.*$//' -e '/^[[:space:]]*#/d' "$1" |
        awk '
            /\\[[:space:]]*$/ { sub(/\\[[:space:]]*$/, " "); line = line $0; next }
            { print line $0; line = "" }
        '
}

# The names after a word ("install", "-q"), up to the next "&&", ";"
# or "|"; options left out.
names_after() {
    local command="$1"
    awk -v cmd="${command}" '
        {
            n = split($0, w, /[[:space:]]+/)
            for (i = 1; i <= n; i++) {
                if (w[i] == "") continue
                if (w[i] == cmd) { on = 1; continue }
                if (w[i] == "&&" || w[i] == ";" || w[i] == "|" || w[i] ~ /;$/) { on = 0; continue }
                if (on && w[i] !~ /^-/) print w[i]
            }
            on = 0
        }'
}

check() {
    local file="$1" problems=0 text installed queried
    text="$(instructions "${file}")"
    installed="$(printf '%s\n' "${text}" | names_after "install")"
    queried="$(printf '%s\n' "${text}" | names_after "-q")"
    for name in ${INSTALLED}; do
        if ! printf '%s\n' "${installed}" | grep -qx "${name}"; then
            echo "MISSING: ${name} is not installed by the Containerfile"
            problems=$((problems + 1))
        fi
    done
    for name in ${PRESENT}; do
        if ! printf '%s\n' "${queried}" | grep -qx "${name}"; then
            echo "MISSING: ${name} is not checked with rpm -q in the Containerfile"
            problems=$((problems + 1))
        fi
    done
    return "${problems}"
}

if [ "${1:-}" = "--self-test" ]; then
    FILE="${2:-}"
    [ -f "${FILE}" ] || { echo "Use: $0 --self-test <Containerfile>" >&2; exit 2; }
    WORK="$(mktemp -d)"
    trap 'rm -rf "${WORK}"' EXIT
    check "${FILE}" > /dev/null || { echo "FAILED: the real Containerfile does not pass"; exit 1; }
    # Out of the install: the first line naming it (the dnf install).
    awk '/^ +iwlwifi-mvm-firmware \\$/ && !done { done = 1; next } { print }' \
        "${FILE}" > "${WORK}/no-install"
    # Out of the rpm -q: the second.
    awk '/^ +iwlwifi-mvm-firmware \\$/ { seen++; if (seen == 2) next } { print }' \
        "${FILE}" > "${WORK}/no-query"
    failures=0
    check "${WORK}/no-install" | grep -q "not installed" ||
        { echo "FAILED: a Containerfile that does not install it passed"; failures=$((failures + 1)); }
    check "${WORK}/no-query" | grep -q "not checked with rpm -q" ||
        { echo "FAILED: a Containerfile that does not rpm -q it passed"; failures=$((failures + 1)); }
    [ "${failures}" -eq 0 ] && echo "Both planted removals were caught."
    exit "${failures}"
fi

FILE="${1:-}"
[ -f "${FILE}" ] || { echo "Use: $0 <Containerfile>" >&2; exit 2; }
if check "${FILE}"; then
    echo "$(echo ${INSTALLED} | wc -w) firmware packages installed, $(echo ${PRESENT} | wc -w) checked with rpm -q."
    exit 0
fi
exit 1
