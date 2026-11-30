#!/usr/bin/env bash
#
# fastfetch shows Nexus-CORE, not Fedora (0.2.22, David, 27 Nov).
#
#     tests/fastfetch-check.sh <source tree>                 the files (ctest)
#     tests/fastfetch-check.sh --self-test <source tree>     planted breaks
#     tests/fastfetch-check.sh --image <image> <version>     a built image
#
# Without a config of ours, fastfetch picks its logo from ID= in
# os-release, which is "fedora". What it pins down:
#   - the logo is Nexus-CORE's node-graph N exactly (21x11, plain ASCII;
#     $1 marks the nodes, $2 the lines);
#   - /etc/xdg/fastfetch/config.jsonc points at it as a "file" logo (so
#     the $1/$2 colours are replaced) and prints the OS line from
#     PRETTY_NAME;
#   - the Containerfile installs fastfetch, rpm -q's it, and copies both
#     files there;
#   - nothing runs fastfetch when a terminal opens;
#   - the Disk line is the /var mount, where the user's files are, not
#     fastfetch's default (0.2.24, the Acer: "Disk (/): 30.56 MiB /
#     30.56 MiB (100%)" in red for the read-only composefs root, and a
#     "Disk (/etc)").
# --image runs fastfetch in a built image: the N in teal and white,
# "Nexus-CORE" and the version, and no "Fedora" on the OS line. Then
# again with the root read-only and /var a mount of its own, as on an
# installed machine: no Disk line may be for the read-only root, say
# "Read-only" or say 100%, and "Disk (your files)" must be there.
set -u

LOGO_EXPECTED='o                   o
| \                 |
|   \               |
|     \             |
|       \           |
|         o         |
|           \       |
|             \     |
|               \   |
|                 \ |
o                   o'

check() {
    local root="$1" problems=0
    local logo="${root}/image/fastfetch/nexus-logo.txt"
    local config="${root}/image/fastfetch/config.jsonc"
    local cf="${root}/image/Containerfile"

    if [ "$(sed 's/\$[12]//g' "${logo}" 2>/dev/null)" != "${LOGO_EXPECTED}" ]; then
        echo "WRONG: the logo is not Nexus-CORE's node-graph N"; problems=$((problems + 1))
    fi
    if LC_ALL=C grep -qP '[^\x20-\x7e]' "${logo}" 2>/dev/null; then
        echo "WRONG: the logo is not plain ASCII"; problems=$((problems + 1))
    fi
    grep -q '\$1o' "${logo}" 2>/dev/null && grep -q '^\$2' "${logo}" 2>/dev/null ||
        { echo "MISSING: the logo's colour marks (\$1 nodes, \$2 lines)"; problems=$((problems + 1)); }

    grep -qE '"source": "/usr/share/nexus/fastfetch/nexus-logo.txt"' "${config}" 2>/dev/null ||
        { echo "MISSING: the config does not use the Nexus logo"; problems=$((problems + 1)); }
    grep -qE '"type": "file",?$' "${config}" 2>/dev/null ||
        { echo "MISSING: the logo is not a \"file\" logo (colours would not be replaced)"; problems=$((problems + 1)); }
    grep -qE '"format": "\{pretty-name\} \{arch\}"' "${config}" 2>/dev/null ||
        { echo "MISSING: the OS line is not PRETTY_NAME"; problems=$((problems + 1)); }

    # 0.2.24: one disk module, told to show /var only.
    if grep -qE '^[[:space:]]*"disk",?$' "${config}" 2>/dev/null; then
        echo "WRONG: the plain \"disk\" module shows the read-only root"; problems=$((problems + 1))
    fi
    local disk
    disk="$(awk '/"type": "disk"/ {on=1} on {print} on && /}/ {exit}' "${config}" 2>/dev/null)"
    printf '%s\n' "${disk}" | grep -qE '"folders": "/var",?$' ||
        { echo "MISSING: the Disk line is not the /var mount (the user's files)"; problems=$((problems + 1)); }
    printf '%s\n' "${disk}" | grep -qE '"key": "Disk \(your files\)",?$' ||
        { echo "MISSING: the Disk line is not named \"Disk (your files)\""; problems=$((problems + 1)); }

    local text
    text="$(sed -e 's/[[:space:]]#.*$//' -e '/^[[:space:]]*#/d' "${cf}" |
        awk '/\\[[:space:]]*$/ { sub(/\\[[:space:]]*$/, " "); line = line $0; next }
             { print line $0; line = "" }')"
    printf '%s\n' "${text}" | grep -E '^RUN dnf install .*[[:space:]]fastfetch[[:space:]].*rpm -q fastfetch' > /dev/null ||
        { echo "MISSING: fastfetch is not installed and checked with rpm -q"; problems=$((problems + 1)); }
    printf '%s\n' "${text}" | grep -qx 'COPY image/fastfetch/nexus-logo.txt /usr/share/nexus/fastfetch/nexus-logo.txt' ||
        { echo "MISSING: the logo is not copied into the image"; problems=$((problems + 1)); }
    printf '%s\n' "${text}" | grep -qx 'COPY image/fastfetch/config.jsonc /etc/xdg/fastfetch/config.jsonc' ||
        { echo "MISSING: the config is not copied to /etc/xdg/fastfetch"; problems=$((problems + 1)); }

    # Not on every terminal: nothing the shell reads at start calls it.
    if grep -rlE '(^|[^-/a-z])fastfetch([^-/a-z.]|$)' "${root}/image/prompt" 2>/dev/null | grep -q .; then
        echo "AUTOSTART: the prompt runs fastfetch"; problems=$((problems + 1))
    fi
    if printf '%s\n' "${text}" | grep -E '(profile\.d|bashrc).*fastfetch|fastfetch.*(profile\.d|bashrc)' > /dev/null; then
        echo "AUTOSTART: the Containerfile makes a shell run fastfetch"; problems=$((problems + 1))
    fi

    return "${problems}"
}

