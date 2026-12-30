#!/usr/bin/env bash
#
# Power & Battery always in the panel on a computer with a battery
# (0.2.43). Plasma hides it behind the small arrow when the battery is
# full, so on a charged laptop there was no battery to be seen.
#
#     battery-in-panel.sh /usr/share/plasma/layout-templates/org.kde.plasma.desktop.defaultPanel/contents/layout.js
#
# Changes Plasma's own script for the default panel, at image build.
# Plasma runs that script only when it makes a new panel: for an account
# without one. An account that has its panel keeps it as it is. The
# setting is the ordinary one (System Tray Settings > Entries), so each
# person can change it back.
#
# Stops the build when Plasma's script no longer has the line this
# changes, instead of quietly doing nothing.

set -eu

layout="${1:?needs the path of layout.js of the default panel}"
line='panel.addWidget("org.kde.plasma.systemtray")'

if grep -q 'nexusTray' "${layout}"; then
    echo "Already done: ${layout}"
    exit 0
fi
if [ "$(grep -cxF "${line}" "${layout}")" -ne 1 ]; then
    echo "Plasma's default panel changed: ${layout} has no single line ${line}" >&2
    exit 1
fi

new="$(mktemp)"
trap 'rm -f "${new}"' EXIT
while IFS= read -r text || [ -n "${text}" ]; do
    if [ "${text}" != "${line}" ]; then
        printf '%s\n' "${text}"
        continue
    fi
    cat <<'JS'
// Nexus: with a battery, Power & Battery is always shown, not only
// while charging or discharging. The names a laptop's own battery has
// in Linux; a mouse's or headset's battery has other ones.
const nexusTray = panel.addWidget("org.kde.plasma.systemtray")
if (["BAT", "BAT0", "BAT1", "BAT2", "BATT", "BATC", "CMB0", "CMB1"].some(
        name => fileExists("/sys/class/power_supply/" + name))) {
    nexusTray.currentConfigGroup = ["General"]
    nexusTray.writeConfig("shownItems", ["org.kde.plasma.battery"])
}
JS
done < "${layout}" > "${new}"
# Written into the file, so its owner and mode stay.
cat "${new}" > "${layout}"
echo "Power & Battery always shown on computers with a battery: ${layout}"
