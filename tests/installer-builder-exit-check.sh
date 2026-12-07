#!/usr/bin/env bash
#
# When the builder fails, build-installer.sh stops with an error; it
# does not sit there.
#
#     tests/installer-builder-exit-check.sh <source dir>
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
exec "$@"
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
    run)
        if printf '%s\n' "$@" | grep -qx -- '--type'; then
            printf '%s\n' "$@" > "${log}.builder-args"
            if [ -t 0 ]; then echo tty > "${log}.builder-stdin"; else echo not-tty > "${log}.builder-stdin"; fi
            if [ -t 0 ] && printf '%s\n' "$@" | grep -qx -- '-i'; then
                cat > /dev/null
            fi
            echo "error: cannot build manifest: cannot depsolve: NoReposError" >&2
            exit 1
        fi
        exit 0 ;;
    *) exit 0 ;;
esac
EOF
chmod +x "${STUB}"/*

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
        IMAGE=localhost/nexus-os:test PULL=no CLEAN=no PROFILE=kde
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

if [ "${failures}" -ne 0 ]; then
    echo "${failures} failed"
    exit 1
fi
echo "All passed."
