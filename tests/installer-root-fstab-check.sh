#!/usr/bin/env bash
#
# The installer moves btrfs options off the / line (0.2.32).
#
#     tests/installer-root-fstab-check.sh <source dir>
#
# First F45 install from the local ISO (VM, 2 disks, 7 Dec 2026):
# Anaconda 45.30 wrote "/ btrfs subvol=root,compress=zstd:1,ro,..." and
# systemd-remount-fs failed on the composefs root ("overlay: No changes
# allowed in reconfigure"). The kickstart's root-fstab %post moves such
# options to rootflags= and comments the line out. This runs that
# %post, taken from the parsed TOML exactly as the installer gets it,
# against fake fstabs and boot entries, with a stub `ostree` that
# records what it was asked:
#   - btrfs (what the VM had): set-kargs --replace=rootflags=
#     subvol=root,compress=zstd:1; the / line commented out with a
#     dated note; every other line unchanged;
#   - xfs/LVM (Nexus's own layouts): no ostree call, fstab unchanged;
#   - no / line: no ostree call, fstab unchanged;
#   - no rootflags= yet: --append;
#   - ostree fails: fstab unchanged;
#   - subvol not on the kernel command line, an option off the list,
#     two boot entries that differ: nothing changed;
# and that the %post's three option lists are system/root_fstab.cpp's.
set -uo pipefail

SRC="${1:?source dir}"
CONFIG="${SRC}/image/config-installer.toml"
CPP="${SRC}/system/src/root_fstab.cpp"
WORK="$(mktemp -d)"
trap 'rm -rf "${WORK}"' EXIT

FAILED=0
pass() { echo "PASS: $1"; }
fail() { echo "FAIL: $1"; FAILED=1; }

# The block, from the TOML as parsed (so escapes are what Anaconda sees).
python3 - "${CONFIG}" "${WORK}/post.py" <<'PYEOF' || { echo "FAIL: could not extract the %post"; exit 1; }
import sys, tomllib
contents = tomllib.load(open(sys.argv[1], "rb"))["customizations"]["installer"]["kickstart"]["contents"]
lines = contents.split("\n")
start = [i for i, l in enumerate(lines)
         if l.startswith("%post") and "nexus-install-root-fstab.log" in l]
if len(start) != 1:
    sys.exit("expected one root-fstab %post, found %d" % len(start))
body = []
for line in lines[start[0] + 1:]:
    if line.startswith("%end"):
        break
    body.append(line)
else:
    sys.exit("no %end")
open(sys.argv[2], "w").write("\n".join(body) + "\n")
PYEOF

# Point it at the fake files.
grep -q '^FSTAB = "/etc/fstab"$' "${WORK}/post.py" && grep -q '^ENTRIES = "/boot/loader/entries"$' "${WORK}/post.py" \
    || { echo "FAIL: the %post no longer names /etc/fstab and /boot/loader/entries"; exit 1; }

mkdir -p "${WORK}/bin"
cat > "${WORK}/bin/ostree" <<'EOF'
#!/usr/bin/env bash
printf '%s\n' "$*" >> "${STUB_LOG}"
exit "${STUB_EXIT:-0}"
EOF
chmod +x "${WORK}/bin/ostree"

BTRFS='UUID=30c8 / btrfs subvol=root,compress=zstd:1,ro,x-systemd.device-timeout=0 0 0
UUID=0250 /boot ext4 ro 1 2
UUID=3F47 /boot/efi vfat umask=0077,shortname=winnt 0 2
UUID=30c8 /home btrfs subvol=home,compress=zstd:1,x-systemd.device-timeout=0 0 0'
ARGS='root=UUID=30c8 rootflags=subvol=root rd.luks.uuid=luks-1 rw ostree=/ostree/boot.1/default/abc/0 rhgb quiet'

# run <case> <fstab text> <options line> [<second options line>]
run() {
    local dir="${WORK}/$1"
    mkdir -p "${dir}/entries"
    printf '%s\n' "$2" > "${dir}/fstab"
    cp "${dir}/fstab" "${dir}/fstab.before"
    printf 'title Nexus\noptions %s\n' "$3" > "${dir}/entries/ostree-1.conf"
    if [ "$#" -ge 4 ]; then
        printf 'title Nexus\noptions %s\n' "$4" > "${dir}/entries/ostree-2.conf"
    fi
    sed -e "s|^FSTAB = \"/etc/fstab\"$|FSTAB = \"${dir}/fstab\"|" \
        -e "s|^ENTRIES = \"/boot/loader/entries\"$|ENTRIES = \"${dir}/entries\"|" \
        "${WORK}/post.py" > "${dir}/post.py"
    : > "${dir}/ostree.log"
    PATH="${WORK}/bin:${PATH}" STUB_LOG="${dir}/ostree.log" \
        python3 "${dir}/post.py" > "${dir}/out.log" 2>&1
    echo $? > "${dir}/exit"
}

unchanged() {  # <case> <what>
    local dir="${WORK}/$1"
    if cmp -s "${dir}/fstab" "${dir}/fstab.before" && [ ! -s "${dir}/ostree.log" ] \
       && [ "$(cat "${dir}/exit")" = 0 ]; then
        pass "$2: fstab unchanged, ostree not called"
    else
        fail "$2: changed something"; sed 's/^/    /' "${dir}/out.log" "${dir}/ostree.log"
        diff "${dir}/fstab.before" "${dir}/fstab" | sed 's/^/    /'
    fi
}

