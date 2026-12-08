#!/usr/bin/env bash
#
# Give bootc-image-builder repository files it can find.
#
#     repos-for-builder.sh [root]        (default /)
#
# 0.2.30. Run only inside the throwaway "build container" that
# build-installer.sh makes for the builder (image/installer/
# Containerfile.buildroot); never in the Nexus image, never on a
# machine.
#
# Why: the builder looks up the installer's packages in the repository
# files of the image, and osbuild's solver reads those only from
# <root>/etc/yum.repos.d (osbuild 193 in the pinned builder, and still
# 196 and 197 on 7 Dec 2026). Fedora 45 keeps them in
# /usr/share/dnf5/repos.d (RelocateRpmRepoConfigsToUsr), so the build
# stopped: "NoReposError: There are no enabled repositories".
#
# Every .repo there is copied into etc/yum.repos.d, unless a file of
# that name is already there (dnf5 gives /etc's copy priority, so it
# is the one that counts). Fails if no .repo file ends up there.
set -euo pipefail

ROOT="${1:-/}"
SRC="${ROOT%/}/usr/share/dnf5/repos.d"
DST="${ROOT%/}/etc/yum.repos.d"

mkdir -p "${DST}"
copied=0
for f in "${SRC}"/*.repo; do
    [ -e "${f}" ] || continue
    name="${f##*/}"
    [ -e "${DST}/${name}" ] && continue
    cp -p "${f}" "${DST}/${name}"
    copied=$((copied + 1))
done

total=0
for f in "${DST}"/*.repo; do
    [ -e "${f}" ] && total=$((total + 1))
done
if [ "${total}" -eq 0 ]; then
    echo "repos-for-builder: no .repo files in ${SRC} or ${DST}." >&2
    exit 1
fi
echo "Repository files for the builder: ${total} (${copied} copied from ${SRC})."
