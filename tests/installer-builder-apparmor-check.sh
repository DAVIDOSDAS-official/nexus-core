#!/usr/bin/env bash
#
# The builder's own AppArmor profile: used only where the host enforces
# bwrap-userns-restrict, and narrow in what it is.
#
#     tests/installer-builder-apparmor-check.sh <source dir>
#
# 0.2.31: on Pop!_OS 26.04, Ubuntu's bwrap-userns-restrict reached
# /usr/bin/bwrap inside the privileged builder container and osbuild
# lost its capabilities (7 Dec: "mount: /run/osbuild/tree/dev:
# permission denied"; kernel: profile="unpriv_bwrap" comm="mount"
# sys_admin). What this pins down:
#   - detection: "needed" only when the host has bwrap or unpriv_bwrap
#     loaded; not with other profiles, not without AppArmor;
#   - the profile: named nexus-iso-builder, attaches to no path, keeps
#     every program it starts in itself (ix), has no transition to any
#     other profile and no deny rule; it compiles (apparmor_parser -Q,
#     no kernel load) where apparmor_parser exists;
#   - nothing in image/ hands apparmor_parser any other file, and no
#     script names a host profile to change (bwrap-userns-restrict,
#     unpriv_bwrap) except to detect it.
# build-installer.sh's use of it (load, --security-opt, removal also on
# failure or when stopped) is in installer-builder-exit-check.sh.
set -u
SRC="${1:-}"
AA="${SRC}/image/installer/apparmor-builder.sh"
PROFILE="${SRC}/image/apparmor/nexus-iso-builder"
if [ ! -f "${AA}" ] || [ ! -f "${PROFILE}" ]; then
    echo "Use: $0 <source dir>" >&2
    exit 2
fi

WORK="$(mktemp -d)"
trap 'rm -rf "${WORK}"' EXIT

failures=0
fail() { echo "FAILED: $1"; failures=$((failures + 1)); }
pass() { echo "ok: $1"; }

# 1. Detection.
needed() { NEXUS_APPARMOR_POLICY="$1" bash "${AA}" needed; }
mkdir -p "${WORK}/pop2604" "${WORK}/bwraponly" "${WORK}/ubuntu2404"
touch "${WORK}/pop2604/bwrap.16" "${WORK}/pop2604/unpriv_bwrap.17" "${WORK}/pop2604/podman.86"
touch "${WORK}/bwraponly/bwrap.3"
touch "${WORK}/ubuntu2404/podman.12" "${WORK}/ubuntu2404/crun.9" "${WORK}/ubuntu2404/unprivileged_userns.4"
needed "${WORK}/pop2604" && pass "Pop!_OS 26.04 (bwrap, unpriv_bwrap loaded): needed" \
    || fail "Pop!_OS 26.04: not detected"
needed "${WORK}/bwraponly" && pass "only bwrap loaded: needed" \
    || fail "only bwrap loaded: not detected"
needed "${WORK}/ubuntu2404" && fail "Ubuntu 24.04 profiles (podman, crun, unprivileged_userns): wrongly needed" \
    || pass "Ubuntu 24.04 profiles (podman, crun, unprivileged_userns): not needed"
needed "${WORK}/no-such-dir" && fail "no AppArmor: wrongly needed" \
    || pass "no AppArmor: not needed"
[ "$(bash "${AA}" name)" = nexus-iso-builder ] && pass "name: nexus-iso-builder" \
    || fail "name: $(bash "${AA}" name)"
bash "${AA}" bogus > /dev/null 2>&1; [ $? = 2 ] && pass "unknown command: exit 2" \
    || fail "unknown command: not exit 2"

# 2. The profile.
rules="$(grep -vE '^[[:space:]]*(#|$)' "${PROFILE}")"
if grep -qxE 'profile nexus-iso-builder flags=\(attach_disconnected,mediate_deleted\) \{' <<< "${rules}" \
        && [ "$(grep -c '^profile ' <<< "${rules}")" = 1 ]; then
    pass "one profile, nexus-iso-builder, attached to no path"
else
    fail "profile header: $(grep '^profile' <<< "${rules}")"
fi
if grep -qxF '  allow file ix /{**,},' <<< "${rules}"; then
    pass "every program started inside stays in it (ix)"
else
    fail "no 'allow file ix /{**,},'"
fi
if grep -qE '(^|[[:space:]])(p|c|u|P|C|U)i?x([[:space:],]|$)|->|deny' <<< "${rules}"; then
    fail "has a transition to another profile or a deny rule: $(grep -E '(p|c|u|P|C|U)i?x|->|deny' <<< "${rules}")"
else
    pass "no transition to another profile, no deny rule"
fi
if command -v apparmor_parser > /dev/null 2>&1; then
    if apparmor_parser -Q -K -S "${PROFILE}" > /dev/null 2> "${WORK}/err"; then
        pass "compiles with $(apparmor_parser --version | head -1)"
    else
        fail "does not compile: $(cat "${WORK}/err")"
    fi
else
    echo "note: no apparmor_parser here; compile check not run"
fi

# 3. Nothing else is handed to apparmor_parser; host profiles are only
#    looked at.
calls="$(grep -rhn 'apparmor_parser -[a-zA-Z]' "${SRC}/image" | grep -v '^\s*#')"
others="$(grep -vE 'apparmor_parser -[rR] "\$\{PROFILE_FILE\}"|apparmor_parser -R \$\{ROOT\}/image/apparmor/nexus-iso-builder' <<< "${calls}" | grep -vE '^[0-9]+:\s*#')"
if [ -z "${others}" ]; then
    pass "apparmor_parser is only ever given image/apparmor/nexus-iso-builder"
else
    fail "apparmor_parser given something else: ${others}"
fi
if grep -rn 'bwrap-userns-restrict\|unpriv_bwrap' "${SRC}/image" --include='*.sh' \
        | grep -vE ':[0-9]+:\s*#|:[0-9]+:\s*echo' | grep -v 'unpriv_bwrap\.\*' | grep -q .; then
    fail "a script does more with a host profile than detect it"
else
    pass "host profiles are only detected, never changed"
fi

if [ "${failures}" -ne 0 ]; then
    echo "${failures} failed"
    exit 1
fi
echo "All passed."