# 1. btrfs, as on the VM.
run btrfs "${BTRFS}" "${ARGS}"
D="${WORK}/btrfs"
if [ "$(cat "${D}/ostree.log")" = "admin instutil set-kargs --merge --replace=rootflags=subvol=root,compress=zstd:1" ]; then
    pass "btrfs: kernel arguments get rootflags=subvol=root,compress=zstd:1"
else
    fail "btrfs: ostree was asked: $(cat "${D}/ostree.log")"
fi
if ! grep -q '^UUID=30c8 / ' "${D}/fstab" \
   && grep -Eq '^# [0-9]{4}-[0-9]{2}-[0-9]{2} Nexus: / takes its options from the kernel command line \(rootflags=subvol=root,compress=zstd:1\)' "${D}/fstab" \
   && grep -qxF '# UUID=30c8 / btrfs subvol=root,compress=zstd:1,ro,x-systemd.device-timeout=0 0 0' "${D}/fstab" \
   && [ "$(grep -v '^#' "${D}/fstab")" = "$(grep -v ' / ' "${D}/fstab.before")" ] \
   && [ "$(stat -c %a "${D}/fstab")" = 644 ]; then
    pass "btrfs: / line commented out with a dated note, every other line unchanged"
else
    fail "btrfs: fstab is not as expected"; sed 's/^/    /' "${D}/fstab" "${D}/out.log"
fi

# 2. xfs on LVM: Nexus's own one-disk layout.
run xfs '/dev/mapper/fedora-root / xfs defaults,ro,x-systemd.device-timeout=0 0 0
UUID=0250 /boot ext4 ro 1 2' 'root=/dev/mapper/fedora-root rw'
unchanged xfs "xfs/LVM"

# 3. No / line.
run noroot '# UUID=30c8 / btrfs subvol=root,compress=zstd:1 0 0
UUID=0250 /boot ext4 ro 1 2' "${ARGS}"
unchanged noroot "no / line"

# 4. No rootflags= yet: appended.
run append 'UUID=30c8 / btrfs compress=zstd:1,ro 0 0' 'root=UUID=30c8 rw'
if [ "$(cat "${WORK}/append/ostree.log")" = "admin instutil set-kargs --merge --append=rootflags=compress=zstd:1" ]; then
    pass "no rootflags= yet: --append=rootflags=compress=zstd:1"
else
    fail "no rootflags= yet: ostree was asked: $(cat "${WORK}/append/ostree.log")"
fi

# 5. ostree fails: fstab stays.
STUB_EXIT=1 run ostreefails "${BTRFS}" "${ARGS}"
if cmp -s "${WORK}/ostreefails/fstab" "${WORK}/ostreefails/fstab.before"; then
    pass "ostree fails: fstab unchanged"
else
    fail "ostree fails: fstab changed anyway"
fi

# 5b. Mount flags beside the btrfs options (0.2.33): still moved.
run flags 'UUID=30c8 / btrfs subvol=root,compress=zstd:1,noatime,nofail 0 0' "${ARGS}"
if [ "$(cat "${WORK}/flags/ostree.log")" = "admin instutil set-kargs --merge --replace=rootflags=subvol=root,compress=zstd:1" ] \
   && ! grep -q '^UUID=30c8 / ' "${WORK}/flags/fstab"; then
    pass "noatime,nofail beside compress: compress moved, / line out"
else
    fail "noatime,nofail beside compress: ostree was asked: $(cat "${WORK}/flags/ostree.log")"
fi

# 6. Left alone.
run nosubvol "${BTRFS}" 'root=UUID=30c8 rw'
unchanged nosubvol "subvol not on the kernel command line"
run offlist 'UUID=30c8 / btrfs subvol=root,nodatacow,compress=zstd:1 0 0' "${ARGS}"
unchanged offlist "an option off the list (nodatacow)"
run badvalue 'UUID=30c8 / btrfs subvol=root,compress=lz4 0 0' "${ARGS}"
unchanged badvalue "a value btrfs does not take (compress=lz4)"
run badvalue2 'UUID=30c8 / btrfs subvol=root,discard=on,commit=30s 0 0' "${ARGS}"
unchanged badvalue2 "values btrfs does not take (discard=on, commit=30s)"
run twoentries "${BTRFS}" "${ARGS}" "${ARGS} extra=1"
unchanged twoentries "two boot entries that differ"

# 7. The same lists as the C++.
cpp_list() {  # bare|keyed
    sed -n "/const $1\[\] = {/,/};/p" "${CPP}" | grep -o '"[a-z_-]*"' | tr -d '"' | LC_ALL=C sort | tr '\n' ' '
}
py_list() {
    python3 -c "
import ast, sys
tree = ast.parse(open(sys.argv[1]).read())
for node in tree.body:
    if isinstance(node, ast.Assign) and node.targets[0].id == sys.argv[2]:
        print(' '.join(sorted(ast.literal_eval(node.value))) + ' ')
" "${WORK}/post.py" "$1"
}
if [ -n "$(cpp_list bare)" ] && [ "$(cpp_list bare)" = "$(py_list BARE)" ] \
   && [ -n "$(cpp_list keyed)" ] && [ "$(cpp_list keyed)" = "$(py_list KEYED)" ] \
   && [ -n "$(cpp_list generic)" ] && [ "$(cpp_list generic)" = "$(py_list GENERIC)" ]; then
    pass "the %post's option lists are system/root_fstab.cpp's"
else
    fail "option lists differ: C++ [$(cpp_list bare)| $(cpp_list keyed)| $(cpp_list generic)] vs %post [$(py_list BARE)| $(py_list KEYED)| $(py_list GENERIC)]"
fi

exit "${FAILED}"
