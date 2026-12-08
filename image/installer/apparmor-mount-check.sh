#!/usr/bin/env bash
#
# Check the builder's AppArmor profile on this machine (needs sudo).
#
#     ./image/installer/apparmor-mount-check.sh
#
# 0.2.31. Repeats the 3-case mount test of 7 Dec inside the pinned
# bootc-image-builder, the way build-installer.sh runs it on a host
# that enforces bwrap-userns-restrict:
#   1. mount directly                       (was OK)
#   2. mount inside /usr/bin/bwrap          (FAILED: unpriv_bwrap)
#   3. mount inside a copy of bwrap         (was OK: no path match)
# Under image/apparmor/nexus-iso-builder all three must be OK, and the
# container must really be running under that profile. Loads the
# profile, removes it again at the end (also on failure); changes no
# other AppArmor rule. Prints PASSED or FAILED and exits 0 or 1.
set -uo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
AARMOR="${ROOT}/image/installer/apparmor-builder.sh"
BUILDER="$(sed -n 's/^BUILDER="\(.*\)"$/\1/p' "${ROOT}/image/build-installer.sh")"
NAME="$(bash "${AARMOR}" name)"

if [ -z "${BUILDER}" ]; then
    echo "Could not read the builder's name from build-installer.sh." >&2
    exit 1
fi
if ! bash "${AARMOR}" needed; then
    echo "This system does not enforce bwrap-userns-restrict, so"
    echo "build-installer.sh does not use the profile here. Nothing to check."
    exit 0
fi

echo "Loading ${NAME} (removed again at the end)."
bash "${AARMOR}" load || { echo "FAILED: could not load the profile." >&2; exit 1; }
trap 'bash "${AARMOR}" unload && echo "Removed ${NAME}."' EXIT

OUT="$(sudo podman run --rm --security-opt "apparmor=${NAME}" --privileged \
    --entrypoint sh "${BUILDER}" -c '
  echo "label: $(cat /proc/self/attr/current)"
  echo "label inside bwrap: $(bwrap --bind / / -- cat /proc/self/attr/current)"
  mkdir -p /tmp/a /tmp/b /tmp/c
  mount --rbind --make-rprivate /dev /tmp/a && echo "1 plain:          mount OK" || echo "1 plain:          mount FAILED"
  bwrap --bind / / -- mount --rbind --make-rprivate /dev /tmp/b && echo "2 /usr/bin/bwrap: mount OK" || echo "2 /usr/bin/bwrap: mount FAILED"
  cp /usr/bin/bwrap /tmp/bw
  /tmp/bw --bind / / -- mount --rbind --make-rprivate /dev /tmp/c && echo "3 copied bwrap:   mount OK" || echo "3 copied bwrap:   mount FAILED"' 2>&1)"
echo "${OUT}"

ok=yes
echo "${OUT}" | grep -q "^label: ${NAME} " || { echo "Not running under ${NAME}."; ok=no; }
echo "${OUT}" | grep -q "^label inside bwrap: ${NAME} " || { echo "bwrap left ${NAME}."; ok=no; }
[ "$(echo "${OUT}" | grep -c 'mount OK$')" = 3 ] || ok=no

if [ "${ok}" = yes ]; then
    echo "PASSED: all three mounts work under ${NAME}."
    exit 0
fi
echo "FAILED. Recent AppArmor denials:"
sudo journalctl -k --since "-2min" --no-pager | grep 'apparmor="DENIED"' | tail -5
exit 1
