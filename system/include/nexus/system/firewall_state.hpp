#pragma once

#include <string>

namespace nexus::system {

// Whether firewalld protects this machine, and "off" only when that is
// known (0.2.45).
//
// `nexus specs` said "Firewall off" on the Asus (31 Dec 2026) with
// firewalld enabled, and "running" a moment later. `firewall-cmd
// --state` prints "not running" both when firewalld is off and while it
// is still starting: its service has no Type=, so systemd calls it
// active as soon as the program is launched, seconds before it answers
// on a slow computer. So systemd is asked as well.
enum class FirewallState {
    On,
    Off,        // firewall-cmd and systemd both say it does not run
    Starting,   // launched, or about to be, and not answering yet
    Unknown     // anything else: not a reason to say "off"
};

// The pure part. `answer`: what `firewall-cmd --state` printed. `unit`:
// what `systemctl show firewalld.service` printed for the properties
// ActiveState, Job and ActiveEnterTimestampMonotonic, asked after it.
// `now`: the monotonic clock in microseconds, as in that timestamp.
FirewallState firewallStateFrom(const std::string& answer, const std::string& unit, long long now);

// Asks both. For machines with firewall-cmd.
FirewallState readFirewallState();

// "on", "off", "starting", "unknown".
std::string firewallWord(FirewallState state);

}  // namespace nexus::system
