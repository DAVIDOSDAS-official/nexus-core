#!/usr/bin/env bash
#
# The builder's helper image gets repository files where the builder
# looks for them.
#
#     tests/installer-builder-repos-check.sh <source dir>
#
# 0.2.30: bootc-image-builder (osbuild's solver) reads repo files only
# from <root>/etc/yum.repos.d; Fedora 45 keeps them in
# /usr/share/dnf5/repos.d, and the F45 ISO build stopped with
# "NoReposError: There are no enabled repositories" (7 Dec).
# image/installer/repos-for-builder.sh runs inside the helper image
# only. What this pins down, on fake roots:
#   - Fedora 45 layout: every .repo is copied into etc/yum.repos.d,
#     byte for byte, and nothing else is;
#   - a file of the same name already in /etc is left alone;
#   - Fedora 44 layout (files only in /etc): nothing changes;
#   - no .repo files anywhere: it fails;
#   - the helper's Containerfile runs this script, and build-installer.sh
#     passes the helper as --build-container with the Nexus image last.
set -u
SRC="${1:-}"
SCRIPT="${SRC}/image/installer/repos-for-builder.sh"
if [ ! -f "${SCRIPT}" ]; then
    echo "Use: $0 <source dir>" >&2
    exit 2
fi

WORK="$(mktemp -d)"
trap 'rm -rf "${WORK}"' EXIT

failures=0
fail() { echo "FAILED: $1"; failures=$((failures + 1)); }
pass() { echo "ok: $1"; }

# 1. Fedora 45 layout.
R="${WORK}/f45"
mkdir -p "${R}/usr/share/dnf5/repos.d" "${R}/etc/yum.repos.d"
for n in fedora fedora-updates rpmfusion-free; do
    printf '[%s]\nname=%s\nenabled=1\ncountme=0\n' "${n}" "${n}" > "${R}/usr/share/dnf5/repos.d/${n}.repo"
done
echo "not a repo" > "${R}/usr/share/dnf5/repos.d/README"
if bash "${SCRIPT}" "${R}" > "${WORK}/out" 2>&1; then
    ok=yes
    for n in fedora fedora-updates rpmfusion-free; do
        cmp -s "${R}/usr/share/dnf5/repos.d/${n}.repo" "${R}/etc/yum.repos.d/${n}.repo" || ok=no
    done
    [ "$(ls "${R}/etc/yum.repos.d" | wc -l)" = 3 ] || ok=no
    if [ "${ok}" = yes ]; then
        pass "F45 layout: the 3 .repo files are copied, as they are, and nothing else"
    else
        fail "F45 layout: $(ls "${R}/etc/yum.repos.d" | tr '\n' ' ')"
    fi
else
    fail "F45 layout refused: $(cat "${WORK}/out")"
fi

# 2. Same name already in /etc: left alone.
R="${WORK}/both"
mkdir -p "${R}/usr/share/dnf5/repos.d" "${R}/etc/yum.repos.d"
echo "[fedora]" > "${R}/usr/share/dnf5/repos.d/fedora.repo"
echo "[fedora] # the admin's own" > "${R}/etc/yum.repos.d/fedora.repo"
if bash "${SCRIPT}" "${R}" > /dev/null 2>&1 \
        && grep -q "admin's own" "${R}/etc/yum.repos.d/fedora.repo"; then
    pass "a file of the same name in /etc is not overwritten"
else
    fail "a file of the same name in /etc was overwritten"
fi

# 3. Fedora 44 layout: nothing to do.
R="${WORK}/f44"
mkdir -p "${R}/etc/yum.repos.d"
echo "[fedora]" > "${R}/etc/yum.repos.d/fedora.repo"
before="$(find "${R}" -type f | sort | xargs md5sum)"
if bash "${SCRIPT}" "${R}" > /dev/null 2>&1 \
        && [ "$(find "${R}" -type f | sort | xargs md5sum)" = "${before}" ]; then
    pass "F44 layout: unchanged"
else
    fail "F44 layout changed or refused"
fi

# 4. Nothing anywhere: fails.
R="${WORK}/none"
mkdir -p "${R}/usr/share/dnf5/repos.d"
if bash "${SCRIPT}" "${R}" > "${WORK}/out" 2>&1; then
    fail "no .repo files: accepted"
elif grep -q "no .repo files" "${WORK}/out"; then
    pass "no .repo files: refused"
else
    fail "no .repo files: no reason given"
fi

# 5. Wired in.
if grep -q 'repos-for-builder.sh' "${SRC}/image/installer/Containerfile.buildroot" \
        && grep -q -- '--build-container "${BUILDROOT}"' "${SRC}/image/build-installer.sh" \
        && grep -A1 -- '--build-container "${BUILDROOT}"' "${SRC}/image/build-installer.sh" | grep -q '"${IMAGE}"$'; then
    pass "the helper runs it; build-installer.sh passes the helper, the Nexus image last"
else
    fail "the helper or --build-container is not wired in"
fi

if [ "${failures}" -ne 0 ]; then
    echo "${failures} failed"
    exit 1
fi
echo "All passed."
