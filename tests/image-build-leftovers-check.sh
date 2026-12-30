#!/usr/bin/env bash
#
# image/build.sh removes the build containers it left unfinished, and
# only those, also when a build fails or is stopped with Ctrl+C; and it
# warns when there is less than 25 GB free.
#
#     tests/image-build-leftovers-check.sh <source dir>
#
# 0.2.41, 30 Dec: 136 "Storage" containers of interrupted builds kept
# about 50 GB of old images alive, so the prune after each build could
# not remove them.
#
# build.sh is run for real with a stand-in podman that keeps containers
# the way podman's storage does (<store>/overlay-containers/<id>/
# userdata/buildah.json, seen with podman 5.7). Nothing is built.
set -u
SRC="${1:-}"
BUILD="${SRC}/image/build.sh"
if [ ! -f "${BUILD}" ]; then
    echo "Use: $0 <source dir>" >&2
    exit 2
fi

WORK="$(mktemp -d)"
OTHER=""
trap '[ -n "${OTHER}" ] && kill "${OTHER}" 2> /dev/null; rm -rf "${WORK}"' EXIT
mkdir -p "${WORK}/bin"

failures=0
fail() { echo "FAILED: $1"; failures=$((failures + 1)); }
pass() { echo "ok: $1"; }

# STUB_AT=<stage> with STUB_DO=fail|hang: that stage leaves a container
# with the build's own mark, then fails, or waits to be stopped.
cat > "${WORK}/bin/podman" <<'EOS'
#!/usr/bin/env bash
box() { mkdir -p "${STUB_STORE}/overlay-containers/$1/userdata"
        printf '%s' "$2" > "${STUB_STORE}/overlay-containers/$1/userdata/buildah.json"; }
case "$1" in
    info) echo "${STUB_STORE}|overlay" ;;
    build)
        stage="$(printf '%s\n' "$@" | grep -A1 -x -- '--target' | tail -1)"
        host="$(printf '%s\n' "$@" | grep -A1 -x -- '--add-host' | tail -1)"
        [ "${stage}" = "${STUB_AT:-}" ] || exit 0
        box ours1 "{\"CommonBuildOpts\":{\"AddHost\":[\"${host}\"]}}"
        box ours2 "{\"CommonBuildOpts\":{\"AddHost\":[\"${host}\"]}}"
        [ "${STUB_DO}" = fail ] && exit 7
        touch "${STUB_STORE}/hanging"
        exec sleep 30 ;;
    rm) echo "${@: -1}" >> "${STUB_STORE}/removed"
        rm -rf "${STUB_STORE:?}/overlay-containers/${*: -1}" ;;
esac
exit 0
EOS
cat > "${WORK}/bin/df" <<'EOS'
#!/usr/bin/env bash
echo "Filesystem 1024-blocks Used Available Capacity Mounted on"
echo "/dev/x 300000000 1 ${STUB_FREE_KB:-90000000} 1% /"
EOS
chmod +x "${WORK}/bin/podman" "${WORK}/bin/df"
export PATH="${WORK}/bin:${PATH}" NEXUS_COMMIT=test

# A store with what must stay: another program's build container, one
# whose own host name only looks like the mark, and an ordinary one.
fresh() {
    STUB_STORE="${WORK}/$1"
    export STUB_STORE
    local at="${STUB_STORE}/overlay-containers"
    mkdir -p "${at}/theirs/userdata" "${at}/lookalike/userdata" "${at}/ordinary/userdata"
    echo '{"container-name":"working-container","CommonBuildOpts":{"AddHost":null}}' > "${at}/theirs/userdata/buildah.json"
    echo '{"CommonBuildOpts":{"AddHost":["my-nexus-build-1-2.invalid:127.0.0.1"]}}' > "${at}/lookalike/userdata/buildah.json"
    echo '{}' > "${at}/ordinary/userdata/config.json"
}
mine() { mkdir -p "${STUB_STORE}/overlay-containers/$1/userdata"
         printf '{"CommonBuildOpts":{"AddHost":["%s:127.0.0.1"]}}' "$2" \
             > "${STUB_STORE}/overlay-containers/$1/userdata/buildah.json"; }
