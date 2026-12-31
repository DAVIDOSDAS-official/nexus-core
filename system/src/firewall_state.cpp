#include "nexus/system/firewall_state.hpp"

#include "nexus/system/process.hpp"

#include <ctime>
#include <sstream>

namespace nexus::system {

namespace {

// The value of "Name=value" in systemctl show's output, or "".
std::string property(const std::string& unit, const std::string& name) {
    std::istringstream lines(unit);
    std::string line;
    while (std::getline(lines, line))
        if (line.rfind(name + "=", 0) == 0) return line.substr(name.size() + 1);
    return "";
}

long long number(const std::string& text) {
    if (text.empty() || text.size() > 18 ||
        text.find_first_not_of("0123456789") != std::string::npos) return 0;
    return std::stoll(text);
}

// Longer than firewalld needs on a slow computer. One that is still
// silent after this is stuck, not starting.
constexpr long long kStartingAtMost = 120LL * 1000 * 1000;

}  // namespace

FirewallState firewallStateFrom(const std::string& answer, const std::string& unit, long long now) {
    // The last line that says something. While it cannot reach firewalld
    // firewall-cmd first prints "Waiting on dbus connection..." (seen on
    // Fedora 45), both when the firewall is off and while it starts.
    std::string said, line;
    std::istringstream lines(answer);
    while (std::getline(lines, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (!line.empty()) said = line;
    }

    if (said == "running") return FirewallState::On;

    const std::string active = property(unit, "ActiveState");
    if (active == "activating" || number(property(unit, "Job")) > 0) return FirewallState::Starting;
    if (said != "not running") return FirewallState::Unknown;
    if (active == "inactive" || active == "failed") return FirewallState::Off;
    if (active == "active") {
        const long long since = number(property(unit, "ActiveEnterTimestampMonotonic"));
        if (since > 0 && now >= since && now - since < kStartingAtMost) return FirewallState::Starting;
    }
    return FirewallState::Unknown;
}

FirewallState readFirewallState() {
    const auto ask = [] {
        return runProgram({"firewall-cmd", "--state"}, mergedErrors()).text;
    };
    const auto judge = [](const std::string& answer) {
        const std::string unit = runProgram(
            {"systemctl", "show", "firewalld.service",
             "--property=ActiveState,Job,ActiveEnterTimestampMonotonic"}, ProgramOptions()).text;
        timespec clock{};
        clock_gettime(CLOCK_MONOTONIC, &clock);
        return firewallStateFrom(answer, unit, clock.tv_sec * 1000000LL + clock.tv_nsec / 1000);
    };
    const FirewallState state = judge(ask());
    // It may have come up between the two questions: ask once more
    // before calling a running service anything but on.
    if (state == FirewallState::Starting || state == FirewallState::Unknown) return judge(ask());
    return state;
}

std::string firewallWord(FirewallState state) {
    switch (state) {
        case FirewallState::On: return "on";
        case FirewallState::Off: return "off";
        case FirewallState::Starting: return "starting";
        case FirewallState::Unknown: break;
    }
    return "unknown";
}

}  // namespace nexus::system
