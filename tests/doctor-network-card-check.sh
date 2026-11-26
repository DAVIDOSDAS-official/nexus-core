#!/usr/bin/env bash
#
# `nexus doctor` names a network card with no driver, and the firmware
# file the kernel says it lacks (0.2.14, the Acer, 25 Nov 2026).
#
#     tests/doctor-network-card-check.sh build/cli/nexus
#
# Stand-in lspci and journalctl first on PATH give doctor the Acer's
# output under Nexus Preview 3 (lspci: the card without "Kernel driver
# in use"; the kernel log word for word from that day). What it pins
# down:
#   - the card is a Problem, named, with the missing file;
#   - the suggestion is the dnf command that finds the package (with
#     the leading "/" dnf5 needs, checked in a fedora:44 container);
#   - then `sudo nexus install <package> --apply`, not rpm-ostree;
#   - when it is the only network card, how to get online first (the
#     commands need the internet); not when another card works;
#   - when the kernel log cannot be read, doctor says so and what to run;
#   - a card with its driver is an ok line, not a problem.
#
# Changes nothing: doctor only reads.
set -u
NEXUS="${1:-}"
if [ -z "${NEXUS}" ] || [ ! -x "${NEXUS}" ]; then
    echo "Use: $0 <path to the nexus program>" >&2
    exit 2
fi
NEXUS="$(cd "$(dirname "${NEXUS}")" && pwd)/$(basename "${NEXUS}")"

WORK="$(mktemp -d)"
trap 'rm -rf "${WORK}"' EXIT
mkdir -p "${WORK}/bin" "${WORK}/home"

cat > "${WORK}/lspci-broken" <<'EOF'
0000:00:14.3 Network controller [0280]: Intel Corporation Raptor Lake PCH CNVi WiFi [8086:51f1] (rev 01)
	Subsystem: Intel Corporation Device [8086:0094]
	Kernel modules: iwlwifi
EOF
cat > "${WORK}/lspci-working" <<'EOF'
0000:00:14.3 Network controller [0280]: Intel Corporation Raptor Lake PCH CNVi WiFi [8086:51f1] (rev 01)
	Subsystem: Intel Corporation Device [8086:0094]
	Kernel driver in use: iwlwifi
	Kernel modules: iwlwifi
EOF
cat > "${WORK}/kernel-log" <<'EOF'
iwlwifi 0000:00:14.3: Detected Intel(R) Wi-Fi 6E AX211 160MHz
iwlwifi 0000:00:14.3: Direct firmware load for iwlwifi-so-a0-gf-a0-89.ucode failed with error -2
iwlwifi 0000:00:14.3: no suitable firmware found!
iwlwifi 0000:00:14.3: iwlwifi-so-a0-gf-a0-89 is required
EOF

cat > "${WORK}/bin/lspci" <<EOF
#!/bin/sh
cat "${WORK}/lspci-now"
EOF
cat > "${WORK}/bin/journalctl" <<EOF
#!/bin/sh
[ -f "${WORK}/log-readable" ] || exit 1
cat "${WORK}/kernel-log"
EOF
chmod +x "${WORK}/bin/lspci" "${WORK}/bin/journalctl"

run_doctor() {
    PATH="${WORK}/bin:${PATH}" HOME="${WORK}/home" "${NEXUS}" doctor 2>&1
}

failures=0
fail() {
    echo "FAILED: $1"
    echo "    what it printed (network lines):"
    printf '%s\n' "${OUTPUT}" | grep -iA1 "network" | sed 's/^/        /'
    failures=$((failures + 1))
}

# The Acer under Nexus.
cp "${WORK}/lspci-broken" "${WORK}/lspci-now"
touch "${WORK}/log-readable"
OUTPUT="$(run_doctor)"
printf '%s\n' "${OUTPUT}" | grep -qF "[FAIL]  Network card      Wi-Fi card Intel Wi-Fi 6E AX211 160MHz has no driver: the firmware file iwlwifi-so-a0-gf-a0-89 is missing." ||
    fail "the Acer's card is not named with its missing firmware"
printf '%s\n' "${OUTPUT}" | grep -qF "try: dnf repoquery --whatprovides '/usr/lib/firmware/*iwlwifi-so-a0-gf-a0-89*'   (names the package; then: sudo nexus install <package> --apply)" ||
    fail "the suggestion is not the dnf command, then nexus install --apply"
printf '%s\n' "${OUTPUT}" | grep -q "rpm-ostree" &&
    fail "the suggestion names rpm-ostree, not nexus install"
# The Acer's card is its only one: how to get online is said.
printf '%s\n' "${OUTPUT}" | grep -qF "Get online first: USB tethering from a phone, or an Ethernet cable" ||
    fail "with no working network card, how to get online first is not said"
printf '%s\n' "${OUTPUT}" | grep -q "^Something is wrong" ||
    fail "doctor does not end with 'Something is wrong'"

# The same, the kernel log not readable.
rm -f "${WORK}/log-readable"
OUTPUT="$(run_doctor)"
printf '%s\n' "${OUTPUT}" | grep -qF "has no driver. The kernel log, which would say why, could not be read." ||
    fail "an unreadable kernel log is not said"
printf '%s\n' "${OUTPUT}" | grep -qF "try: sudo journalctl -k -b | grep -i firmware" ||
    fail "what to run without the kernel log is not said"

# The Wi-Fi card without its driver, and an Ethernet card that works:
# online is possible, so nothing is said about getting online.
cp "${WORK}/lspci-broken" "${WORK}/lspci-now"
touch "${WORK}/log-readable"
cat >> "${WORK}/lspci-now" <<'LSPCI'
0000:03:00.0 Ethernet controller [0200]: Realtek Semiconductor Co., Ltd. RTL8111/8168/8211/8411 PCI Express Gigabit Ethernet Controller [10ec:8168] (rev 15)
	Kernel driver in use: r8169
	Kernel modules: r8169
LSPCI
OUTPUT="$(run_doctor)"
printf '%s\n' "${OUTPUT}" | grep -qF "Wi-Fi card Intel Wi-Fi 6E AX211 160MHz has no driver" ||
    fail "with a working Ethernet card beside it, the Wi-Fi card is not named"
printf '%s\n' "${OUTPUT}" | grep -q "Get online first" &&
    fail "with a working Ethernet card, doctor still says to get online first"

# The card working.
cp "${WORK}/lspci-working" "${WORK}/lspci-now"
touch "${WORK}/log-readable"
OUTPUT="$(run_doctor)"
printf '%s\n' "${OUTPUT}" | grep -qF "[ ok ]  Network cards     1 card, with its driver." ||
    fail "a card with its driver is not an ok line"
printf '%s\n' "${OUTPUT}" | grep -q "has no driver" &&
    fail "a card with its driver is called driverless"

if [ "${failures}" -ne 0 ]; then
    echo "${failures} problem(s)."
    exit 1
fi
echo "doctor names a driverless card and its missing firmware."
