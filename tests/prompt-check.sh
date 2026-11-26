#!/usr/bin/env bash
#
# /etc/profile.d/nexus-prompt.sh sets the readable prompt only where it
# should (0.2.15, the Acer: Fedora's default prompt was unreadable).
#
#     tests/prompt-check.sh image/prompt/nexus-prompt.sh
#
# What it pins down, each in a fresh bash:
#   - interactive bash with Fedora's default PS1 gets David's prompt,
#     byte for byte;
#   - so does one with bash's own default (`\s-\v\$ `);
#   - a PS1 the person set is left alone;
#   - a non-interactive shell (a script) is left alone;
#   - sh (dash here, or bash as sh) sourcing it gets no error and no PS1;
#   - a PS1 in ~/.bashrc, which runs after /etc/bashrc and so after
#     this, wins (the order Fedora's /etc/bashrc gives; checked in a
#     fedora:44 container on 26 Nov).
set -u
SCRIPT="${1:-}"
if [ ! -f "${SCRIPT}" ]; then
    echo "Use: $0 <nexus-prompt.sh>" >&2
    exit 2
fi
SCRIPT="$(cd "$(dirname "${SCRIPT}")" && pwd)/$(basename "${SCRIPT}")"

# What David uses (the Preview 4 brief), exactly.
WANT='\n\[\e[1;36m\]\u@\h\[\e[0m\] \[\e[1;34m\]\w\[\e[0m\]\n\[\e[1;32m\]❯\[\e[0m\] '
FEDORA='[\u@\h \W]\$ '

failures=0
fail() { echo "FAILED: $1"; echo "    got: $2"; failures=$((failures + 1)); }

# PS1 after sourcing, in a fresh interactive bash with no rc files.
interactive() {
    PS1_START="$1" bash --norc --noprofile -i -c \
        'PS1="$PS1_START"; . "$0"; printf "%s" "$PS1"' "${SCRIPT}" 2>/dev/null
}

got="$(interactive "${FEDORA}")"
[ "${got}" = "${WANT}" ] || fail "Fedora's default PS1 is not replaced with David's prompt" "${got}"

got="$(interactive '\s-\v\$ ')"
[ "${got}" = "${WANT}" ] || fail "bash's own default PS1 is not replaced" "${got}"

got="$(interactive 'mine> ')"
[ "${got}" = 'mine> ' ] || fail "a PS1 the person set is changed" "${got}"

got="$(PS1_START="${FEDORA}" bash --norc --noprofile -c \
    'PS1="$PS1_START"; . "$0"; printf "%s" "$PS1"' "${SCRIPT}" 2>&1)"
[ "${got}" = "${FEDORA}" ] || fail "a non-interactive shell's PS1 is changed" "${got}"

for shell in sh dash; do
    command -v "${shell}" > /dev/null || continue
    # -i without a terminal makes dash say "can't access tty; job
    # control turned off": its own line, not the script's.
    got="$(PS1="${FEDORA}" "${shell}" -i -c '. "$0"; printf "%s|" "$PS1"' "${SCRIPT}" 2>&1 |
        grep -v "job control turned off")"
    [ "${got}" = "${FEDORA}|" ] || fail "${shell} sourcing it gets an error or a new PS1" "${got}"
done

# ~/.bashrc's own PS1, set after /etc/bashrc (and so after this).
HOME_DIR="$(mktemp -d)"
trap 'rm -rf "${HOME_DIR}"' EXIT
printf 'PS1=%q\n. %q\nPS1="mine> "\n' "${FEDORA}" "${SCRIPT}" > "${HOME_DIR}/.bashrc"
got="$(HOME="${HOME_DIR}" bash --rcfile "${HOME_DIR}/.bashrc" -i -c 'printf "%s" "$PS1"' 2>/dev/null)"
[ "${got}" = 'mine> ' ] || fail "a PS1 in ~/.bashrc does not win" "${got}"

if [ "${failures}" -ne 0 ]; then
    echo "${failures} problem(s)."
    exit 1
fi
echo "The prompt is set only for interactive bash with a default PS1."
