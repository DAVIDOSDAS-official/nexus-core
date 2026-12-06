#!/usr/bin/env bash
#
# The installer's install entries get Nexus's boot options; the
# troubleshooting entries do not.
#
#     tests/installer-boot-options-check.sh <source dir>
#
# 0.2.28: build-installer.sh's menu edit moved into
# image/installer/boot-options.sh and gained inst.pauseatsummary
# (Preview 5 installer plan item 2: the installer always waits for
# "Begin Installation"). What this pins down, on a menu laid out like
# the one bootc-image-builder writes (install, test media & install,
# then Troubleshooting: basic graphics, rescue):
#   - both install entries end with systemd.show_status=error,
#     rd.systemd.show_status=error and inst.pauseatsummary, once each;
#   - basic graphics (nomodeset) and rescue (inst.rescue) are left
#     byte for byte, and so is every line that is not a `linux` line;
#   - a second run changes nothing;
#   - an entry that already has one of the options gets only the
#     others (rd.systemd.show_status=error is not taken for
#     systemd.show_status=error);
#   - self-test: a copy of the script without inst.pauseatsummary
#     fails these checks, so they do look for it.
set -u
SRC="${1:-}"
SCRIPT="${SRC}/image/installer/boot-options.sh"
if [ ! -f "${SCRIPT}" ]; then
    echo "Use: $0 <source dir>" >&2
    exit 2
fi

WORK="$(mktemp -d)"
trap 'rm -rf "${WORK}"' EXIT

failures=0
fail() { echo "FAILED: $1"; failures=$((failures + 1)); }
pass() { echo "ok: $1"; }

STAGE='inst.stage2=hd:LABEL=Fedora-45-BaseOS-x86_64'
KS='inst.ks=hd:LABEL=Fedora-45-BaseOS-x86_64:/osbuild.ks'
cat > "${WORK}/grub.cfg" <<EOF
set default="1"
set timeout=60
search --no-floppy --set=root -l 'Fedora-45-BaseOS-x86_64'
menuentry 'Install Nexus-CORE' --class fedora --class gnu-linux --class gnu --class os {
	linux /images/pxeboot/vmlinuz ${STAGE} ${KS} quiet
	initrd /images/pxeboot/initrd.img
}
menuentry 'Test this media & install Nexus-CORE' --class fedora --class gnu-linux --class gnu --class os {
	linux /images/pxeboot/vmlinuz ${STAGE} ${KS} rd.live.check quiet
	initrd /images/pxeboot/initrd.img
}
submenu 'Troubleshooting -->' {
	menuentry 'Install Nexus-CORE in basic graphics mode' --class fedora --class gnu-linux --class gnu --class os {
		linux /images/pxeboot/vmlinuz ${STAGE} ${KS} nomodeset quiet
		initrd /images/pxeboot/initrd.img
	}
	menuentry 'Rescue a Nexus-CORE system' --class fedora --class gnu-linux --class gnu --class os {
		linux /images/pxeboot/vmlinuz ${STAGE} inst.rescue quiet
		initrd /images/pxeboot/initrd.img
	}
}
EOF

OPTS=(systemd.show_status=error rd.systemd.show_status=error inst.pauseatsummary)

# Runs the checks on a script; prints problems, returns how many.
check_script() {
    local script="$1" menu="${WORK}/menu.cfg" problems=0
    cp "${WORK}/grub.cfg" "${menu}"
    if ! bash "${script}" "${menu}"; then
        echo "  the script failed"
        return 1
    fi

    local installs
    installs="$(grep -E '^[[:space:]]*linux .*inst\.stage2=' "${menu}" \
        | grep -v -e nomodeset -e inst.rescue)"
    if [ "$(printf '%s\n' "${installs}" | grep -c .)" != 2 ]; then
        echo "  expected 2 install entries"; problems=$((problems + 1))
    fi
    while IFS= read -r line; do
        for option in "${OPTS[@]}"; do
            count="$(printf '%s\n' "${line}" | tr ' \t' '\n\n' | grep -cx -- "${option}")"
            if [ "${count}" != 1 ]; then
                echo "  ${option} ${count} times in: ${line}"
                problems=$((problems + 1))
            fi
        done
    done <<< "${installs}"

    # Everything else exactly as it was.
    if ! diff <(grep -v -E '^[[:space:]]*linux .*inst\.stage2=' "${WORK}/grub.cfg") \
              <(grep -v -E '^[[:space:]]*linux .*inst\.stage2=' "${menu}") > /dev/null \
       || ! diff <(grep -e nomodeset -e inst.rescue "${WORK}/grub.cfg") \
                 <(grep -e nomodeset -e inst.rescue "${menu}") > /dev/null; then
        echo "  a troubleshooting entry or another line changed"
        problems=$((problems + 1))
    fi

    cp "${menu}" "${WORK}/once.cfg"
    bash "${script}" "${menu}"
    if ! cmp -s "${menu}" "${WORK}/once.cfg"; then
        echo "  a second run changed the menu"
        problems=$((problems + 1))
    fi
    return "${problems}"
}

if out="$(check_script "${SCRIPT}")"; then
    pass "install entries get all three options once; troubleshooting untouched; second run changes nothing"
else
    fail "boot-options.sh:"$'\n'"${out}"
fi

# An entry that already has one option gets only the others.
printf '\tlinux /images/pxeboot/vmlinuz %s quiet rd.systemd.show_status=error\n' "${STAGE}" \
    > "${WORK}/partial.cfg"
bash "${SCRIPT}" "${WORK}/partial.cfg"
expected="$(printf '\tlinux /images/pxeboot/vmlinuz %s quiet rd.systemd.show_status=error systemd.show_status=error inst.pauseatsummary' "${STAGE}")"
if [ "$(cat "${WORK}/partial.cfg")" = "${expected}" ]; then
    pass "an option already there is not added again; rd.systemd.* is not systemd.*"
else
    fail "partial entry became: $(cat "${WORK}/partial.cfg")"
fi

# No file: an error, not a silent pass.
if bash "${SCRIPT}" "${WORK}/nope.cfg" 2> /dev/null; then
    fail "a missing menu file was accepted"
else
    pass "a missing menu file is an error"
fi

# Self-test: without inst.pauseatsummary the checks must fail.
grep -v '^    inst\.pauseatsummary$' "${SCRIPT}" > "${WORK}/no-pause.sh"
if cmp -s "${SCRIPT}" "${WORK}/no-pause.sh"; then
    fail "self-test: could not remove inst.pauseatsummary from a copy"
elif check_script "${WORK}/no-pause.sh" > /dev/null; then
    fail "self-test: a script without inst.pauseatsummary passed"
else
    pass "self-test: a script without inst.pauseatsummary fails"
fi

if [ "${failures}" -ne 0 ]; then
    echo "${failures} check(s) failed."
    exit 1
fi
echo "All checks passed."
