#!/usr/bin/env bash
#
# -y is the same as --yes, and nexus --help names both (0.2.17).
#
#     tests/yes-short-flag-check.sh build/cli/nexus <profiles dir>
#
# Until 0.2.17 only --yes was read. -y, which dnf and apt both take,
# fell through as a plain word: `nexus setup gaming -y` answered
# "Unknown profile: -y".
#
# What it pins down:
#   - nexus --help lists "--yes, -y", and [--yes | -y] for install,
#     remove and setup;
#   - `nexus setup gaming -y` says exactly what `nexus setup gaming
#     --yes` says (the flag as typed aside), and never "Unknown profile";
#   - so does `nexus install <x> -y` against `--yes`.
#
# Changes nothing: no --apply, so both only read. Run as an ordinary
# user; as root setup would fetch package lists.
set -u
NEXUS="${1:-}"
PROFILES="${2:-}"
if [ -z "${NEXUS}" ] || [ ! -x "${NEXUS}" ] || [ ! -d "${PROFILES}" ]; then
    echo "Use: $0 <path to the nexus program> <profiles dir>" >&2
    exit 2
fi
if [ "$(id -u)" = 0 ]; then
    echo "SKIPPED: run as an ordinary user (as root setup fetches lists)."
    exit 77
fi

failed=0
fail() { echo "FAIL: $*"; failed=1; }

help=$("${NEXUS}" --help 2>&1)
grep -qF -- "--yes, -y" <<< "${help}" || fail "nexus --help does not list --yes, -y"
for command in install remove setup; do
    grep -E "nexus ${command} " <<< "${help}" | grep -qF -- "[--yes | -y]" ||
        fail "nexus --help does not show [--yes | -y] for nexus ${command}"
done

# The same question with each spelling; the typed flag is echoed back in
# suggested commands, so it is made the same before comparing.
same() {
    local long short long_code short_code
    long=$("${NEXUS}" --profiles "${PROFILES}" "$@" --yes 2>&1); long_code=$?
    short=$("${NEXUS}" --profiles "${PROFILES}" "$@" -y 2>&1); short_code=$?
    if grep -q "Unknown profile: -y" <<< "${short}"; then
        fail "nexus $* -y: -y was taken for a profile name"
    fi
    short=${short//" -y"/" --yes"}
    if [ "${long}" != "${short}" ] || [ "${long_code}" != "${short_code}" ]; then
        fail "nexus $* -y does not say what --yes says (exit ${short_code} vs ${long_code})"
        diff <(echo "${long}") <(echo "${short}") | head -10
    fi
}
same setup gaming
same install make

[ "${failed}" -eq 0 ] || exit 1
echo "PASS: -y is --yes for setup and install, and nexus --help lists both"