image_check() {
    local image="$1" version="$2" problems=0 out plain os
    out="$(podman run --rm -e TERM=xterm-256color "${image}" \
        fastfetch --pipe false 2>/dev/null)" || true
    plain="$(printf '%s\n' "${out}" | sed 's/\x1b\[[0-9;?]*[A-Za-z]//g')"
    printf '%s\n' "${plain}" | head -14

    # The N: its first and middle rows, beside the text.
    printf '%s\n' "${plain}" | grep -qE '^o                   o' ||
        { echo "WRONG: no Nexus logo (top row)"; problems=$((problems + 1)); }
    printf '%s\n' "${plain}" | grep -qE '^\|         o         \|' ||
        { echo "WRONG: no Nexus logo (centre node)"; problems=$((problems + 1)); }
    # Teal nodes, white lines: ESC[36m before an o, ESC[37m before a |.
    printf '%s\n' "${out}" | grep -q $'\x1b\\[36mo' ||
        { echo "WRONG: the nodes are not teal"; problems=$((problems + 1)); }
    printf '%s\n' "${out}" | grep -q $'\x1b\\[37m|' ||
        { echo "WRONG: the lines are not white"; problems=$((problems + 1)); }

    os="$(printf '%s\n' "${plain}" | grep -E 'OS: ' | head -1)"
    echo "OS line: ${os#*OS: }"
    [[ "${os}" == *"Nexus-CORE ${version}"* ]] ||
        { echo "WRONG: the OS line does not say Nexus-CORE ${version}"; problems=$((problems + 1)); }
    [[ "${os}" != *Fedora* && -n "${os}" ]] ||
        { echo "WRONG: the OS line says Fedora, or is missing"; problems=$((problems + 1)); }

    # 0.2.24: as installed, the root is read-only (composefs) and /var
    # is a mount of its own. A container cannot make the root 100% full
    # as composefs is, so any Disk line for the root fails, not only
    # one at 100%.
    local disks
    disks="$(podman run --rm --read-only --tmpfs /var "${image}" \
        fastfetch --logo none --pipe 2>/dev/null | grep -E '^Disk')"
    printf '%s\n' "${disks}"
    printf '%s\n' "${disks}" | grep -qE '^Disk \(/\)|^Disk \(/etc\)' &&
        { echo "WRONG: a Disk line is for the read-only root or /etc"; problems=$((problems + 1)); }
    printf '%s\n' "${disks}" | grep -qiE 'read-only|\(100%\)' &&
        { echo "WRONG: a Disk line is read-only or at 100%"; problems=$((problems + 1)); }
    printf '%s\n' "${disks}" | grep -qE '^Disk \(your files\): ' ||
        { echo "MISSING: no \"Disk (your files)\" line"; problems=$((problems + 1)); }
    return "${problems}"
}

