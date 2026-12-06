#!/usr/bin/env bash
# `nexus specs` shows image/fastfetch/nexus-logo.txt, character for
# character (0.2.26, the Acer: specs drew its own copy, whose right-hand
# line leaned, whose top-left diagonal was doubled and whose lines were
# teal).
#
# Runs the built nexus under `script`, so it sees a terminal and draws
# the logo in colour, and compares the first lines with the file: $1
# (nodes) must be ESC[36m, $2 (lines) ESC[37m -- fastfetch's colours for
# the same file -- and each line ends with ESC[0m. Then the same with
# every colour code taken out, so a wrong character is named as such.
#
#   specs-logo-check.sh <nexus> <nexus-logo.txt>
#   specs-logo-check.sh --self-test <nexus> <nexus-logo.txt>
#     changes one character of a copy of the file and requires the
#     check to fail against it.
set -uo pipefail

self_test=0
if [ "${1:-}" = "--self-test" ]; then
    self_test=1
    shift
fi
nexus="$1"
logo="$2"

command -v script > /dev/null 2>&1 || { echo "SKIP: script (util-linux) is not installed"; exit 77; }
[ -x "${nexus}" ] || { echo "FAIL: ${nexus} is not a program"; exit 1; }
[ -s "${logo}" ] || { echo "FAIL: ${logo} is missing or empty"; exit 1; }

check() {
    local logo_file="$1"
    local lines esc out want got
    lines=$(wc -l < "${logo_file}")
    esc=$'\033'
    out=$(TERM=xterm-256color script -qec "$(printf '%q' "${nexus}") specs" /dev/null 2>&1 | tr -d '\r')
    got=$(printf '%s\n' "${out}" | head -n "${lines}")
    want=$(sed -e "s/\\\$1/${esc}[36m/g" -e "s/\\\$2/${esc}[37m/g" -e "s/\$/${esc}[0m/" "${logo_file}")
    if [ "${got}" != "${want}" ]; then
        echo "FAIL: nexus specs does not show ${logo_file} as it is, in its colours"
        echo "--- the file, colour marks taken out:"
        sed -e 's/\$[12]//g' "${logo_file}"
        echo "--- nexus specs, colour codes taken out:"
        printf '%s\n' "${got}" | sed -e "s/${esc}\[[0-9;]*m//g"
        return 1
    fi
    if [ "$(printf '%s\n' "${got}" | sed -e "s/${esc}\[[0-9;]*m//g")" != "$(sed -e 's/\$[12]//g' "${logo_file}")" ]; then
        echo "FAIL: the characters differ from ${logo_file}"
        return 1
    fi
    return 0
}

if [ "${self_test}" -eq 1 ]; then
    work=$(mktemp -d)
    trap 'rm -rf "${work}"' EXIT
    # The middle node moved one column: the kind of drift that went unseen.
    sed -e 's/^\$2|         \$1o\$2         |$/$2|        $1o$2          |/' "${logo}" > "${work}/changed.txt"
    if cmp -s "${logo}" "${work}/changed.txt"; then
        echo "FAIL: self-test could not change the logo (its middle line is not as expected)"
        exit 1
    fi
    if check "${work}/changed.txt" > /dev/null; then
        echo "FAIL: self-test: a logo that differs from the one specs shows was not noticed"
        exit 1
    fi
    echo "PASS: self-test: a one-column change is noticed"
    exit 0
fi

check "${logo}" || exit 1
echo "PASS: nexus specs shows ${logo} character for character, nodes ESC[36m, lines ESC[37m"
