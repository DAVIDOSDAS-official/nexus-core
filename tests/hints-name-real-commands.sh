#!/usr/bin/env bash
# Commands are named by the name `nexus --help` lists (0.2.26).
#
#   1. Every "see: nexus ..." and "try: nexus ..." hint in cli/src and
#      system/src names a command nexus accepts (kCommands in main.cpp)
#      by its documented name: `nexus security` said "see: nexus
#      secure-boot", a second name that works but is not the one
#      README and --help use.
#   2. Every command the `nexus help` page lists in its column (lines
#      "  nexus <command>" in guide.cpp) uses that name too: the page
#      listed `secure-boot` while --help and README said `secureboot`.
#
# The documented names are the "    nexus <command>" lines of --help in
# main.cpp. Second names (secure-boot, cybersecurity) still work and may
# be mentioned in prose; they are not what hints or the list point to.
#
#   hints-name-real-commands.sh <source-dir>
#   hints-name-real-commands.sh --self-test <source-dir>
#     plants a hint naming no command, a hint using a second name, and
#     a help-page line using a second name; each must fail.
set -uo pipefail

self_test=0
if [ "${1:-}" = "--self-test" ]; then
    self_test=1
    shift
fi
src="$1"

check() {
    local main="$1" guide="$2"; shift 2
    local commands documented hints listed bad=0 count=0 hint command line
    commands=$(awk '/kCommands = \{/,/\};/' "${main}" | grep -o '"[a-z-]*"' | tr -d '"')
    [ -n "${commands}" ] || { echo "FAIL: no command list found in ${main}"; return 1; }
    documented=$(grep -oE '<< "    nexus [a-z-]+' "${main}" | awk '{print $4}' | sort -u)
    [ -n "${documented}" ] || { echo "FAIL: no --help command lines found in ${main}"; return 1; }

    hints=$(grep -rnoiE "\b(see|try):? +[\`']?(sudo +)?nexus +[a-z][a-z-]*" "$@" || true)
    while IFS= read -r hint; do
        [ -n "${hint}" ] || continue
        count=$((count + 1))
        command="${hint##* }"
        if ! printf '%s\n' "${commands}" | grep -qx -- "${command}"; then
            echo "FAIL: ${hint%%:*}: the hint names \"nexus ${command}\", which is not a command"
            bad=1
        elif ! printf '%s\n' "${documented}" | grep -qx -- "${command}"; then
            echo "FAIL: ${hint%%:*}: the hint names \"nexus ${command}\", a second name; nexus --help does not list it"
            bad=1
        fi
    done <<< "${hints}"
    [ "${count}" -gt 0 ] || { echo "FAIL: no hints found (has the wording changed?)"; bad=1; }

    listed=$(grep -noE '^ {2}(sudo )?nexus [a-z][a-z-]*' "${guide}" || true)
    [ -n "${listed}" ] || { echo "FAIL: no command lines found in ${guide}"; bad=1; }
    while IFS= read -r line; do
        [ -n "${line}" ] || continue
        command="${line##* }"
        if ! printf '%s\n' "${documented}" | grep -qx -- "${command}"; then
            echo "FAIL: ${guide}:${line%%:*}: nexus help lists \"nexus ${command}\"; nexus --help does not name it so"
            bad=1
        fi
    done <<< "${listed}"

    [ "${bad}" -eq 0 ] || return 1
    echo "PASS: all ${count} \"see:\"/\"try:\" hints and every command nexus help lists use the names nexus --help lists"
}

main="${src}/cli/src/main.cpp"
guide="${src}/cli/src/guide.cpp"

if [ "${self_test}" -eq 1 ]; then
    work=$(mktemp -d)
    trap 'rm -rf "${work}"' EXIT
    mkdir "${work}/hints"
    printf '%s\n' 'std::cout << "see: nexus secure-boots\n";' > "${work}/hints/made-up.cpp"
    if check "${main}" "${guide}" "${src}/cli/src" "${src}/system/src" "${work}/hints" > /dev/null; then
        echo "FAIL: self-test: a hint naming no command was not noticed"; exit 1
    fi
    printf '%s\n' 'std::cout << "see: nexus secure-boot\n";' > "${work}/hints/made-up.cpp"
    if check "${main}" "${guide}" "${src}/cli/src" "${src}/system/src" "${work}/hints" > /dev/null; then
        echo "FAIL: self-test: a hint using a second name was not noticed"; exit 1
    fi
    sed 's/^  nexus secureboot   /  nexus secure-boot  /' "${guide}" > "${work}/guide.cpp"
    if cmp -s "${guide}" "${work}/guide.cpp"; then
        echo "FAIL: self-test could not plant the help-page line (the secureboot line is not as expected)"; exit 1
    fi
    if check "${main}" "${work}/guide.cpp" "${src}/cli/src" "${src}/system/src" > /dev/null; then
        echo "FAIL: self-test: nexus help listing a second name was not noticed"; exit 1
    fi
    echo "PASS: self-test: a hint naming no command, a hint using a second name, and a help-page line using one are each noticed"
    exit 0
fi

check "${main}" "${guide}" "${src}/cli/src" "${src}/system/src"
