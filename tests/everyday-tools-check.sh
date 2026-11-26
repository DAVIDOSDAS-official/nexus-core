#!/usr/bin/env bash
#
# The everyday tools and defaults found missing on the Acer stay in
# the image (0.2.15, 25 Nov 2026).
#
#     tests/everyday-tools-check.sh <source tree>
#     tests/everyday-tools-check.sh --self-test <source tree>
#
# What it pins down:
#   - rsync and parted are installed by the Containerfile and checked
#     with rpm -q (a copy failed with "rsync: command not found";
#     `sudo parted` was "command not found");
#   - /etc/profile.d/nexus-prompt.sh and /etc/xdg/spectaclerc are
#     copied into the image;
#   - Spectacle's defaults: whole screen, saved, copied, to
#     ~/Pictures/Screenshots;
#   - the KDE edition asks for a disk manager, resolved on Fedora to
#     KDE Partition Manager, and the generated KDE list has it.
#
# --self-test takes each of those out of a copy of the tree and
# requires this check to notice.
set -u

check() {
    local root="$1" problems=0
    local cf="${root}/image/Containerfile"

    # Each instruction on one line, comments out.
    local text
    text="$(sed -e 's/[[:space:]]#.*$//' -e '/^[[:space:]]*#/d' "${cf}" |
        awk '/\\[[:space:]]*$/ { sub(/\\[[:space:]]*$/, " "); line = line $0; next }
             { print line $0; line = "" }')"

    for name in rsync parted; do
        printf '%s\n' "${text}" | grep -E "^RUN .*dnf install .*[[:space:]]${name}[[:space:]].*rpm -q[^&]*[[:space:]]${name}([[:space:]]|$)" > /dev/null ||
            { echo "MISSING: ${name} is not installed and checked with rpm -q"; problems=$((problems + 1)); }
    done

    printf '%s\n' "${text}" | grep -qx 'COPY image/prompt/nexus-prompt.sh /etc/profile.d/nexus-prompt.sh' ||
        { echo "MISSING: the prompt is not copied to /etc/profile.d"; problems=$((problems + 1)); }
    printf '%s\n' "${text}" | grep -qx 'COPY image/spectacle/spectaclerc /etc/xdg/spectaclerc' ||
        { echo "MISSING: Spectacle's defaults are not copied to /etc/xdg"; problems=$((problems + 1)); }

    local rc="${root}/image/spectacle/spectaclerc"
    for line in 'launchAction=TakeFullscreenScreenshot' 'autoSaveImage=true' \
                'clipboardGroup=PostScreenshotCopyImage' \
                'imageSaveLocation[$e]=file://$HOME/Pictures/Screenshots'; do
        grep -qxF "${line}" "${rc}" 2>/dev/null ||
            { echo "MISSING: spectaclerc lacks ${line}"; problems=$((problems + 1)); }
    done

    local kde="${root}/components/profiles/kde.profile"
    sed -n '/^Requires:/,/^[A-Z#]/p' "${kde}" | grep -qE '(^|[ ,])disk-manager,?$' ||
        { echo "MISSING: the KDE profile does not require disk-manager"; problems=$((problems + 1)); }
    grep -qE '^ disk-manager=kde-partitionmanager,?$' "${kde}" ||
        { echo "MISSING: the KDE profile does not prefer kde-partitionmanager"; problems=$((problems + 1)); }
    grep -A1 -x 'Capability: disk-manager' "${root}/components/aliases/rpm.aliases" |
        grep -q '^Resolves-To: kde-partitionmanager' ||
        { echo "MISSING: on Fedora disk-manager does not resolve to kde-partitionmanager first"; problems=$((problems + 1)); }
    grep -qE '^kde-partitionmanager[[:space:]]+# disk-manager$' "${root}/image/generated/kde.rpm.list" ||
        { echo "MISSING: the generated KDE list has no kde-partitionmanager"; problems=$((problems + 1)); }

    return "${problems}"
}

if [ "${1:-}" = "--self-test" ]; then
    ROOT="${2:-}"
    [ -d "${ROOT}" ] || { echo "Use: $0 --self-test <source tree>" >&2; exit 2; }
    check "${ROOT}" > /dev/null || { echo "FAILED: the real tree does not pass"; exit 1; }
    WORK="$(mktemp -d)"
    trap 'rm -rf "${WORK}"' EXIT
    failures=0
    # name | file | sed expression that breaks it | what must be said
    while IFS='|' read -r name file expr expect; do
        rm -rf "${WORK}/t"; mkdir -p "${WORK}/t/image/prompt" "${WORK}/t/image/spectacle" \
            "${WORK}/t/image/generated" "${WORK}/t/components/profiles" "${WORK}/t/components/aliases"
        for f in image/Containerfile image/spectacle/spectaclerc components/profiles/kde.profile \
                 components/aliases/rpm.aliases image/generated/kde.rpm.list; do
            cp "${ROOT}/${f}" "${WORK}/t/${f}"
        done
        sed -i "${expr}" "${WORK}/t/${file}"
        if ! check "${WORK}/t" | grep -q "${expect}"; then
            echo "FAILED: ${name} was not caught"
            failures=$((failures + 1))
        fi
    done <<'BREAKS'
rsync left out|image/Containerfile|s/^        rsync \\$//|rsync is not installed
parted not checked|image/Containerfile|s/rpm -q rsync parted/rpm -q rsync/|parted is not installed
prompt not copied|image/Containerfile|/nexus-prompt.sh \/etc\/profile.d/d|prompt is not copied
spectaclerc not copied|image/Containerfile|/spectaclerc \/etc\/xdg\/spectaclerc/d|Spectacle's defaults are not copied
no clipboard copy|image/spectacle/spectaclerc|s/PostScreenshotCopyImage/PostScreenshotDoNothing/|clipboardGroup
no disk manager|components/profiles/kde.profile|s/^ disk-manager$//|does not require disk-manager
not in the list|image/generated/kde.rpm.list|/kde-partitionmanager/d|generated KDE list
BREAKS
    [ "${failures}" -eq 0 ] && echo "All 7 planted removals were caught."
    exit "${failures}"
fi

ROOT="${1:-}"
[ -d "${ROOT}" ] || { echo "Use: $0 <source tree>" >&2; exit 2; }
if check "${ROOT}"; then
    echo "rsync, parted, the prompt, Spectacle's defaults and the disk manager are in."
    exit 0
fi
exit 1
