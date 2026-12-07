#!/usr/bin/env bash
#
# Fill in the installer config for the image an ISO is built from.
#
#     image/installer/render-config.sh <config.toml> <image> <out.toml>
#
# 0.2.29: moved out of build-installer.sh so a test can run it. Before
# this, a localhost image never got past the check below: the old
# `sed '/^%post/,/^%end/d'` left @NEXUS_IMAGE@ in a comment (so the
# build refused, 7 Dec on Pop!_OS), and had it got through it would
# have dropped every %post -- hostname, keyboard, the nochroot one --
# not only the signing one, so a VM test of that ISO would not have
# tested what users get.
#
# A published image (anything not localhost/): @NEXUS_IMAGE@ becomes
# the image, and the %post that makes installs require signed updates
# must be there naming it. Anything else is refused, as before.
#
# A local image (localhost/...): it is never signed and nothing can
# update from it, so exactly that one %post -- the block whose body
# names @NEXUS_IMAGE@ -- is left out, and every other block is kept.
# Such an ISO is for a VM test only; build-installer.sh says so.
#
# Nothing is written unless every check passes.
set -uo pipefail

if [ "$#" -ne 3 ]; then
    echo "Use: $0 <config.toml> <image> <out.toml>" >&2
    exit 2
fi
CONFIG="$1" IMAGE="$2" OUT="$3"
PLACEHOLDER='@NEXUS_IMAGE@'

refuse() { echo "render-config: $1; refusing." >&2; exit 1; }

[ -f "${CONFIG}" ] || refuse "${CONFIG} not found"
# The image goes into a shell line run as root during the install.
case "${IMAGE}" in
    ''|*[!a-zA-Z0-9._/:@-]*) refuse "\"${IMAGE}\" is not an image name" ;;
esac

TMP="$(mktemp)"
trap 'rm -f "${TMP}"' EXIT

posts_in="$(grep -c '^%post' "${CONFIG}")"

if ! grep -qF "${PLACEHOLDER}" "${CONFIG}"; then
    # The qcow2 config (TYPE=qcow2) has no kickstart and nothing to fill.
    cp "${CONFIG}" "${TMP}"
elif [ "${IMAGE#localhost/}" != "${IMAGE}" ]; then
    # Hold each %post block until its %end; drop it only if it names
    # the placeholder. Lines outside %post blocks pass straight through.
    awk -v ph="${PLACEHOLDER}" '
        /^%post/ { inblock = 1; buf = $0 "\n"; hit = 0; next }
        inblock {
            buf = buf $0 "\n"
            if (index($0, ph)) hit = 1
            if ($0 ~ /^%end/) {
                if (hit) dropped++; else printf "%s", buf
                inblock = 0
            }
            next
        }
        { print }
        END {
            if (inblock) exit 3
            print dropped + 0 > "/dev/stderr"
        }' "${CONFIG}" > "${TMP}" 2> "${TMP}.dropped" \
        || { rm -f "${TMP}.dropped"; refuse "a %post in ${CONFIG} has no %end"; }
    dropped="$(cat "${TMP}.dropped")"; rm -f "${TMP}.dropped"
    [ "${dropped}" = 1 ] \
        || refuse "expected one signing %post to leave out, found ${dropped}"
    [ "$(grep -c '^%post' "${TMP}")" = "$((posts_in - 1))" ] \
        || refuse "other %post blocks would have been lost"
else
    sed "s|${PLACEHOLDER}|${IMAGE}|g" "${CONFIG}" > "${TMP}"
    [ "$(grep -c '^%post' "${TMP}")" = "${posts_in}" ] \
        || refuse "the %post blocks changed"
    [ "$(grep -cxF "bootc switch --mutate-in-place --enforce-container-sigpolicy --transport registry ${IMAGE}" "${TMP}")" = 1 ] \
        || refuse "the signed-updates %post does not name ${IMAGE}"
fi

if grep -qF "${PLACEHOLDER}" "${TMP}"; then
    refuse "the installer config still has a placeholder"
fi

cp "${TMP}" "${OUT}"
