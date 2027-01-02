#!/usr/bin/env bash
#
# image/plasma/battery-in-panel.sh (0.2.43): Power & Battery is always in
# the panel of a new account on a computer with a battery.
#
#     battery-in-panel-check.sh SOURCE_DIR
#
#   - the tray is still added once, and everything else is left as it was;
#   - the setting is written only when a battery is there;
#   - done twice it changes nothing more;
#   - a default panel without the expected line stops the build.
#
# What this cannot verify: Plasma running the script. That was tried in a
# container (docs/HISTORY.md, patch 181).

set -u
script="$1/image/plasma/battery-in-panel.sh"
WORK="$(mktemp -d)"
trap 'rm -rf "${WORK}"' EXIT
bad=0
fail() { echo "FAIL: $1"; bad=1; }

cat > "${WORK}/layout.js" <<'JS'
var panel = new Panel
panel.addWidget("org.kde.plasma.icontasks")
panel.addWidget("org.kde.plasma.systemtray")
panel.addWidget("org.kde.plasma.digitalclock")
JS
cp "${WORK}/layout.js" "${WORK}/before.js"
bash "${script}" "${WORK}/layout.js" > /dev/null || fail "it did not run"
[ "$(grep -c 'addWidget("org.kde.plasma.systemtray")' "${WORK}/layout.js")" -eq 1 ] ||
    fail "the tray is not added exactly once"
[ "$(diff "${WORK}/before.js" "${WORK}/layout.js" | grep -c '^<')" -eq 1 ] ||
    fail "more than the tray's line changed"
order="$(grep -o 'icontasks\|systemtray\|shownItems\|digitalclock' "${WORK}/layout.js" | tr '\n' ' ')"
[ "${order}" = "icontasks systemtray shownItems digitalclock " ] || fail "the order is '${order}'"
awk '/fileExists\("\/sys\/class\/power_supply\/"/ {inside=1} /shownItems/ {ok=inside} /^}/ {inside=0} END {exit !ok}' \
    "${WORK}/layout.js" || fail "the setting does not depend on a battery"
grep -q '"BAT0", "BAT1"' "${WORK}/layout.js" || fail "BAT0 and BAT1 are not looked for"

cp "${WORK}/layout.js" "${WORK}/once.js"
bash "${script}" "${WORK}/layout.js" > /dev/null || fail "a second run failed"
cmp -s "${WORK}/once.js" "${WORK}/layout.js" || fail "a second run changed it again"

for broken in 's/systemtray/tray/' 's/^panel.addWidget("org.kde.plasma.systemtray")$/&\n&/'; do
    sed "${broken}" "${WORK}/before.js" > "${WORK}/other.js"
    cp "${WORK}/other.js" "${WORK}/other.before"
    if bash "${script}" "${WORK}/other.js" > /dev/null 2>&1; then
        fail "a panel script it does not know did not stop it (${broken})"
    fi
    cmp -s "${WORK}/other.before" "${WORK}/other.js" || fail "it changed a script it does not know"
done

[ "${bad}" -eq 0 ] && echo "Power & Battery: in new panels when there is a battery, nothing else changed."
exit "${bad}"
