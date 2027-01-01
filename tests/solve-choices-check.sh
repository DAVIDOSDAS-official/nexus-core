#!/usr/bin/env bash
#
# What a person asks for by name is what they get, or it is refused
# (0.2.46, outside review of dfa8b06).
#
#     tests/solve-choices-check.sh build/cli/nexus
#
#   - `nexus solve <capability> --require X` and `--prefer X` hold when
#     the capability is an alias; both were ignored without a word;
#   - a required package that does not exist fails and is named;
#   - a profile's Requires-Exactly holds in `nexus image` and in
#     `nexus profile check`;
#   - `nexus image <name>` puts base under every profile, also one whose
#     own name contains the letters "base".
#
# Reads only files it makes itself, in a scratch folder.
set -u
NEXUS="${1:-}"
if [ -z "${NEXUS}" ] || [ ! -x "${NEXUS}" ]; then
    echo "Use: $0 <path to the nexus program>" >&2
    exit 2
fi
NEXUS="$(cd "$(dirname "${NEXUS}")" && pwd)/$(basename "${NEXUS}")"

WORK="$(mktemp -d)"
trap 'rm -rf "${WORK}"' EXIT
mkdir -p "${WORK}/profiles" "${WORK}/aliases" "${WORK}/lists" "${WORK}/home"

for name in konsole kitty init-tool db-tool; do
    printf 'Package: %s\nStatus: install ok installed\nArchitecture: amd64\nVersion: 1.0\n\n' \
        "${name}" >> "${WORK}/status"
    printf 'Package: %s\nArchitecture: amd64\nVersion: 1.0\nFilename: p/%s.deb\n\n' \
        "${name}" "${name}" >> "${WORK}/lists/test_dists_x_main_binary-amd64_Packages"
done
printf 'Capability: terminal-emulator\nResolves-To: konsole | kitty\n' \
    > "${WORK}/aliases/dpkg.aliases"

profile() { printf '%b' "$2" > "${WORK}/profiles/$1.profile"; }
profile base 'Profile: base\nDescription: The floor\nRequires: init-tool\n'
profile database 'Profile: database\nDescription: Not base\nRequires: db-tool\n'
profile pinned 'Profile: pinned\nDescription: One terminal\nRequires: terminal-emulator\nRequires-Exactly: terminal-emulator=kitty\n'
profile lost 'Profile: lost\nDescription: No such terminal\nRequires: terminal-emulator\nRequires-Exactly: terminal-emulator=foot\n'

OUTPUT="" STATUS=0
run() {
    OUTPUT="$(HOME="${WORK}/home" NEXUS_PROFILES="${WORK}/profiles" \
        NEXUS_ALIASES="${WORK}/aliases" \
        "${NEXUS}" "$@" --dpkg --status "${WORK}/status" \
        --lists "${WORK}/lists" 2>&1)"
    STATUS=$?
}
failures=0
check() {
    # check <what it guarantees> <exit code> <must be there> [<must not>]
    if [ "${STATUS}" -ne "$2" ] ||
       ! printf '%s\n' "${OUTPUT}" | grep -qE -- "$3" ||
       { [ -n "${4:-}" ] && printf '%s\n' "${OUTPUT}" | grep -qE -- "$4"; }; then
        echo "FAILED: $1 (exit ${STATUS}, expected $2)"
        printf '%s\n' "${OUTPUT}" | sed 's/^/        /'
        failures=$((failures + 1))
    fi
}

run solve terminal-emulator --explain
check "without a choice the first alias is taken" 0 '^ +konsole' '^ +kitty'
run solve terminal-emulator --explain --require kitty
check "--require holds for an alias" 0 '^ +kitty' '^ +konsole'
run solve terminal-emulator --explain --prefer kitty
check "--prefer holds for an alias" 0 '^ +kitty' '^ +konsole'
run solve terminal-emulator --require foot
check "a required package that is not there is refused by name" 1 'foot' 'Selected'
run image pinned
check "Requires-Exactly holds in image" 0 '^kitty ' '^konsole '
run image lost
check "image refuses a required package that is not there" 1 'UNRESOLVED: terminal-emulator' '^(kitty|konsole) '
run profile check pinned
check "Requires-Exactly holds in profile check" 0 'met by kitty' 'met by konsole'
run image database
check "base goes under a profile whose name contains it" 0 '^init-tool ' ''
check "and the profile itself is there" 0 '^db-tool ' ''
run image base,database
check "base named by the person is not added twice" 0 'nexus image base,database$' 'base,base'

if [ "${failures}" -ne 0 ]; then
    echo "${failures} check(s) failed."
    exit 1
fi
echo "All choices were obeyed or refused."
