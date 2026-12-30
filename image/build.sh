#!/usr/bin/env bash
#
# Build the Nexus image, one stage at a time.
#
# Stages are built separately on purpose: a failure then names the
# layer that broke instead of just the build.

set -euo pipefail

TAG="${TAG:-localhost/nexus-os}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"

# The commit, or the binary cannot identify itself.
#
# .containerignore keeps .git out of the build context, so the build
# cannot look this up for itself -- it has to be handed in. Left out,
# every image built by this script reports 'unknown' and doctor warns
# about it, which is how an installed machine ends up unable to say
# which source it was built from.
#
# Read here rather than left to the caller: a step somebody has to
# remember is a step that gets forgotten, and this one fails silently.
if [ -n "${NEXUS_COMMIT:-}" ]; then
    :
elif git -C "${ROOT}" rev-parse --short HEAD > /dev/null 2>&1; then
    NEXUS_COMMIT="$(git -C "${ROOT}" rev-parse --short HEAD)"

    # A modified tree that claims to be a clean commit is the exact
    # failure the version string exists to catch.
    #
    # Only asked where there is a repository to ask. Outside one,
    # 'git diff' fails for want of a repository rather than because
    # anything was modified, and reading that as "modified" produces
    # 'unknown-dirty' -- a string that states two things and knows
    # neither.
    if ! git -C "${ROOT}" diff --quiet; then
        NEXUS_COMMIT="${NEXUS_COMMIT}-dirty"
        echo "Uncommitted changes; building as ${NEXUS_COMMIT}." >&2
    fi
else
    NEXUS_COMMIT="unknown"
    echo "Not a git repository; the image will report 'unknown'." >&2
fi

VERSION="$(sed -n 's/^ *VERSION \([0-9][0-9.]*\)$/\1/p' "${ROOT}/CMakeLists.txt" | head -n 1)"

# This build's own unfinished containers go when it ends, however it
# ends (0.2.41, 30 Dec: 136 of them, "Storage" in `podman ps -a
# --external`, kept about 50 GB of old images alive, so the prune at
# the end could not remove those images). podman removes them itself
# after a build that finished or failed; one stopped with Ctrl+C, or
# killed, leaves them behind.
#
# Whose they are is never guessed from their names, which podman makes
# up the same way for everybody's builds. Every build here gets a host
# name that means nothing (--add-host; .invalid can never exist), and
# podman writes it in the description of each container of that build:
# also those of earlier stages, which do not get the --label. It is
# not in the image and does not disturb the layer cache.
BUILD_MARK="nexus-build-$$-$(date +%s).invalid"
MARK_PATTERN='"AddHost":\["nexus-build-[0-9]+-[0-9]+\.invalid:127\.0\.0\.1"'

# Where podman keeps its containers and images: <folder> <driver>.
STORE="$(podman info --format '{{.Store.GraphRoot}}|{{.Store.GraphDriverName}}' 2> /dev/null)" || STORE=""

remove_unfinished() {
    local file id mark removed=0
    [ -n "${STORE}" ] || return 0
    for file in "${STORE%|*}/${STORE##*|}-containers"/*/userdata/buildah.json; do
        [ -f "${file}" ] || continue
        mark="$(grep -oE "${MARK_PATTERN}" "${file}" 2> /dev/null | head -n 1 \
            | grep -oE 'nexus-build-[0-9]+-[0-9]+\.invalid')" || continue
        # Another build.sh that is still building: its podman has the
        # mark on its command line.
        if pgrep -f -- "${mark}" > /dev/null 2>&1; then continue; fi
        id="${file%/userdata/buildah.json}"
        id="${id##*/}"
        if podman rm -f "${id}" > /dev/null 2>&1; then
            removed=$((removed + 1))
        else
            echo "Could not remove an unfinished build container; by hand: podman rm -f ${id}" >&2
        fi
    done
    if [ "${removed}" -gt 0 ]; then
        echo "Removed ${removed} unfinished build container(s) of this script."
    fi
    return 0
}

# On the way out, whatever the reason; the exit code stays the build's.
# A second Ctrl+C does not stop the cleaning halfway.
on_exit() {
    local status=$?
    trap '' INT TERM HUP
    trap - EXIT
    remove_unfinished || true
    exit "${status}"
}
trap on_exit EXIT
trap 'exit 129' HUP
trap 'exit 130' INT
trap 'exit 143' TERM

# What an earlier build left that could not clean up after itself
# (killed, or the power went).
remove_unfinished

# Room to build: a warning, not a stop. A build with everything cached
# needs little; one from nothing needs about this much.
ENOUGH_GB=25
if [ -n "${STORE}" ]; then
    free_kb="$(df -Pk "${STORE%|*}" 2> /dev/null | awk 'NR == 2 { print $4 }')" || free_kb=""
    case "${free_kb}" in
        '' | *[!0-9]*) ;;
        *)
            if [ "${free_kb}" -lt $((ENOUGH_GB * 1024 * 1024)) ]; then
                echo
                echo "Warning: $((free_kb / 1024 / 1024)) GB free where podman keeps images (${STORE%|*})." >&2
                echo "A build can need ${ENOUGH_GB} GB; it may stop halfway with a full disk." >&2
                echo "What uses the space: podman system df      Ctrl+C stops this build." >&2
            fi ;;
    esac
fi

for stage in builder base desktop gaming final; do
    echo
    echo "=== building stage: ${stage} ==="

    podman build \
        --target "${stage}" \
        --tag "${TAG}:${stage}" \
        --label nexus.version="${VERSION}" \
        --add-host "${BUILD_MARK}:127.0.0.1" \
        --build-arg NEXUS_COMMIT="${NEXUS_COMMIT}" \
        --file "${ROOT}/image/Containerfile" \
        "${ROOT}"
done

podman tag "${TAG}:final" "${TAG}:latest"

# Old builds go (0.2.36, 17 Dec: about 40 GB of them had filled the
# disk). Every rebuild moves the stage tags to the new images and
# leaves the old ones without a name; podman keeps them until told
# otherwise. `image prune` removes only images with no name that no
# container uses, so the images just built, and anything else with a
# tag, stay. Only after a build that finished: after a failed one the
# leftovers are the cache that makes the next try quicker, and the
# next build that finishes clears them.
echo
echo "Removing old builds that no longer have a name (podman image prune)."
podman image prune -f > /dev/null || echo "Could not remove old builds; to do it by hand: podman image prune -f" >&2

echo
echo "Built ${TAG}:latest"
echo
echo "Check what went in:"
echo "    podman run --rm ${TAG}:latest nexus scan"
echo "    podman run --rm ${TAG}:latest nexus hardware"
echo
echo "Turn it into a bootable disk image:"
echo "    sudo podman run --rm -it --privileged \\"
echo "        --security-opt label=type:unconfined_t \\"
echo "        -v ./output:/output \\"
echo "        -v /var/lib/containers/storage:/var/lib/containers/storage \\"
echo "        quay.io/centos-bootc/bootc-image-builder:latest \\"
echo "        --type qcow2 --local ${TAG}:latest"
