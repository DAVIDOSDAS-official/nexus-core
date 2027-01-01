#!/usr/bin/env bash
#
# HANDOFF.md says what is true now (0.2.45, patch 185).
#
#     tests/handoff-check.sh .               check the repository
#     tests/handoff-check.sh --self-test .   break it, and expect a failure
#
# It had grown to 4339 lines, with old "not done yet" notes beside the
# finished work, and an outside reviewer reported a page of problems that
# were fixed long ago. So: it names the version in CMakeLists.txt, it is
# at most 200 lines, and the history it points to exists.
set -u
LIMIT=200

check() {
    local root="$1" version lines bad=0
    version="$(sed -n 's/^ *VERSION \([0-9][0-9.]*\).*/\1/p' \
        "${root}/CMakeLists.txt" | head -1)"
    if [ -z "${version}" ]; then
        echo "No VERSION found in CMakeLists.txt."
        return 1
    fi
    if ! grep -qF "**Version ${version}**" "${root}/HANDOFF.md"; then
        echo "HANDOFF.md does not say \"**Version ${version}**\", the version in CMakeLists.txt."
        bad=1
    fi
    lines="$(awk 'END { print NR }' "${root}/HANDOFF.md")"
    if [ "${lines}" -gt "${LIMIT}" ]; then
        echo "HANDOFF.md has ${lines} lines, more than ${LIMIT}. What is done belongs in docs/HISTORY.md."
        bad=1
    fi
    if ! grep -q '^## Changes$' "${root}/docs/HISTORY.md" 2>/dev/null; then
        echo "docs/HISTORY.md, or its \"Changes\" section, is missing."
        bad=1
    fi
    [ "${bad}" -eq 0 ] && echo "HANDOFF.md: version ${version}, ${lines} lines."
    return "${bad}"
}

if [ "${1:-}" != "--self-test" ]; then
    check "${1:?Use: $0 [--self-test] <repository>}"
    exit
fi

ROOT="${2:?Use: $0 --self-test <repository>}"
WORK="$(mktemp -d)"
trap 'rm -rf "${WORK}"' EXIT
fresh() {
    mkdir -p "${WORK}/docs"
    cp "${ROOT}/CMakeLists.txt" "${ROOT}/HANDOFF.md" "${WORK}/"
    cp "${ROOT}/docs/HISTORY.md" "${WORK}/docs/"
}
failures=0
expect() {
    # expect <pass|fail> <what>
    local got=fail
    check "${WORK}" > /dev/null && got=pass
    if [ "${got}" != "$1" ]; then
        echo "FAILED: $2: expected $1, got ${got}"
        failures=$((failures + 1))
    fi
}
fresh; expect pass "the files as they are"
fresh; sed -i 's/^\( *VERSION \)[0-9.]*/\199.9.9/' "${WORK}/CMakeLists.txt"
expect fail "a new version that HANDOFF.md does not name"
fresh; while [ "$(awk 'END { print NR }' "${WORK}/HANDOFF.md")" -lt "${LIMIT}" ]; do echo >> "${WORK}/HANDOFF.md"; done
expect pass "exactly ${LIMIT} lines"
echo >> "${WORK}/HANDOFF.md"; expect fail "one line over ${LIMIT}"
fresh; rm "${WORK}/docs/HISTORY.md"; expect fail "no history file"
[ "${failures}" -eq 0 ] && echo "The check notices each of these."
exit "${failures}"