case "${1:-}" in
--image)
    [ -n "${2:-}" ] && [ -n "${3:-}" ] || { echo "Use: $0 --image <image> <version>" >&2; exit 2; }
    image_check "$2" "$3" && echo "PASS: ${2}: the Nexus N in teal and white, Nexus-CORE ${3}, no Fedora on the OS line; the Disk line is the user's files, not the read-only root"
    exit $?
    ;;
--self-test)
    ROOT="${2:-}"
    [ -d "${ROOT}" ] || { echo "Use: $0 --self-test <source tree>" >&2; exit 2; }
    check "${ROOT}" > /dev/null || { echo "FAILED: the real tree does not pass"; exit 1; }
    WORK="$(mktemp -d)"
    trap 'rm -rf "${WORK}"' EXIT
    failures=0
    while IFS='@' read -r name file expr expect; do
        rm -rf "${WORK}/t"; mkdir -p "${WORK}/t/image/fastfetch" "${WORK}/t/image/prompt"
        cp "${ROOT}/image/Containerfile" "${WORK}/t/image/"
        cp "${ROOT}/image/fastfetch/"* "${WORK}/t/image/fastfetch/"
        cp -r "${ROOT}/image/prompt/." "${WORK}/t/image/prompt/"
        if [ "${file}" = NEW ]; then
            printf '%s\n' "${expr}" > "${WORK}/t/image/prompt/autostart.sh"
        else
            sed -i "${expr}" "${WORK}/t/${file}"
        fi
        if ! check "${WORK}/t" | grep -q "${expect}"; then
            echo "FAILED: ${name} was not caught"
            failures=$((failures + 1))
        fi
    done <<'BREAKS'
logo changed@image/fastfetch/nexus-logo.txt@s/|         \$1o\$2         |/|         x         |/@not Nexus-CORE's node-graph N
logo not ASCII@image/fastfetch/nexus-logo.txt@1s/o/●/@not plain ASCII
colours gone@image/fastfetch/nexus-logo.txt@s/\$[12]//g@colour marks
Fedora's logo@image/fastfetch/config.jsonc@s|/usr/share/nexus/fastfetch/nexus-logo.txt|fedora|@does not use the Nexus logo
raw logo@image/fastfetch/config.jsonc@s/"type": "file",/"type": "file-raw",/@not a "file" logo
OS line from NAME VERSION@image/fastfetch/config.jsonc@s/{pretty-name} {arch}/{name} {version}/@not PRETTY_NAME
not installed@image/Containerfile@s/install_weak_deps=False fastfetch/install_weak_deps=False/@not installed and checked
config not copied@image/Containerfile@/config.jsonc \/etc\/xdg\/fastfetch/d@not copied to /etc/xdg
on every terminal@NEW@fastfetch@the prompt runs fastfetch
default disk line@image/fastfetch/config.jsonc@s|"folders": "/var"|"folders": "/"|@not the /var mount
plain disk module@image/fastfetch/config.jsonc@s|^        "battery",|        "disk",\n        "battery",|@plain "disk" module
unnamed disk line@image/fastfetch/config.jsonc@/"key": "Disk (your files)",/d@not named
BREAKS
    [ "${failures}" -eq 0 ] && echo "All 12 planted breaks were caught."
    exit "${failures}"
    ;;
esac

ROOT="${1:-}"
[ -d "${ROOT}" ] || { echo "Use: $0 <source tree>" >&2; exit 2; }
check "${ROOT}" || exit 1
echo "PASS: the Nexus logo, its config and fastfetch are in the image; nothing runs it at login; the Disk line is /var"
