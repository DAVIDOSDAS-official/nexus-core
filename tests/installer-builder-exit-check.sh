#!/usr/bin/env bash
#
# When the builder fails, build-installer.sh stops with an error; it
# does not sit there.
#
#     tests/installer-builder-exit-check.sh <source dir>
#
# 0.2.36: case 10, old builds without a name are pruned from both
# storages (the user's and root's) on the way out.
#
# 0.2.33: case 8, the helper image is removed when the build fails.
#
# 0.2.31: also the AppArmor branch (cases 4-6): the builder's own
# profile is loaded only where bwrap-userns-restrict is, and removed
# after the build even when it fails.
#
# 0.2.30: the F45 ISO build (7 Dec, `... | tee log` in a terminal)
# printed the builder's error and then hung until stopped by hand.
# With stdout piped but the keyboard a terminal, the script passed -i
# to `sudo podman run`, which handed the terminal to the builder;
# podman then waited on it. Now: -it with a terminal on both, else no
# -i and stdin from /dev/null.
#
# build-installer.sh is run for real, with stand-ins for sudo, podman,
# df and the ISO tools (nothing is built, nothing needs root). The
# stand-in builder fails the way the real one did, and, like podman,
# keeps reading the terminal when given -i with one -- so a return of
# the old behaviour hangs here, and the 60-second limit catches it.
# Needs `script` (util-linux) for a terminal; skipped without it.
set -u
SRC="${1:-}"
BUILD="${SRC}/image/build-installer.sh"
if [ ! -f "${BUILD}" ]; then
    echo "Use: $0 <source dir>" >&2
    exit 2
fi
if ! command -v script > /dev/null 2>&1; then
    echo "SKIP: no script(1) to make a terminal"
    exit 77
fi

WORK="$(mktemp -d)"
trap 'rm -rf "${WORK}"' EXIT
STUB="${WORK}/bin"
mkdir -p "${STUB}"

failures=0
fail() { echo "FAILED: $1"; failures=$((failures + 1)); }
pass() { echo "ok: $1"; }

cat > "${STUB}/sudo" <<'EOF'
#!/usr/bin/env bash
STUB_AS_ROOT=1 exec "$@"
EOF
cat > "${STUB}/df" <<'EOF'
#!/usr/bin/env bash
printf 'Avail\n 999G\n'
EOF
for t in xorriso cpio implantisomd5 mcopy mtype unsquashfs; do
    printf '#!/bin/sh\nexit 0\n' > "${STUB}/${t}"
done
# podman: the builder is the `run` with --type; it records its
# arguments and whether its stdin is a terminal, keeps reading a
# terminal it was given with -i (as podman does), then fails.
cat > "${STUB}/podman" <<'EOF'
#!/usr/bin/env bash
log="${STUB_LOG:?}"
case "$1" in
    save) echo saved; exit 0 ;;
    load) cat > /dev/null; exit 0 ;;
    build) echo "build $*" >> "${log}"; exit 0 ;;
    rmi) echo "$*" >> "${log}"; exit 0 ;;
    image)
        if [ "$2" = prune ]; then
            echo "prune $([ "${STUB_AS_ROOT:-0}" = 1 ] && echo root || echo user) ${*:3}" >> "${log}.order"
        fi
        exit 0 ;;
    run)
        if printf '%s\n' "$@" | grep -qx -- '--type'; then
            printf '%s\n' "$@" > "${log}.builder-args"
            echo builder >> "${log}.order"
            if [ -t 0 ]; then echo tty > "${log}.builder-stdin"; else echo not-tty > "${log}.builder-stdin"; fi
            if [ -t 0 ] && printf '%s\n' "$@" | grep -qx -- '-i'; then
                cat > /dev/null
            fi
            # STUB_BUILDER_OK=1: the builder succeeds (case 9).
            [ "${STUB_BUILDER_OK:-0}" = 1 ] && exit 0
            # STUB_KILL=1: the build is stopped while the builder runs.
            [ "${STUB_KILL:-0}" = 1 ] && kill -TERM "${PPID}"
            echo "error: cannot build manifest: cannot depsolve: NoReposError" >&2
            exit 1
        fi
        exit 0 ;;
    *) exit 0 ;;
