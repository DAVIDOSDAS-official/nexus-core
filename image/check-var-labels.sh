#!/usr/bin/env bash
#
# Would a folder in /var get the wrong SELinux label on a machine that
# only updates?
#
#     ./image/check-var-labels.sh localhost/nexus-os:kde
#
# 0.2.45: tuned-ppd failed at every start on both laptops. An update
# never brings anything into /var, so tuned made /var/log/tuned itself.
# It then got its parent's label (var_log_t, not tuned_log_t), and
# SELinux refused tuned-ppd its log. A container test cannot see this:
# there SELinux is not enforced and the folder comes with the package.
#
# So this compares, in the finished image, for every folder in /var that
# a package brings: the label the policy wants, and the one the folder
# would inherit. Where they differ, a line in tmpfiles.d has to make the
# folder at boot, which gives it the right label. No line: this fails,
# and the weekly build does not publish.
#
# It is not a boot. It does not start any service.

set -uo pipefail

# Looked at on 31 December 2026: removed on a real start with SELinux
# enforcing, then restarted. "right" came back with the right label;
# "unused" was not made again and nothing failed.
KNOWN="
/var/cache/cups                unused
/var/lib/AccountsService       right
/var/lib/alternatives          unused
/var/lib/color                 unused
/var/lib/geoclue               unused
/var/lib/net-snmp              unused
/var/lib/plymouth              came back wrong (var_lib_t); nothing failed
/var/lib/private/systemd       unused
/var/lib/systemd/linger        right
/var/lib/systemd/rfkill        unused
/var/lib/systemd/timesync      unused
/var/spool/cups                right
/var/spool/plymouth            unused
"

if [ "${1:-}" = "--inside" ]; then
    command -v matchpathcon > /dev/null || { echo "No matchpathcon in the image." >&2; exit 2; }
    folders="$(rpm -qa --qf '[%{FILEMODES:perms}\t%{FILENAMES}\n]' |
        sed -n 's/^d[^\t]*\t\(\/var\/.*\)/\1/p' | grep -v '^/var/run/' | sort -u)"
    [ -n "${folders}" ] || { echo "No package folders in /var: not believed." >&2; exit 2; }
    bad=0; seen=0
    while IFS= read -r folder; do
        seen=$((seen + 1))
        wanted="$(matchpathcon -n "${folder}" | cut -d: -f3)"
        inherited="$(matchpathcon -n "$(dirname "${folder}")" | cut -d: -f3)"
        case "${wanted}" in ''|'<<none>>') continue ;; esac
        [ "${wanted}" = "${inherited}" ] && continue
        cat /usr/lib/tmpfiles.d/*.conf | awk -v f="${folder}" \
            '$1 ~ /^[dDvqQLC]/ && ($2 == f || $2 == f "/") {found = 1} END {exit !found}' && continue
        printf '%s\n' "${KNOWN}" | awk -v f="${folder}" '$1 == f {found = 1} END {exit !found}' && continue
        echo "WRONG LABEL AFTER AN UPDATE: ${folder} would be ${inherited}, the policy wants ${wanted}."
        bad=$((bad + 1))
    done <<< "${folders}"
    if [ "${bad}" -gt 0 ]; then
        echo "Give each one a line in /usr/lib/tmpfiles.d, as nexus-tuned.conf does (image/Containerfile)."
        exit 1
    fi
    echo "All ${seen} package folders in /var: made at boot with the right label, or looked at."
    exit 0
fi

IMAGE="${1:-localhost/nexus-os:kde}"
podman image exists "${IMAGE}" || { echo "No image ${IMAGE}." >&2; exit 2; }
podman run --rm --network=none --security-opt label=disable \
    -v "$(readlink -f "$0"):/check.sh:ro" "${IMAGE}" bash /check.sh --inside
