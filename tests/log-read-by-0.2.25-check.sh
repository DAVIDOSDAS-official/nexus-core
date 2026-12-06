#!/usr/bin/env bash
# A history log written by this nexus reads the same in nexus 0.2.25
# (0.2.26: setup's record gained "Add-ons:" and "Add-on-Packages:"; /var
# is shared by every system version, so after a rollback 0.2.25 reads
# it). The reader is 0.2.25's own code (tests/legacy/README.md).
#
#   log-read-by-0.2.25-check.sh <write_log_current> <read_log_0_2_25>
set -uo pipefail
writer="$1"
reader="$2"
work=$(mktemp -d)
trap 'rm -rf "${work}"' EXIT

"${writer}" "${work}/transactions.log" || { echo "FAIL: this version could not write the log"; exit 1; }
grep -q '^Add-ons: codecs, development$' "${work}/transactions.log" ||
    { echo "FAIL: the log has no Add-ons line to test with"; cat "${work}/transactions.log"; exit 1; }

got=$("${reader}" "${work}/transactions.log") || { echo "FAIL: 0.2.25's reader stopped"; exit 1; }
want='when=2026-12-01T10:00:00Z | request=htop | resolved=htop | outcome=applied | exit=0 | kind=install | succeeded=1 | unfinished=0 | packages=htop,
when=2026-12-02T10:00:00Z | request=setup: ffmpeg-free gcc make | resolved=ffmpeg-free gcc make | outcome=staged (rpm-ostree'"'"'s confirmed list; not compared with the machine until it starts the new deployment) | exit=0 | kind=install | succeeded=0 | unfinished=0 | packages=ffmpeg-free,gcc,make,
when=2026-12-04T10:00:00Z | request=setup: codecs | resolved=nothing to install | outcome=recorded | exit=0 | kind=install | succeeded=0 | unfinished=0 | packages=
when=2026-12-03T10:00:00Z | request=setup: nmap | resolved=nmap | outcome=started | exit=0 | kind=install | succeeded=0 | unfinished=1 | packages=nmap,
unfinished=1'
if [ "${got}" != "${want}" ]; then
    echo "FAIL: nexus 0.2.25 reads this version's log differently"
    echo "--- expected:"; printf '%s\n' "${want}"
    echo "--- 0.2.25 read:"; printf '%s\n' "${got}"
    echo "--- the log:"; cat "${work}/transactions.log"
    exit 1
fi
# And exactly as if the Add-on lines were not there.
grep -v -e '^Add-ons:' -e '^Add-on-Packages:' "${work}/transactions.log" > "${work}/without.log"
cmp -s "${work}/transactions.log" "${work}/without.log" && { echo "FAIL: no Add-on lines were taken out"; exit 1; }
without=$("${reader}" "${work}/without.log") || { echo "FAIL: 0.2.25's reader stopped on the log without Add-on lines"; exit 1; }
if [ "${got}" != "${without}" ]; then
    echo "FAIL: 0.2.25 reads the log differently with the Add-on lines than without them"
    diff <(printf '%s\n' "${without}") <(printf '%s\n' "${got}")
    exit 1
fi
echo "PASS: nexus 0.2.25 reads all 4 records of a 0.2.26 log, Add-on lines ignored, nothing else changed"
