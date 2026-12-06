#!/usr/bin/env bash
#
# Add Nexus's options to the installer's boot menu entries.
#
#     image/installer/boot-options.sh <grub.cfg> [<grub.cfg> ...]
#
# Edits each file in place. Only the entries that install (a `linux`
# line with inst.stage2=) are changed; the troubleshooting ones (basic
# graphics: nomodeset; rescue: inst.rescue) are left as Fedora wrote
# them, because there the text is the point. Each option is added once:
# running this twice changes nothing the second time.
#
# systemd.show_status=error rd.systemd.show_status=error
#   Every entry already has `quiet`, and the installer still scrolled
#   two screens of systemd's "[ OK ]" lines before its first window
#   (filmed in the VM, 1 October). show_status=error hides them and
#   still prints a line when something fails. (Not "auto": auto turns
#   the list back on once boot is slow, and the installer always is.
#   The 0.1.28 test ISO with "auto" showed the whole list, 2 October.)
#
# inst.pauseatsummary (0.2.28, Preview 5 installer plan item 2)
#   bootc-image-builder passes our kickstart as inst.ks=, so Anaconda
#   is in kickstart mode and starts installing by itself once every
#   screen is complete. Until now the only thing that stopped it was
#   the account screen the kickstart leaves unanswered on purpose. With
#   this, the installer always waits for "Begin Installation". Anaconda
#   45.30 (Fedora 45) has it: anaconda_options.txt lists it, and the GUI
#   hub's auto-continue is `automatedInstall and not pause_at_summary`
#   (pyanaconda/ui/gui/hubs/__init__.py), checked 6 Dec 2026. Fedora
#   44's Anaconda (44.30) does not, which is why this waited for 45.
#
# Moved here from build-installer.sh in 0.2.28 so a test can run it on
# a sample menu (tests/installer-boot-options-check.sh).

set -euo pipefail

OPTIONS=(
    systemd.show_status=error
    rd.systemd.show_status=error
    inst.pauseatsummary
)

if [ "$#" -eq 0 ]; then
    echo "Use: $0 <grub.cfg> [<grub.cfg> ...]" >&2
    exit 2
fi

for menu in "$@"; do
    if [ ! -f "${menu}" ]; then
        echo "boot-options: no file ${menu}" >&2
        exit 1
    fi
    for option in "${OPTIONS[@]}"; do
        # The option as a whole word, dots literal.
        word="${option//./\\.}"
        sed -i -E "/^[[:space:]]*linux .*inst\.stage2=/{/nomodeset|inst\.rescue/!{/(^|[[:space:]])${word}([[:space:]]|\$)/!s/\$/ ${option}/}}" "${menu}"
    done
done
