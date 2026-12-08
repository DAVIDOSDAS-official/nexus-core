#!/usr/bin/env bash
#
# The installer config is filled in correctly for a published image
# and for a local (VM test) image, and refused otherwise.
#
#     tests/installer-render-config-check.sh <source dir>
#
# 0.2.29: a localhost build stopped with "The installer config still
# has a placeholder; refusing." (7 Dec, Pop!_OS, f45-kde). The old sed
# left @NEXUS_IMAGE@ in a comment, and would have dropped every %post,
# not only the signing one. What this pins down, on the real
# image/config-installer.toml:
#   - local image: only the signed-updates %post (3 lines) is removed,
#     nothing else changes, every other %post/%pre is still there;
#   - published image: only the bootc switch line changes, and it
#     names the image;
#   - the qcow2 config (no placeholder) passes through unchanged;
#   - refused, with nothing written: a bad image name, a published
#     build whose signing %post is missing, a placeholder left outside
#     a %post (the old comment), two signing blocks, a %post with no
#     %end, a missing config;
#   - self-test: the old sed's output fails the local checks.
set -u
SRC="${1:-}"
SCRIPT="${SRC}/image/installer/render-config.sh"
CONFIG="${SRC}/image/config-installer.toml"
if [ ! -f "${SCRIPT}" ] || [ ! -f "${CONFIG}" ]; then
    echo "Use: $0 <source dir>" >&2
    exit 2
fi

WORK="$(mktemp -d)"
trap 'rm -rf "${WORK}"' EXIT

failures=0
fail() { echo "FAILED: $1"; failures=$((failures + 1)); }
pass() { echo "ok: $1"; }

SIGN='bootc switch --mutate-in-place --enforce-container-sigpolicy --transport registry'
POSTS_IN="$(grep -c '^%post' "${CONFIG}")"

# Checks a local render; prints what is wrong, nothing if it is right.
local_problems() {
    local out="$1"
    grep -q '@NEXUS_IMAGE@' "${out}" && echo "placeholder left"
    grep -qF "${SIGN}" "${out}" && echo "signing line kept"
    [ "$(grep -c '^%post' "${out}")" = "$((POSTS_IN - 1))" ] \
        || echo "%post count $(grep -c '^%post' "${out}"), wanted $((POSTS_IN - 1))"
    local header
    for header in '%post --nochroot' \
                  '%post --interpreter=/usr/bin/python3 --log=/var/log/nexus-install-keyboard.log' \
                  '%post --interpreter=/usr/bin/python3 --log=/var/log/nexus-install-hostname.log' \
                  '%pre --interpreter' '%pre-install'; do
        grep -qF "${header}" "${out}" || echo "lost: ${header}"
    done
    # Exactly the three lines of the signing block are gone, nothing added.
    local removed added
    removed="$(diff "${CONFIG}" "${out}" | grep '^<' | sed 's/^< //')"
    added="$(diff "${CONFIG}" "${out}" | grep -c '^>')"
    [ "${removed}" = "$(printf '%%post --erroronfail\n%s @NEXUS_IMAGE@\n%%end' "${SIGN}")" ] \
        || echo "removed something else: ${removed}"
    [ "${added}" = 0 ] || echo "${added} lines added"
}

# 1. Local image.
if bash "${SCRIPT}" "${CONFIG}" localhost/nexus-os:f45-kde "${WORK}/local.toml" 2> "${WORK}/err"; then
    problems="$(local_problems "${WORK}/local.toml")"
    if [ -z "${problems}" ]; then
        pass "local image: only the signed-updates %post is left out"
    else
        fail "local image: ${problems}"
    fi
else
    fail "local image refused: $(cat "${WORK}/err")"
fi

# 2. Published image.
IMG='ghcr.io/davidosdas-official/nexus-core:kde'
if bash "${SCRIPT}" "${CONFIG}" "${IMG}" "${WORK}/pub.toml" 2> "${WORK}/err"; then
    changed="$(diff "${CONFIG}" "${WORK}/pub.toml" | grep -c '^[<>]')"
    if [ "${changed}" = 2 ] && grep -qxF "${SIGN} ${IMG}" "${WORK}/pub.toml" \
            && ! grep -q '@NEXUS_IMAGE@' "${WORK}/pub.toml"; then
        pass "published image: the signing %post names ${IMG}, nothing else changes"
    else
        fail "published image: ${changed} lines changed"
    fi
else
    fail "published image refused: $(cat "${WORK}/err")"
fi

# 3. qcow2 config passes through.
if [ -f "${SRC}/image/config.toml" ]; then
    if bash "${SCRIPT}" "${SRC}/image/config.toml" localhost/nexus-os:kde "${WORK}/q.toml" 2> "${WORK}/err" \
            && cmp -s "${SRC}/image/config.toml" "${WORK}/q.toml"; then
        pass "qcow2 config passes through unchanged"
    else
        fail "qcow2 config: $(cat "${WORK}/err")"
    fi
fi

# 4. Refusals: exit 1 and nothing written.
refused() {
    local what="$1"; shift
    rm -f "${WORK}/out.toml"
    if bash "${SCRIPT}" "$@" "${WORK}/out.toml" 2> "${WORK}/err"; then
        fail "${what}: was accepted"
    elif [ -e "${WORK}/out.toml" ]; then
        fail "${what}: refused but wrote a file"
    elif ! grep -q 'refusing' "${WORK}/err"; then
        fail "${what}: no reason given"
    else
        pass "${what}: refused"
    fi
}

refused "image name with a |" "${CONFIG}" 'ghcr.io/x|y'
refused "image name with a space" "${CONFIG}" 'ghcr.io/x y'
refused "empty image name" "${CONFIG}" ''
refused "missing config" "${WORK}/none.toml" "${IMG}"

grep -vF "${SIGN}" "${CONFIG}" | sed 's/^# without pulling anything\./# without pulling anything. @NEXUS_IMAGE@ here./' \
    > "${WORK}/nosign.toml"
refused "published build without the signing %post" "${WORK}/nosign.toml" "${IMG}"

sed 's/^# without pulling anything\./# without pulling anything. @NEXUS_IMAGE@ is filled in./' \
    "${CONFIG}" > "${WORK}/comment.toml"
refused "local build, placeholder outside a %post" "${WORK}/comment.toml" localhost/nexus-os:kde

{ cat "${CONFIG}"; printf '%%post\n%s @NEXUS_IMAGE@\n%%end\n' "${SIGN}"; } > "${WORK}/two.toml"
refused "local build, two signing blocks" "${WORK}/two.toml" localhost/nexus-os:kde

printf 'contents = """\n%%post --erroronfail\n%s @NEXUS_IMAGE@\n"""\n' "${SIGN}" > "${WORK}/noend.toml"
refused "local build, %post with no %end" "${WORK}/noend.toml" localhost/nexus-os:kde

# 5. Self-test: the old sed's output must fail the local checks.
sed '/^%post/,/^%end/d' "${CONFIG}" > "${WORK}/old.toml"
if [ -n "$(local_problems "${WORK}/old.toml")" ]; then
    pass "self-test: the old sed's output is caught"
else
    fail "self-test: the old sed's output passed the local checks"
fi

if [ "${failures}" -ne 0 ]; then
    echo "${failures} failed"
    exit 1
fi
echo "All passed."
