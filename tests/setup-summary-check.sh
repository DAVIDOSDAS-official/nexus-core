#!/usr/bin/env bash
#
# On the image, the install and setup summaries count rpm-ostree's
# checked list, not Nexus's own plan (0.2.24, the Acer, 30 Nov: setup
# said "New 168 packages, Download 141 MB, On disk about 512 MB";
# rpm-ostree layered 14 packages, 19.6 MB).
#
#     tests/setup-summary-check.sh <source tree>
#
# The counting itself is unit-tested (CheckedPlanSize.*). This pins
# down that the CLI uses it: an image needs /run/ostree-booted and
# rpm-ostree, which no test here can fake as an ordinary user.
set -u
ROOT="${1:-}"
SRC="${ROOT}/cli/src/install.cpp"
[ -f "${SRC}" ] || { echo "Use: $0 <source tree>" >&2; exit 2; }
problems=0

# The layered (setup) function, from its signature to the next one.
layered="$(awk '/^int commandInstallLayered\(/ {on=1} on {print} on && /^}/ {exit}' "${SRC}")"
[ -n "${layered}" ] || { echo "MISSING: commandInstallLayered not found"; exit 1; }

printf '%s\n' "${layered}" | grep -q "in Nexus's plan, counting what they need" &&
    { echo "WRONG: setup still prints Nexus's own count"; problems=$((problems + 1)); }
printf '%s\n' "${layered}" | grep -q 'sizeCheckedPlan(layer, universe)' ||
    { echo "MISSING: setup does not size rpm-ostree's checked list"; problems=$((problems + 1)); }
printf '%s\n' "${layered}" | grep -q 'describeUncheckedPlan()' ||
    { echo "MISSING: setup has no line for an unchecked plan"; problems=$((problems + 1)); }

# Single installs: Nexus's count only off the image.
grep -q 'if (!imageBased) {' "${SRC}" && grep -q 'if (!imageBased && download > 0)' "${SRC}" ||
    { echo "WRONG: install prints Nexus's own count on the image"; problems=$((problems + 1)); }
[ "$(grep -c 'sizeCheckedPlan(layer, universe)' "${SRC}")" -ge 2 ] ||
    { echo "MISSING: install does not size rpm-ostree's checked list"; problems=$((problems + 1)); }

[ "${problems}" -eq 0 ] || exit 1
echo "PASS: on the image, install and setup count and size rpm-ostree's checked list"
