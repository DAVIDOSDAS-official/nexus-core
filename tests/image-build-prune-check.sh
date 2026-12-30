#!/usr/bin/env bash
#
# image/build.sh removes old builds that no longer have a name after a
# build that finished, and keeps them after one that failed.
#
#     tests/image-build-prune-check.sh <source dir>
#
# 0.2.36, 17 Dec: about 40 GB of old local builds had filled the disk.
# Every rebuild moves the stage tags to the new images; podman keeps
# the old ones, nameless, until pruned.
#
# build.sh is run for real with a stand-in podman that records its
# calls (nothing is built, nothing needs root). After a failed stage
# the leftovers are the cache for the next try, so no prune there.
set -u
SRC="${1:-}"
BUILD="${SRC}/image/build.sh"
if [ ! -f "${BUILD}" ]; then
    echo "Use: $0 <source dir>" >&2
    exit 2
fi

WORK="$(mktemp -d)"
trap 'rm -rf "${WORK}"' EXIT
mkdir -p "${WORK}/bin"

failures=0
fail() { echo "FAILED: $1"; failures=$((failures + 1)); }
pass() { echo "ok: $1"; }

# STUB_FAIL_STAGE=<stage>: that stage's build fails.
cat > "${WORK}/bin/podman" <<'EOF'
#!/usr/bin/env bash
log="${STUB_LOG:?}"
case "$1" in
    build)
        stage="$(printf '%s\n' "$@" | grep -A1 -x -- '--target' | tail -1)"
        echo "build ${stage}" >> "${log}"
        [ "${stage}" = "${STUB_FAIL_STAGE:-}" ] && exit 1
        exit 0 ;;
    tag) echo "tag" >> "${log}"; exit 0 ;;
    info) exit 0 ;;
    image) echo "image $2 ${*:3}" >> "${log}"; exit 0 ;;
    *) echo "other $1" >> "${log}"; exit 0 ;;
esac
EOF
chmod +x "${WORK}/bin/podman"

# 1. A build that finishes: prune once, after the last stage and the tag.
STUB_LOG="${WORK}/ok.calls" PATH="${WORK}/bin:${PATH}" NEXUS_COMMIT=test \
    bash "${BUILD}" > "${WORK}/ok.log" 2>&1
status=$?
order="$(tr '\n' ';' < "${WORK}/ok.calls" 2>/dev/null)"
if [ "${status}" != 0 ]; then
    fail "finished build: exit ${status}: $(tail -3 "${WORK}/ok.log")"
elif [ "${order}" = "build builder;build base;build desktop;build gaming;build final;tag;image prune -f;" ]; then
    pass "finished build: old builds pruned once, after the last stage and the tag"
else
    fail "finished build: calls were ${order}"
fi
if grep -q "podman image prune" "${WORK}/ok.log"; then
    pass "finished build: says on screen that it removes old builds"
else
    fail "finished build: does not say it prunes"
fi
if grep -q "prune -a\|prune --all\|system prune" "${BUILD}"; then
    fail "build.sh prunes more than nameless images (-a / system prune)"
else
    pass "build.sh prunes only nameless images (no -a, no system prune)"
fi

# 2. A stage fails: no prune, the build's cache stays for the next try.
STUB_FAIL_STAGE=desktop STUB_LOG="${WORK}/bad.calls" PATH="${WORK}/bin:${PATH}" NEXUS_COMMIT=test \
    bash "${BUILD}" > "${WORK}/bad.log" 2>&1
status=$?
if [ "${status}" = 0 ]; then
    fail "failed stage: exit 0"
elif grep -q "^image prune" "${WORK}/bad.calls"; then
    fail "failed stage: pruned, losing the cache for the next try"
else
    pass "failed stage: exit ${status}, nothing pruned"
fi

if [ "${failures}" -ne 0 ]; then
    echo "${failures} failed"
    exit 1
fi
echo "All passed."
