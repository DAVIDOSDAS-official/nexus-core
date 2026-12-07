#!/usr/bin/env bash
#
# The builder container's own AppArmor profile (0.2.31).
#
#     apparmor-builder.sh needed    exit 0 if this host needs it
#     apparmor-builder.sh load      load it (sudo)
#     apparmor-builder.sh unload    remove it (sudo)
#
# Needed only where the host enforces Ubuntu's bwrap-userns-restrict
# (its profiles "bwrap" and "unpriv_bwrap" are loaded): there, osbuild's
# bwrap inside the privileged builder container loses every capability
# (7 Dec, Pop!_OS 26.04). Ubuntu 24.04 (CI) and hosts without AppArmor
# do not have it, and nothing changes for them.
#
# The profile is image/apparmor/nexus-iso-builder; see its comments for
# what it allows and why that is no more than the container already
# has. This never touches bwrap-userns-restrict or any other profile.
#
# NEXUS_APPARMOR_POLICY: the folder listing loaded profiles (default
# the kernel's own); tests point it elsewhere.
set -uo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
PROFILE_FILE="${ROOT}/image/apparmor/nexus-iso-builder"
PROFILE_NAME="nexus-iso-builder"
POLICY="${NEXUS_APPARMOR_POLICY:-/sys/kernel/security/apparmor/policy/profiles}"

# Loaded profiles appear there as <name>.<number> (readable without root).
host_restricts_bwrap() {
    local entry
    for entry in "${POLICY}"/unpriv_bwrap.* "${POLICY}"/bwrap.*; do
        [ -e "${entry}" ] && return 0
    done
    return 1
}

case "${1:-}" in
    needed)
        host_restricts_bwrap ;;
    load)
        if [ ! -f "${PROFILE_FILE}" ]; then
            echo "apparmor-builder: ${PROFILE_FILE} is missing." >&2
            exit 1
        fi
        sudo apparmor_parser -r "${PROFILE_FILE}" ;;
    unload)
        sudo apparmor_parser -R "${PROFILE_FILE}" ;;
    name)
        echo "${PROFILE_NAME}" ;;
    *)
        echo "Use: $0 needed|load|unload|name" >&2
        exit 2 ;;
esac
