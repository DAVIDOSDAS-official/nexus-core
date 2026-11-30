#!/usr/bin/env bash
#
# In a built KDE image, Print Screen opens Spectacle's chooser and saves
# and copies what is taken (0.2.24, the Acer, 30 Nov: Print took the
# whole screen at once; David wants the chooser, as on Pop!_OS).
#
#     tests/spectacle-image-check.sh <image>
#
# Needs podman and a built KDE image, so it is not part of ctest; the
# source side is in everyday-tools-check.sh. What it checks, in the
# image itself:
#   - every key in /etc/xdg/spectaclerc is one Spectacle's own
#     spectacle.kcfg declares, and every enum value one of its choices
#     (a misspelt key is silently ignored by Spectacle);
#   - Print runs plain `spectacle`, so launchAction decides;
#   - what Spectacle reads, through KDE's own kreadconfig6, for a new
#     user: launchAction TakeRectangularScreenshot, autoSaveImage true,
#     clipboardGroup PostScreenshotCopyImage, saved under
#     ~/Pictures/Screenshots.
set -u
IMAGE="${1:-}"
[ -n "${IMAGE}" ] || { echo "Use: $0 <image>" >&2; exit 2; }

out="$(podman run --rm "${IMAGE}" bash -c '
    kcfg=/usr/share/config.kcfg/spectacle.kcfg
    rc=/etc/xdg/spectaclerc
    echo "version $(rpm -q spectacle)"
    group=""
    while IFS= read -r line; do
        case "${line}" in ""|"#"*) continue ;; "["*"]") group="${line#[}"; group="${group%]}"; continue ;; esac
        key="${line%%=*}"; key="${key%%\[*}"; value="${line#*=}"
        entry="$(sed -n "/<group name=\"${group}\">/,/<\/group>/p" "${kcfg}" |
            sed -n "/<entry name=\"${key}\"/,/<\/entry>/p")"
        if [ -z "${entry}" ]; then echo "UNKNOWN-KEY ${group}/${key}"; continue; fi
        if printf "%s\n" "${entry}" | grep -q "type=\"Enum\"" &&
           ! printf "%s\n" "${entry}" | grep -q "<choice name=\"${value}\">"; then
            echo "UNKNOWN-VALUE ${group}/${key}=${value}"
        fi
    done < "${rc}"
    grep -A8 "^\[Desktop Entry\]" /usr/share/kglobalaccel/org.kde.spectacle.desktop > /dev/null
    awk "/^\[Desktop Entry\]/{on=1;next} /^\[/{on=0} on && /^(Exec|X-KDE-Shortcuts)=/" \
        /usr/share/kglobalaccel/org.kde.spectacle.desktop | sed "s/^/MAIN /"
    export HOME=$(mktemp -d)
    echo "READ launchAction=$(kreadconfig6 --file spectaclerc --group General --key launchAction)"
    echo "READ autoSaveImage=$(kreadconfig6 --file spectaclerc --group General --key autoSaveImage)"
    echo "READ clipboardGroup=$(kreadconfig6 --file spectaclerc --group General --key clipboardGroup)"
    echo "READ imageSaveLocation=$(kreadconfig6 --file spectaclerc --group ImageSave --key imageSaveLocation | sed "s|${HOME}|~|")"
' 2>&1)"
printf '%s\n' "${out}"

problems=0
want() { printf '%s\n' "${out}" | grep -qxF "$1" || { echo "WRONG: expected \"$1\""; problems=$((problems + 1)); }; }
printf '%s\n' "${out}" | grep -E '^UNKNOWN-' && problems=$((problems + 1))
want 'MAIN Exec=/usr/bin/spectacle'
printf '%s\n' "${out}" | grep -qE '^MAIN X-KDE-Shortcuts=(.*,)?Print(,|$)' ||
    { echo "WRONG: Print does not run plain spectacle"; problems=$((problems + 1)); }
want 'READ launchAction=TakeRectangularScreenshot'
want 'READ autoSaveImage=true'
want 'READ clipboardGroup=PostScreenshotCopyImage'
want 'READ imageSaveLocation=file://~/Pictures/Screenshots'

[ "${problems}" -eq 0 ] || { echo "FAILED: ${problems} problem(s) in ${IMAGE}"; exit 1; }
echo "PASS: ${IMAGE}: Print opens Spectacle's chooser; saved to ~/Pictures/Screenshots and copied"