left() { find "${STUB_STORE}/overlay-containers" -mindepth 1 -maxdepth 1 -printf '%f\n' | sort | tr '\n' ' '; }
STAY="lookalike ordinary theirs "

# 1. A stage fails: its containers go, the exit code stays podman's.
fresh failed
STUB_AT=desktop STUB_DO=fail bash "${BUILD}" > "${WORK}/1.log" 2>&1
status=$?
if [ "${status}" = 7 ] && [ "$(left)" = "${STAY}" ]; then
    pass "failed build: its own containers removed, others left, exit code kept"
else
    fail "failed build: exit ${status}, left: $(left)"
fi

# 2. Ctrl+C (the whole group gets it, as from a keyboard) and TERM.
for how in INT:130 TERM:143; do
    fresh "stopped-${how%:*}"
    STUB_AT=base STUB_DO=hang python3 - "${how%:*}" "${BUILD}" > "${WORK}/2.log" 2>&1 <<'EOP'
import os, signal, subprocess, sys, time
# Python starts with SIGINT ignored when the test runs in the
# background; the build must see it as it would in a terminal.
signal.signal(signal.SIGINT, signal.default_int_handler)
p = subprocess.Popen(["bash", sys.argv[2]], start_new_session=True)
flag = os.path.join(os.environ["STUB_STORE"], "hanging")
end = time.time() + 20
while not os.path.exists(flag) and time.time() < end:
    time.sleep(0.05)
os.killpg(p.pid, getattr(signal, "SIG" + sys.argv[1]))
sys.exit(p.wait(20))
EOP
    status=$?
    if [ "${status}" = "${how#*:}" ] && [ -f "${STUB_STORE}/hanging" ] && [ "$(left)" = "${STAY}" ]; then
        pass "stopped with ${how%:*}: its own containers removed, others left"
    else
        fail "stopped with ${how%:*}: exit ${status}, left: $(left) $(tail -3 "${WORK}/2.log")"
    fi
done

# 3. Left by a build that was killed: the next build removes them. One
# that is still building (its mark is on a command line) is left alone.
fresh earlier
mine killed nexus-build-11-22.invalid
mine building nexus-build-33-44.invalid
bash -c 'sleep 30; true' podman --add-host nexus-build-33-44.invalid:127.0.0.1 &
OTHER=$!
sleep 0.2
bash "${BUILD}" > "${WORK}/3.log" 2>&1
status=$?
if [ "${status}" = 0 ] && [ "$(left)" = "building ${STAY}" ]; then
    pass "a killed build's containers go with the next build; a running build's stay"
else
    fail "earlier builds: exit ${status}, left: $(left)"
fi
if grep -q "Removed 1 unfinished" "${WORK}/3.log"; then
    pass "says how many it removed"
else
    fail "does not say what it removed"
fi

# 4. The space warning: below 25 GB, not at 25, and the build goes on.
fresh space
STUB_FREE_KB=$((25 * 1024 * 1024 - 1)) bash "${BUILD}" > "${WORK}/4a.log" 2>&1
low=$?
STUB_FREE_KB=$((25 * 1024 * 1024)) bash "${BUILD}" > "${WORK}/4b.log" 2>&1
if [ "${low}" = 0 ] && grep -q "Warning: 24 GB free" "${WORK}/4a.log" &&
   grep -q "^Built " "${WORK}/4a.log" && ! grep -q "Warning" "${WORK}/4b.log"; then
    pass "warns below 25 GB free, not at 25, and builds all the same"
else
    fail "space warning: exit ${low}; $(grep Warning "${WORK}/4a.log" "${WORK}/4b.log")"
fi

# 5. Nothing that removes more than named containers.
if grep -vE '^ *#' "${BUILD}" | grep -qE 'podman rm .*(-a|--all)|container prune|system prune|buildah rm'; then
    fail "build.sh removes containers without naming them"
else
    pass "build.sh removes containers only one by one, by id"
fi

if [ "${failures}" -ne 0 ]; then
    echo "${failures} failed"
    exit 1
fi
echo "All passed."