esac
EOF
# apparmor_parser (0.2.31): records the call in the same order file as
# the builder; STUB_AA_FAIL=1 makes loading fail.
cat > "${STUB}/apparmor_parser" <<'STUBEND'
#!/usr/bin/env bash
echo "apparmor_parser $*" >> "${STUB_LOG:?}.order"
[ "$1" = -r ] && [ "${STUB_AA_FAIL:-0}" = 1 ] && exit 1
exit 0
STUBEND
chmod +x "${STUB}"/*

# The host's AppArmor, as build-installer.sh sees it: by default none
# (so the cases below do not depend on the machine running them).
mkdir -p "${WORK}/aa-none" "${WORK}/aa-bwrap"
touch "${WORK}/aa-bwrap/bwrap.16" "${WORK}/aa-bwrap/unpriv_bwrap.17" "${WORK}/aa-bwrap/podman.86"

# script(1) passes its own stdin on to the terminal it makes, and sends
# end-of-input when that ends -- which a real keyboard never does. So
# it reads from a pipe that is open but never written to.
mkfifo "${WORK}/keyboard"
exec 3<> "${WORK}/keyboard"

# Runs build-installer.sh the way given; leaves <name>.status, .log.
run_case() {
    local name="$1" how="$2"
    rm -f "${WORK}/${name}".*
    export STUB_LOG="${WORK}/${name}.calls"
    export PATH="${STUB}:${PATH}" OUTPUT="${WORK}/${name}-output" \
        IMAGE=localhost/nexus-os:test PULL=no CLEAN="${CASE_CLEAN:-no}" PROFILE=kde \
        NEXUS_APPARMOR_POLICY="${AA_POLICY:-${WORK}/aa-none}"
    case "${how}" in
        piped)    # keyboard a terminal, output piped: the 7 Dec case
            cat > "${WORK}/${name}.sh" <<CASE
bash '${BUILD}' 2>&1 | cat > '${WORK}/${name}.log'
echo "\${PIPESTATUS[0]}" > '${WORK}/${name}.status'
CASE
            timeout -k 5 60 script -qec "bash '${WORK}/${name}.sh'" /dev/null <&3 > /dev/null 2>&1 ;;
        terminal) # a terminal on both
            cat > "${WORK}/${name}.sh" <<CASE
bash '${BUILD}' > /dev/tty 2>&1
echo "\$?" > '${WORK}/${name}.status'
CASE
            timeout -k 5 60 script -qec "bash '${WORK}/${name}.sh'" "${WORK}/${name}.log" <&3 > /dev/null 2>&1 ;;
        none)     # no terminal at all: CI
            timeout -k 5 60 bash "${BUILD}" < /dev/null > "${WORK}/${name}.log" 2>&1
            echo $? > "${WORK}/${name}.status" ;;
    esac
    return 0
}

check_stopped() {
    local name="$1" what="$2"
    local status
    status="$(cat "${WORK}/${name}.status" 2>/dev/null || echo hung)"
    if [ "${status}" = hung ] || [ "${status}" = 124 ]; then
        fail "${what}: did not finish within 60 seconds"
        return 1
    fi
    if [ "${status}" = 0 ]; then
        fail "${what}: exit 0 after the builder failed"
        return 1
    fi
    if ! grep -q "The build did not finish" "${WORK}/${name}.log"; then
        fail "${what}: no \"The build did not finish\""
        return 1
    fi
    pass "${what}: stopped, exit ${status}"
}

# Self-test: script(1) gives a terminal here, and the stand-in really
# hangs on -i with one.
script -qec "bash -c '[ -t 0 ] && echo tty > ${WORK}/selftty'" /dev/null <&3 > /dev/null 2>&1
if [ ! -f "${WORK}/selftty" ]; then
    echo "SKIP: script(1) did not give a terminal here"
    exit 77
fi
STUB_LOG="${WORK}/self.calls" timeout -k 2 3 script -qec \
    "${STUB}/podman run -i --type x img" /dev/null <&3 > /dev/null 2>&1
case $? in 124|137) hung=yes ;; *) hung=no ;; esac
if [ "${hung}" = yes ]; then
    pass "self-test: the stand-in hangs on -i with a terminal, as podman did"
else
    fail "self-test: the stand-in does not hang on -i with a terminal"
fi

# 1. The 7 Dec case.
run_case piped piped
if check_stopped piped "terminal in, output piped"; then
    args="$(cat "${WORK}/piped.calls.builder-args" 2>/dev/null)"
    if printf '%s\n' "${args}" | grep -qxE -- '-i|-it|-t'; then
        fail "terminal in, output piped: the builder was given -i/-t"
    elif [ "$(cat "${WORK}/piped.calls.builder-stdin")" != not-tty ]; then
        fail "terminal in, output piped: the builder's stdin was the terminal"
    else
        pass "terminal in, output piped: no -i, stdin not the terminal"
    fi
    if printf '%s\n' "${args}" | grep -A1 -x -- '--build-container' | grep -q '^localhost/nexus-iso-buildroot:' \
            && [ "$(printf '%s\n' "${args}" | tail -1)" = localhost/nexus-os:test ] \
            && grep -q "BASE=localhost/nexus-os:test" "${WORK}/piped.calls" \
            && grep -q "Containerfile.buildroot" "${WORK}/piped.calls"; then
        pass "the helper is built from the image and passed as --build-container; the image is installed"
    else
        fail "build container wiring: $(tr '\n' ' ' <<< "${args}")"
    fi
fi

# 2. A terminal on both: -it, as before.
run_case term terminal
if check_stopped term "terminal on both"; then
    if grep -qx -- '-it' "${WORK}/term.calls.builder-args"; then
        pass "terminal on both: -it"
    else
        fail "terminal on both: no -it"
    fi
fi

# 3. No terminal (CI).
run_case ci none
if check_stopped ci "no terminal"; then
    if grep -qxE -- '-i|-it|-t' "${WORK}/ci.calls.builder-args"; then
        fail "no terminal: the builder was given -i/-t"
    else
        pass "no terminal: no -i/-t"
    fi
fi

# 4. No bwrap-userns-restrict (CI, Ubuntu 24.04): AppArmor untouched.
if grep -q apparmor_parser "${WORK}/ci.calls.order" 2>/dev/null \
        || grep -q -- 'apparmor=' "${WORK}/ci.calls.builder-args"; then
    fail "no bwrap-userns-restrict: the builder's profile was used"
else
    pass "no bwrap-userns-restrict: no profile loaded, no --security-opt"
fi

# 5. bwrap-userns-restrict loaded (Pop!_OS 26.04): load, build under
#    the profile, remove -- also though the build failed.
AA_POLICY="${WORK}/aa-bwrap" run_case aa none
if check_stopped aa "bwrap-userns-restrict loaded"; then
    order="$(grep -v "^prune " "${WORK}/aa.calls.order" | sed "s|${SRC}/||" | tr '\n' ';')"
    if [ "${order}" = "apparmor_parser -r image/apparmor/nexus-iso-builder;builder;apparmor_parser -R image/apparmor/nexus-iso-builder;" ]; then
        pass "bwrap-userns-restrict loaded: profile loaded, builder run, profile removed after the failure"
    else
        fail "bwrap-userns-restrict loaded: order was ${order}"
    fi
    if grep -A1 -x -- '--security-opt' "${WORK}/aa.calls.builder-args" | grep -qx 'apparmor=nexus-iso-builder'; then
        pass "bwrap-userns-restrict loaded: the builder runs under nexus-iso-builder"
    else
        fail "bwrap-userns-restrict loaded: no --security-opt apparmor=nexus-iso-builder"
    fi
    if grep -q "Loading a profile for the builder" "${WORK}/aa.log" \
            && grep -q "Removed the builder's AppArmor profile" "${WORK}/aa.log"; then
        pass "bwrap-userns-restrict loaded: says what it loads and that it removed it"
    else
        fail "bwrap-userns-restrict loaded: does not say so on screen"
    fi
fi

# 6. The profile cannot be loaded: stop before building.
STUB_AA_FAIL=1 AA_POLICY="${WORK}/aa-bwrap" run_case aafail none
if [ "$(cat "${WORK}/aafail.status" 2>/dev/null)" = 1 ] \
        && ! grep -q '^builder$' "${WORK}/aafail.calls.order" 2>/dev/null \
        && grep -q "Could not load the builder's AppArmor profile" "${WORK}/aafail.log"; then
    pass "profile cannot be loaded: stops before the builder, exit 1"
else
    fail "profile cannot be loaded: $(tr '\n' ' ' < "${WORK}/aafail.calls.order" 2>/dev/null)"
fi

# 7. Stopped while the builder runs: the profile is still removed.
STUB_KILL=1 AA_POLICY="${WORK}/aa-bwrap" run_case aakill none
order="$(grep -v "^prune " "${WORK}/aakill.calls.order" | sed "s|${SRC}/||" 2>/dev/null | tr '\n' ';')"
if [ "${order}" = "apparmor_parser -r image/apparmor/nexus-iso-builder;builder;apparmor_parser -R image/apparmor/nexus-iso-builder;" ] \
        && [ "$(cat "${WORK}/aakill.status")" != 0 ]; then
    pass "stopped during the build: the profile is removed on the way out"
else
    fail "stopped during the build: order was ${order}"
fi

# 8. 0.2.33, code review: the helper image (a copy of the system image,
#    several GB) is removed when the build fails, from both storages;
#    CLEAN=no keeps it.
CASE_CLEAN=yes run_case clean none
if check_stopped clean "failed build, CLEAN=yes"; then
    if [ "$(grep -c '^rmi localhost/nexus-iso-buildroot:' "${WORK}/clean.calls")" = 2 ] \
            && grep -q "Removing the builder's helper image" "${WORK}/clean.log"; then
        pass "failed build: the helper image is removed (root's and the user's copy)"
    else
        fail "failed build: helper image not removed: $(grep '^rmi' "${WORK}/clean.calls" | tr '\n' ';')"
    fi
fi
if grep -q '^rmi localhost/nexus-iso-buildroot:' "${WORK}/ci.calls" 2>/dev/null; then
    fail "failed build, CLEAN=no: the helper image was removed anyway"
else
    pass "failed build, CLEAN=no: the helper image is kept"
fi

# 9. 0.2.34, cloud review: a step after the builder fails (here the
#    image has no installer branding); the work folders in TMPDIR go
#    too, and the helper image.
mkdir -p "${WORK}/tmp9"
STUB_BUILDER_OK=1 CASE_CLEAN=yes TMPDIR="${WORK}/tmp9" run_case late none
if [ "$(cat "${WORK}/late.status" 2>/dev/null)" = 1 ] \
        && grep -q "carries no installer branding" "${WORK}/late.log"; then
    if [ -z "$(ls -A "${WORK}/tmp9")" ] \
            && [ "$(grep -c '^rmi localhost/nexus-iso-buildroot:' "${WORK}/late.calls")" = 2 ]; then
        pass "a later step fails: work folders and helper image removed"
    else
        fail "a later step fails: left behind: $(ls -A "${WORK}/tmp9" | tr '\n' ' ')"
    fi
else
    fail "a later step fails: did not stop there (status $(cat "${WORK}/late.status" 2>/dev/null))"
fi

# 10. 0.2.36, 17 Dec (about 40 GB of old builds filled the disk): on
#     the way out, images left without a name are pruned from the
#     user's storage and from root's, after the builder -- with
#     CLEAN=yes and with CLEAN=no, and when a later step fails.
for name in clean ci late; do
    order="$(tr '\n' ';' < "${WORK}/${name}.calls.order" 2>/dev/null)"
    case "${order}" in
        *"builder;"*"prune user -f;"*"prune root -f;"*)
            pass "${name}: old builds pruned from both storages after the builder" ;;
        *)
            fail "${name}: not pruned from both storages after the builder: ${order}" ;;
    esac
done

if [ "${failures}" -ne 0 ]; then
    echo "${failures} failed"
    exit 1
fi
echo "All passed."
