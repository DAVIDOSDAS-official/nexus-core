// nexus doctor, and the machine checks it shares.
//
// Part of the `nexus` tool. Until 0.1.96 this was in cli/src/main.cpp,
// which had grown past 11,000 lines; it was moved here unchanged.

#include "cli.hpp"

#include <nexus/system/leftovers.hpp>
#include <nexus/system/network_firmware.hpp>
#include <nexus/system/rollback.hpp>
#include <nexus/system/root_fstab.hpp>
#include <nexus/system/transaction_log.hpp>

#include <cerrno>
#include <cstring>
#include <thread>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace nexus_cli {

namespace {

// ---------------------------------------------------------------------
// Machine checks for doctor that need no package database.

// The clock. A machine whose clock is behind treats every package
// signed after that date as signed "in the future", and rpm silently
// skips it: on the Asus (1 October), with the clock days behind,
// Firefox and hunspell vanished from the package list, doctor reported
// four broken dependencies, and `why firefox` said "unknown".
nexus::Finding checkClock() {
    nexus::Finding f;
    f.check = "Clock";

    // Two signs. rpm's own complaint -- "signature is not alive ...
    // Not live until <date>" -- is the one that shows: the skipped
    // packages are exactly the newer ones, so the build dates of the
    // packages it does show can all look fine. The newest build date
    // is the second sign, for an rpm that skips without saying so.
    long newest = 0;
    bool notAlive = false;
    // Only where rpm has a database: on Debian or Ubuntu with rpm
    // installed as a tool, a query would create one in ~/.rpmdb.
    const auto built = nexus::system::rpmDatabasePresent()
        ? nexus::system::runCommand("rpm -qa --qf '%{BUILDTIME}\\n' 2>&1", false)
        : nexus::system::ProcessResult{};
    {
        std::istringstream in(built.text);
        std::string line;
        while (std::getline(in, line)) {
            if (line.find("not alive") != std::string::npos ||
                line.find("Not live until") != std::string::npos) {
                notAlive = true;
                continue;
            }
            try {
                newest = std::max(newest, std::stol(line));
            } catch (...) {
            }
        }
    }

    const long now = static_cast<long>(std::time(nullptr));

    std::string ntp, synced, localRtc;
    if (nexus::system::commandExists("timedatectl")) {
        const auto show = nexus::system::runCommand(
            "timedatectl show -p NTP -p NTPSynchronized -p LocalRTC "
            "2>/dev/null", false);
        std::istringstream in(show.text);
        std::string line;
        while (std::getline(in, line)) {
            if (line.rfind("NTP=", 0) == 0) ntp = line.substr(4);
            if (line.rfind("NTPSynchronized=", 0) == 0) synced = line.substr(16);
            if (line.rfind("LocalRTC=", 0) == 0) localRtc = line.substr(9);
        }
    }

    // How far off network time the clock is, as chrony sees it
    // (0.1.61). Network time "on" is not the same as right: Fedora's
    // chrony only set the clock straight in its first three updates,
    // so the Asus woke from sleep three days behind on 1 November,
    // with NTP on, and stayed there -- Firefox refused every HTTPS
    // site. Images from 0.1.61 set it straight whenever it is off;
    // this says so on machines that are off now.
    std::optional<double> offset;
    std::string tracking;
    if (ntp == "yes" && nexus::system::commandExists("chronyc")) {
        const std::string prefix =
            nexus::system::commandExists("timeout") ? "timeout 5 " : "";
        tracking = nexus::system::runCommand(
            prefix + "chronyc -n tracking 2>/dev/null", false).text;
        offset = nexus::system::parseChronyOffset(tracking);
    }
    constexpr double kOffBy = 60.0;  // seconds: past drift, a wrong clock

    // 0.2.4, the Asus (18 November): left on for days, the clock was
    // hours behind, and doctor said "Right" -- network time was "on",
    // and nothing asked whether a server had answered. With none, the
    // clock runs on the hardware clock, which on the Asus loses time
    // (it was 4 h 28 min behind at that boot, and still 5 minutes
    // behind with chrony synchronised).
    const std::optional<bool> following =
        nexus::system::chronyFollowsServer(tracking);
    // Minutes since start: just after a start (or a resume, where the
    // network can take a minute) no answer yet is normal.
    double uptime = 0;
    {
        std::ifstream in("/proc/uptime");
        in >> uptime;
    }
    // The hardware clock against the system clock, in seconds:
    // positive when the hardware clock is behind.
    std::optional<long long> rtcBehind;
    {
        std::ifstream in("/sys/class/rtc/rtc0/since_epoch");
        std::string text((std::istreambuf_iterator<char>(in)),
                         std::istreambuf_iterator<char>());
        if (const auto rtc = nexus::system::parseRtcSinceEpoch(text)) {
            rtcBehind = static_cast<long long>(now) - *rtc;
        }
    }
    constexpr long long kRtcOffBy = 120;  // seconds

    // 0.2.5, the Asus (18 November): the hardware clock had stopped.
    // It read 19:19:14 twice, five seconds apart, and hwclock timed out
    // waiting for its tick. Linux counts time asleep with it, so every
    // sleep was lost whole: asleep 14:32 to 20:14, it woke at 14:32.
    // Two readings 1.2 s apart; doctor waits that long for it.
    std::optional<bool> rtcRunning;
    {
        auto read = [] {
            std::ifstream in("/sys/class/rtc/rtc0/since_epoch");
            std::string text((std::istreambuf_iterator<char>(in)),
                             std::istreambuf_iterator<char>());
            return nexus::system::parseRtcSinceEpoch(text);
        };
        const auto first = read();
        if (first) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1200));
            rtcRunning = nexus::system::rtcIsRunning(first, read(), 1.2);
        }
    }
    // `chronyc makestep` sets it straight now; only with chrony there.
    const std::string stepNow =
        nexus::system::commandExists("chronyc")
            ? "sudo chronyc makestep"
            : "sudo timedatectl set-ntp true";

    if (notAlive || (newest > 0 && now + 3600 < newest)) {
        f.health = nexus::Health::Problem;
        f.detail = "The clock is behind: some installed packages were"
                   " built after the date it shows, and the package"
                   " database skips them.";
        if (offset && *offset > kOffBy) {
            f.detail += " It is " + nexus::system::describeOffset(*offset) +
                        " behind network time.";
        }
        f.examples.push_back("this makes installed programs look missing"
                             " and requirements look broken");
        f.total = 1;
        f.suggestion = ntp == "yes" ? stepNow
                                    : "sudo timedatectl set-ntp true";
    } else if (offset && *offset > kOffBy) {
        f.health = nexus::Health::Problem;
        f.detail = "The clock is " +
                   nexus::system::describeOffset(*offset) +
                   " behind network time and only catching up slowly."
                   " Websites' certificates look not yet valid, and"
                   " newer packages look signed in the future.";
        f.suggestion = stepNow;
    } else if (offset && *offset < -kOffBy) {
        f.health = nexus::Health::Warning;
        f.detail = "The clock is " +
                   nexus::system::describeOffset(*offset) +
                   " ahead of network time and only catching up slowly.";
        f.suggestion = stepNow;
    } else if (rtcRunning == std::optional<bool>(false)) {
        f.health = nexus::Health::Problem;
        f.detail = "The hardware clock has stopped: it reads the same time"
                   " a second apart. Linux measures time asleep with it, so"
                   " every sleep is lost whole -- the machine wakes at the"
                   " time it went to sleep -- and after a shutdown it starts"
                   " at whatever the hardware clock last held.";
        f.examples.push_back("network time sets it straight once a time"
                             " server answers, usually a few minutes after"
                             " the network is back; never without network");
        f.examples.push_back("a hardware fault, not a setting: most often the"
                             " CMOS (RTC) battery, sometimes the firmware");
        f.suggestion = "check the time in the firmware setup (does it move?);"
                       " a firmware update, or a new CMOS battery";
    } else if (ntp == "no") {
        f.health = nexus::Health::Warning;
        f.detail = "Automatic time is off; the clock is only as right as"
                   " whoever last set it.";
        f.suggestion = "sudo timedatectl set-ntp true";
    } else if (localRtc == "yes") {
        f.health = nexus::Health::Warning;
        f.detail = "The hardware clock is kept in local time, as Windows"
                   " does. Fine with Windows on the same machine;"
                   " otherwise it shifts by an hour at daylight-saving"
                   " changes.";
        f.suggestion = "sudo timedatectl set-local-rtc 0   (no Windows"
                       " on this machine)";
    } else if (ntp == "yes" && (following == std::optional<bool>(false) || synced == "no") &&
               uptime > 600) {
        // An offset read with no server is chrony's last estimate, not
        // a measurement: it says nothing about whether the clock is right.
        f.health = nexus::Health::Warning;
        f.detail = "Automatic time is on, but no time server has answered"
                   " since this machine started " +
                   nexus::system::describeOffset(uptime) +
                   " ago. Until one does, the clock is only as right as"
                   " the hardware clock, and nothing corrects it.";
        if (rtcBehind && (*rtcBehind > kRtcOffBy || *rtcBehind < -kRtcOffBy)) {
            f.examples.push_back("the hardware clock disagrees with the system"
                                 " clock by " +
                                 nexus::system::describeOffset(
                                     static_cast<double>(*rtcBehind)));
        }
        f.examples.push_back("no network, or a network that blocks time"
                             " servers (port 123), would do this");
        f.suggestion = "chronyc -n sources   (any with ^* or ^+ is answering)";
    } else if (ntp == "yes" && synced == "no") {
        f.health = nexus::Health::Ok;
        f.detail = "Automatic time is on, not synchronised yet (just started,"
                   " or offline).";
    } else if (ntp == "yes" && localRtc != "yes" && rtcBehind &&
               (*rtcBehind > kRtcOffBy || *rtcBehind < -kRtcOffBy)) {
        // Right now, wrong at the next start: the system clock is
        // synchronised, the hardware clock is not.
        f.health = nexus::Health::Warning;
        f.detail = "Right now, but the hardware clock is " +
                   nexus::system::describeOffset(static_cast<double>(*rtcBehind)) +
                   (*rtcBehind > 0 ? " behind" : " ahead") +
                   ". After a shutdown this machine starts from the hardware"
                   " clock, so it starts wrong until a time server answers.";
        f.examples.push_back("a hardware clock that keeps losing time while the"
                             " machine is off is usually a weak CMOS battery");
        f.suggestion = "sudo hwclock --systohc   (sets it; if it is behind again"
                       " after a night off, the battery is the likely cause)";
    } else if (ntp == "yes") {
        f.health = nexus::Health::Ok;
        f.detail = "Right, and kept right automatically.";
    } else {
        f.health = nexus::Health::Unknown;
        f.detail = "Could not be checked.";
    }
    return f;
}

}  // namespace

// The time zone (0.1.61). With nothing chosen in the installer, the
// machine is on New York time -- hours off almost everywhere else, and
// nothing said so (the Asus, 12 October and 1 November). Not guessed:
// looking it up online stays opt-in (`sudo nexus-timezone auto on`).
// Empty when it cannot be read: a line that says "?" about the time
// zone helps nobody.
// Remote login (0.1.70). Fedora's base image starts sshd, and the
// firewall's public zone lets SSH in: on the Asus (8 November) anyone
// on the same Wi-Fi could try passwords -- "passwordauthentication
// yes". Not SSHole (that needs musl without PAM; Nexus is glibc with
// PAM), but a door a desktop does not need open. Images from 0.1.70
// ship with it closed; this says so on machines where it is open.
std::optional<nexus::Finding> checkRemoteLogin() {
    if (!nexus::system::commandExists("systemctl")) return std::nullopt;
    const auto active = nexus::system::runCommand(
        "systemctl is-active sshd.service 2>/dev/null", false).text;
    nexus::Finding f;
    f.check = "Remote login";
    if (active.rfind("active", 0) != 0) {
        f.health = nexus::Health::Ok;
        f.detail = "Off: nobody can log in to this machine over the network.";
        return f;
    }
    bool firewallLetsIn = true;
    if (nexus::system::commandExists("firewall-cmd")) {
        const auto q = nexus::system::runCommand(
            "firewall-cmd --query-service=ssh 2>/dev/null", false);
        if (q.text.rfind("no", 0) == 0) firewallLetsIn = false;
    }
    f.health = firewallLetsIn ? nexus::Health::Warning : nexus::Health::Ok;
    f.detail = firewallLetsIn
        ? "SSH is on and the firewall lets it in: anyone on your network can try to log in"
          " with your password. Fine if you log in remotely; otherwise close it."
        : "SSH is running, but the firewall keeps it closed to the network.";
    if (firewallLetsIn) f.suggestion = "sudo systemctl disable --now sshd";
    return f;
}

namespace {

// The boot check (0.1.72): did a new system version fail to show the
// desktop, and did Nexus go back? Read from what the check wrote.
std::optional<nexus::Finding> checkBootCheck() {
    const std::string dir = "/var/lib/nexus/boot-check";
    std::error_code ec;
    if (!std::filesystem::exists(dir, ec)) return std::nullopt;

    nexus::Finding f;
    f.check = "Boot check";
    std::string last;
    {
        std::ifstream in(dir + "/failures.log");
        std::string line;
        while (std::getline(in, line)) if (!line.empty()) last = line;
    }
    // "2026-11-08T16:44:29Z <commit> desktop did not start ...; went back to <commit>"
    bool recent = false;
    if (last.size() >= 10) {
        std::tm tm{};
        std::istringstream ts(last.substr(0, 10));
        ts >> std::get_time(&tm, "%Y-%m-%d");
        if (!ts.fail()) {
            const std::time_t when = timegm(&tm);
            recent = std::time(nullptr) - when < 30L * 24 * 3600;
        }
    }
    // A version marked good (last-good written) after the last failure.
    bool goodSince = false;
    if (recent) {
        struct stat good {}, failures {};
        if (::stat((dir + "/last-good").c_str(), &good) == 0 &&
            ::stat((dir + "/failures.log").c_str(), &failures) == 0) {
            goodSince = good.st_mtime > failures.st_mtime;
        }
    }
    if (recent && last.find("TEST:") != std::string::npos) {
        // The test switch (sudo touch /var/lib/nexus/boot-check/test-fail):
        // nothing was wrong; the rollback was asked for.
        f.health = nexus::Health::Ok;
        f.detail = "Test rollback on " + last.substr(0, 10) +
                   " worked: Nexus went back by itself. Nothing was wrong.";
    } else if (recent && last.find("went back") != std::string::npos && goodSince) {
        // A version has started fine since then: the problem is behind
        // (the Asus, 11 November: still warned three days and several
        // good starts after the 8 November rollback).
        f.health = nexus::Health::Ok;
        f.detail = "On " + last.substr(0, 10) + " a version without a desktop was rolled back;"
                   " every version since has started fine.";
    } else if (recent && last.find("went back") != std::string::npos) {
        f.health = nexus::Health::Warning;
        f.detail = "On " + last.substr(0, 10) + " a new system version started without a desktop,"
                   " so Nexus went back to the one that worked. Updating again pulls the same"
                   " version until a fixed one is built.";
        f.suggestion = "nexus update   (check the date of what is offered before taking it)";
    } else if (recent) {
        f.health = nexus::Health::Warning;
        f.detail = "On " + last.substr(0, 10) + " the desktop did not start, and no earlier"
                   " version was known to work, so nothing was changed.";
    } else {
        f.health = nexus::Health::Ok;
        f.detail = "Each new system version is checked at its first start; if the desktop"
                   " does not come up, Nexus goes back to the one that worked.";
    }
    return f;
}

std::optional<nexus::Finding> checkTimezone() {
    if (!nexus::system::commandExists("timedatectl")) return std::nullopt;

    auto zone = nexus::system::runCommand(
        "timedatectl show -p Timezone --value 2>/dev/null", false).text;
    while (!zone.empty() && std::isspace(static_cast<unsigned char>(zone.back()))) {
        zone.pop_back();
    }
    if (zone.empty()) return std::nullopt;

    std::error_code ec;
    const bool chosen =
        std::filesystem::exists("/etc/nexus/timezone-chosen", ec);

    nexus::Finding f;
    f.check = "Time zone";
    if (nexus::system::timezoneNotChosen(zone, chosen)) {
        f.health = nexus::Health::Warning;
        f.detail = zone + ", what the installer sets when nothing is"
                   " chosen. Anywhere else the clock shows the wrong"
                   " hour.";
        f.suggestion = "nexus-timezone pick   (New York is right: "
                       "sudo nexus-timezone keep)";
    } else {
        f.health = nexus::Health::Ok;
        f.detail = zone + ".";
    }
    return f;
}

nexus::Finding checkMemory() {
    nexus::Finding f;
    f.check = "Memory";
    std::ifstream in("/proc/meminfo");
    std::string key;
    long value = 0;
    std::string unit;
    long total = 0, available = -1;
    while (in >> key >> value >> unit) {
        if (key == "MemTotal:") total = value;
        if (key == "MemAvailable:") available = value;
    }
    if (total <= 0 || available < 0) {
        f.health = nexus::Health::Unknown;
        f.detail = "Could not be read.";
        return f;
    }
    const long usedMb = (total - available) / 1024;
    const long totalMb = total / 1024;
    const long percentFree = available * 100 / total;
    f.detail = std::to_string(usedMb) + " MB in use of " +
               std::to_string(totalMb) + " MB (" +
               std::to_string(percentFree) + "% free).";
    if (percentFree < 5) {
        f.health = nexus::Health::Problem;
        f.detail += " Almost none left; programs will be slow or closed.";
        f.suggestion = "close something, or: nexus services";
    } else if (percentFree < 15) {
        f.health = nexus::Health::Warning;
        f.detail += " Running low.";
    } else {
        f.health = nexus::Health::Ok;
    }
    return f;
}

// Storage. Not "/": on an image-based system that is the read-only
// image itself and always shows 100% full. Your files and everything
// added live under /var; old system versions under /boot.
nexus::Finding checkStorage() {
    nexus::Finding f;
    f.check = "Storage";

    struct Place { const char* path; const char* name; };
    const Place places[] = {{"/var", "your files and apps"},
                            {"/boot", "system versions"}};

    nexus::Health worst = nexus::Health::Ok;
    std::string details;
    std::set<unsigned long> seen;

    for (const auto& p : places) {
        struct statvfs st{};
        if (::statvfs(p.path, &st) != 0 || st.f_blocks == 0) {
            continue;
        }
        if (!seen.insert(st.f_fsid).second) {
            continue;
        }
        const double size = double(st.f_blocks) * st.f_frsize;
        const double free = double(st.f_bavail) * st.f_frsize;
        const int pct = int(free * 100.0 / size);
        char buf[160];
        std::snprintf(buf, sizeof buf, "%s: %.1f GB free of %.1f GB",
                      p.name, free / 1e9, size / 1e9);
        if (!details.empty()) details += "; ";
        details += buf;
        // /boot is small by design (2 GB on the Asus) and holds only
        // a few kernels, so it is judged by share alone; /var by share
        // and by size. The Asus's 1.6 GB free of 2.0 GB was a warning
        // under the old size rule (1 October).
        const bool small = std::string(p.path) == "/boot";
        if (pct < 3 || (!small && free < 1e9)) {
            worst = nexus::Health::Problem;
        } else if ((pct < (small ? 15 : 10) || (!small && free < 5e9)) &&
                   worst == nexus::Health::Ok) {
            worst = nexus::Health::Warning;
        }
    }

    if (details.empty()) {
        f.health = nexus::Health::Unknown;
        f.detail = "Could not be read.";
        return f;
    }
    f.health = worst;
    f.detail = details + ".";
    if (worst != nexus::Health::Ok) {
        f.suggestion = "nexus largest";
    }
    return f;
}

// The / line in /etc/fstab on a composefs root (0.2.32, first F45
// install from the local ISO, 7 Dec: systemd-remount-fs.service
// failed, "overlay: No changes allowed in reconfigure", and btrfs
// compression on / was never on). Installs from 0.2.32 ISOs are fixed
// by the installer; machines installed before are fixed here, only
// with `sudo nexus doctor --apply`. The rules are in
// system/root_fstab.cpp.
struct RootFstabCheck {
    std::optional<nexus::Finding> finding;
    nexus::system::RootFstabPlan plan;
    std::string savedArgs;   // rpm-ostree kargs; empty if unreadable
    bool fromSaved = false;  // planned from savedArgs, not /proc/cmdline
};

std::string today() {
    char buffer[16] = {};
    const std::time_t now = std::time(nullptr);
    std::tm local{};
    localtime_r(&now, &local);
    std::strftime(buffer, sizeof buffer, "%Y-%m-%d", &local);
    return buffer;
}

// Only where / is an overlay (composefs): elsewhere the / line is
// applied to the disk itself and its options are fine.
bool rootIsOverlay() {
    std::istringstream in(readWholeFile("/proc/self/mounts"));
    std::string line, type;
    while (std::getline(in, line)) {
        std::istringstream fields(line);
        std::string source, target, fstype;
        fields >> source >> target >> fstype;
        if (target == "/") type = fstype;
    }
    return type == "overlay";
}

// The kernel arguments the next start will use, as rpm-ostree keeps
// them (0.2.33, code review of 0.2.32: /proc/cmdline is this start's,
// which differs after a rootflags= typed at the boot menu or with an
// update waiting; `rpm-ostree kargs --replace/--append` edits the saved
// ones). Empty when they cannot be read.
std::string savedKernelArgs() {
    if (!nexus::system::commandExists("rpm-ostree")) return "";
    const auto saved = nexus::system::runProgram({"rpm-ostree", "kargs"});
    if (saved.exitCode != 0) return "";
    std::string text = saved.text;
    while (!text.empty() && (text.back() == '\n' || text.back() == ' ')) {
        text.pop_back();
    }
    return text;
}

// The report reads this start's kernel command line; only --apply asks
// rpm-ostree for the saved one, which it then changes (0.2.34, cloud
// review: plain `nexus doctor` ran `rpm-ostree kargs` on every overlay
// root, and the "nothing changes without --apply" test counts that
// as asking for a change).
RootFstabCheck checkRootFstab(bool apply) {
    RootFstabCheck result;
    if (!rootIsOverlay()) return result;
    if (apply) result.savedArgs = savedKernelArgs();
    result.fromSaved = !result.savedArgs.empty();
    result.plan = nexus::system::planRootFstab(
        readWholeFile("/etc/fstab"),
        result.fromSaved ? result.savedArgs : readWholeFile("/proc/cmdline"),
        today());
    using V = nexus::system::RootFstabVerdict;
    const auto& plan = result.plan;
    if (plan.verdict == V::NoRootLine || plan.verdict == V::Fine) {
        return result;
    }
    nexus::Finding f;
    f.check = "Root mount";
    f.health = nexus::Health::Warning;
    f.examples.push_back("/etc/fstab: " + plan.line);
    f.total = 1;
    if (plan.verdict == V::Leave) {
        f.detail = "/ is read-only (composefs) and refuses the "
                   "filesystem options in its /etc/fstab line: "
                   "systemd-remount-fs fails. " + plan.reason +
                   " Nexus will not change this by itself.";
        result.finding = f;
        return result;
    }
    if (plan.verdict == V::AlreadyThere) {
        // 0.2.34, cloud review: 0.2.33 called this fine. The overlay
        // refuses every filesystem option on a remount, also one the
        // kernel already mounted the disk with.
        f.detail = "/ is read-only (composefs) and refuses the options in"
                   " its /etc/fstab line, though the kernel already mounts"
                   " it with them (rootflags=" + plan.rootflags + "): "
                   "systemd-remount-fs fails. --apply comments out the / "
                   "line; the kernel command line stays as it is.";
    } else {
        std::string moving;
        for (const auto& option : plan.moving) {
            moving += (moving.empty() ? "" : ",") + option;
        }
        f.detail = "/ is read-only (composefs) and refuses " + moving +
                   " from /etc/fstab: systemd-remount-fs fails and the "
                   "option is not on. --apply comments out the / line and "
                   "puts the option on the kernel command line "
                   "(rootflags=" + plan.rootflags +
                   "); it is on from the next start.";
    }
    f.suggestion = "sudo nexus doctor --apply";
    result.finding = f;
    return result;
}

// Write a file and force it to disk before anything relies on it
// (0.2.33, code review: a power cut after an unsynced rename can leave
// an empty /etc/fstab, and then /home is not mounted).
bool writeDurably(const std::string& path, const std::string& text,
                  std::string& error) {
    const int fd = ::open(path.c_str(),
                          O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC | O_NOFOLLOW,
                          0644);
    if (fd < 0) {
        error = path + ": " + std::strerror(errno);
        return false;
    }
    bool ok = ::fchmod(fd, 0644) == 0;
    std::size_t done = 0;
    while (ok && done < text.size()) {
        const ssize_t n = ::write(fd, text.data() + done, text.size() - done);
        if (n < 0 && errno == EINTR) continue;
        ok = n > 0;
        if (ok) done += static_cast<std::size_t>(n);
    }
    ok = ok && ::fsync(fd) == 0;
    if (!ok) error = path + ": " + std::strerror(errno);
    if (::close(fd) != 0 && ok) {
        error = path + ": " + std::strerror(errno);
        ok = false;
    }
    return ok;
}

// Replace /etc/fstab whole: a new file beside it, synced, renamed over
// it, then /etc synced so the rename itself survives a power cut.
bool replaceFstab(const std::string& text, std::string& error) {
    const std::string fresh = "/etc/fstab.nexus-new";
    if (!writeDurably(fresh, text, error)) {
        ::unlink(fresh.c_str());
        return false;
    }
    if (::rename(fresh.c_str(), "/etc/fstab") != 0) {
        error = std::string("/etc/fstab: ") + std::strerror(errno);
        ::unlink(fresh.c_str());
        return false;
    }
    const int dir = ::open("/etc", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (dir >= 0) {
        ::fsync(dir);
        ::close(dir);
    }
    return true;
}

// --apply for the finding above (0.2.33 order, code review of 0.2.32):
// /etc/fstab first, then the kernel arguments. rpm-ostree makes a new
// boot entry for the arguments and may copy /etc into it as it does;
// an fstab written after that could stay behind in the old entry, and
// the / line would be back at the next start. If the arguments cannot
// be changed, the old fstab is put back. A run cut off between the two
// leaves the / line commented out with compression still off: how the
// machine already runs, minus the failed service. Recorded in root's
// history log with the undo command.
int applyRootFstab(const RootFstabCheck& check) {
    const auto& plan = check.plan;
    if (::geteuid() != 0) {
        std::cout << "--apply changes /etc/fstab and the kernel command "
                     "line: run it as root (sudo nexus doctor --apply).\n";
        return 1;
    }
    using V = nexus::system::RootFstabVerdict;
    const bool changeKargs = plan.verdict == V::Move;
    if (!check.fromSaved) {
        std::cout << "The saved kernel arguments could not be read "
                     "(rpm-ostree kargs); nothing was changed.\n";
        return 1;
    }

    char stamp[32] = {};
    const std::time_t now = std::time(nullptr);
    std::tm local{};
    localtime_r(&now, &local);
    std::strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", &local);
    const std::string backup = std::string("/etc/fstab.before-nexus-") + stamp;
    // One rpm-ostree call that takes the old rootflags= out and puts the
    // new one in (0.2.34, cloud review of 0.2.33). Not --replace: rpm-ostree
    // reads `--replace=rootflags=subvol=root,...` as KEY=OLD=NEW, looks
    // for a "rootflags=subvol" and fails, so --apply could never work on
    // btrfs. (The installer's `ostree admin instutil set-kargs --replace`
    // takes everything after the first '=' as the value; the Asus install
    // of 7 Dec shows it working.) --delete=KEY=VALUE removes only that
    // exact argument, so the result is the same whichever rpm-ostree does
    // first.
    std::vector<std::string> kargsArgv = {"rpm-ostree", "kargs"};
    std::string undoKargs;
    if (plan.hadRootflags) {
        kargsArgv.push_back("--delete=rootflags=" + plan.rootflagsBefore);
        undoKargs = " --delete=rootflags=" + plan.rootflags +
                    " --append=rootflags=" + plan.rootflagsBefore;
    } else {
        undoKargs = " --delete=rootflags=" + plan.rootflags;
    }
    kargsArgv.push_back("--append=rootflags=" + plan.rootflags);
    std::string undo = "sudo cp " + backup + " /etc/fstab";
    if (changeKargs) undo += " && sudo rpm-ostree kargs" + undoKargs;

    nexus::system::TransactionRecord record;
    record.when = nexus::system::currentTimestamp();
    record.request = "doctor --apply: / line in /etc/fstab";
    record.kind = nexus::system::TransactionKind::Install;
    record.resolved = (changeKargs ? "rootflags=" + plan.rootflags + ", "
                                   : std::string()) +
                      "/ line commented out; undo: " + undo;
    const std::string log = nexus::system::defaultTransactionLog();
    const std::string marker = nexus::system::beginTransaction(log, record);
    auto finish = [&](bool ok, const std::string& outcome) {
        record.outcome = outcome;
        record.succeeded = ok;
        record.exitCode = ok ? 0 : 1;
        nexus::system::finishTransaction(log, marker, record);
        return ok ? 0 : 1;
    };

    const std::string old = readWholeFile("/etc/fstab");
    std::string error;
    if (old.empty() || !writeDurably(backup, old, error)) {
        std::cout << "/etc/fstab could not be copied (" << error
                  << "); nothing was changed.\n";
        return finish(false, "failed, nothing changed");
    }
    if (!replaceFstab(plan.newFstab, error)) {
        std::cout << "/etc/fstab could not be written (" << error
                  << "); it is as it was, and the kernel command line was "
                     "not touched.\n";
        return finish(false, "failed, nothing changed");
    }
    std::cout << "/etc/fstab: the / line is commented out (the old file is "
              << backup << ").\n";

    if (!changeKargs) {
        std::cout << "The kernel command line already has these options; "
                     "it is not changed.\nRestart to finish. To undo: "
                  << undo << "\n(This is also in `nexus history`.)\n";
        return finish(true, "changed, restart to finish");
    }
    std::string shown;
    for (std::size_t i = 2; i < kargsArgv.size(); ++i) shown += " " + kargsArgv[i];
    std::cout << "Kernel command line: rpm-ostree kargs" << shown << "\n";
    const auto kargs = nexus::system::runProgram(
        kargsArgv, nexus::system::mergedErrors());
    if (kargs.exitCode != 0) {
        std::cout << kargs.text
                  << "The kernel command line could not be changed.\n";
        if (replaceFstab(old, error)) {
            std::cout << "/etc/fstab is back as it was; nothing is changed.\n";
            return finish(false, "failed, fstab put back");
        }
        std::cout << "/etc/fstab could not be put back (" << error
                  << "). To do it: sudo cp " << backup << " /etc/fstab\n";
        return finish(false, "failed, fstab not put back: copy " + backup);
    }
    std::cout << "Restart to finish. To undo: " << undo << "\n"
              << "(This is also in `nexus history`.)\n";
    return finish(true, "changed, restart to finish");
}

nexus::Finding checkServices() {
    nexus::Finding f;
    f.check = "Services";
    auto result = nexus::system::readServices();
    if (!result.error.empty() || !result.systemdRunning) {
        f.health = nexus::Health::Unknown;
        f.detail = "Could not be read.";
        return f;
    }
    if (result.failedCount == 0) {
        f.health = nexus::Health::Ok;
        f.detail = std::to_string(result.enabled) +
                   " start at boot; none has failed.";
        return f;
    }
    f.health = nexus::Health::Warning;
    f.detail = std::to_string(result.failedCount) + " service(s) failed.";
    for (const auto& s : result.services) {
        if (s.failed && f.examples.size() < 5) {
            f.examples.push_back(s.name);
        }
    }
    f.total = result.failedCount;
    f.suggestion = "systemctl --failed";
    return f;
}

// A network card with no driver (0.2.14, the Acer, 25 Nov 2026: an
// Intel AX211 with no Wi-Fi at all, because its firmware file was not
// in the image; it took an hour to find). One finding per such card,
// naming the firmware the kernel asked for when its log says.
// Nothing when lspci is not there (it is in the image: pciutils).
std::vector<nexus::Finding> checkNetworkCards() {
    std::vector<nexus::Finding> findings;
    if (!nexus::system::commandExists("lspci")) return findings;

    nexus::system::ProgramOptions options;
    options.input = "";
    options.timeoutSeconds = 20;
    const auto listed =
        nexus::system::runProgram({"lspci", "-D", "-nnk"}, options);
    if (!listed.ran || !listed.ok) return findings;

    const auto cards = nexus::system::parseLspciNetworkCards(listed.text);
    if (cards.empty()) return findings;

    std::vector<nexus::system::NetworkCard> broken;
    for (const auto& card : cards) {
        if (card.driverInUse.empty()) broken.push_back(card);
    }

    if (broken.empty()) {
        nexus::Finding f;
        f.check = "Network cards";
        f.health = nexus::Health::Ok;
        f.detail = std::to_string(cards.size()) +
                   (cards.size() == 1 ? " card, with its driver."
                                      : " cards, each with its driver.");
        return {f};
    }

    // Read once, only when needed. wheel members can usually read the
    // kernel log; anyone else gets an empty answer and is told what to
    // run instead.
    const auto journal = nexus::system::runProgram(
        {"journalctl", "-k", "-b", "--no-pager", "-o", "cat"}, options);
    const bool logRead = journal.ran && journal.ok && !journal.text.empty();

    for (const auto& card : broken) {
        const auto log = logRead
            ? nexus::system::readCardLog(journal.text, card.address)
            : nexus::system::CardLog{};

        nexus::Finding f;
        f.check = "Network card";
        f.health = nexus::Health::Problem;
        f.detail = std::string(card.wireless() ? "Wi-Fi" : "Ethernet") +
                   " card " +
                   nexus::system::printable(nexus::system::cardName(card, log)) +
                   " has no driver";

        if (!log.missingFirmware.empty()) {
            f.detail += ": the firmware file " +
                        nexus::system::printable(log.missingFirmware) +
                        " is missing.";
            // The Nexus way to add it (David, 26 Nov), rather than
            // rpm-ostree by hand: it shows the plan, and says when a
            // restart is needed.
            f.suggestion =
                nexus::system::firmwareProviderCommand(log.missingFirmware) +
                "   (names the package; then: sudo nexus install"
                " <package> --apply)";
        } else if (!logRead) {
            f.detail += ". The kernel log, which would say why, could "
                        "not be read.";
            f.suggestion = "sudo journalctl -k -b | grep -i firmware";
        } else {
            f.detail += ", and the kernel log names no missing firmware.";
            f.suggestion = "lspci -nnk";
        }

        // The commands above need the internet, and this card was the
        // way to it (the Acer had no other: David got online over USB
        // tethering). Said when no network card has its driver.
        if (broken.size() == cards.size()) {
            f.examples.push_back(
                "No network card here works, and the command below "
                "needs the internet.");
            f.examples.push_back(
                "Get online first: USB tethering from a phone, or an "
                "Ethernet cable (a USB Ethernet adapter if there is no port).");
        }

        findings.push_back(std::move(f));
    }

    return findings;
}

}  // namespace

int commandDoctor(
    const SourceSummary& source,
    const std::vector<Component>& installed,
    const nexus::hardware::HardwareInfo& hardware,
    const nexus::hardware::EncryptionReport& encryption,
    const std::set<std::string>& roots,
    bool havePackages,
    const std::set<std::string>& protectedIds,
    bool apply
) {
    std::vector<nexus::Finding> findings;

    // What is running comes before what it reports. Every finding
    // below describes a machine as seen by this binary, and knowing
    // which binary that is has to come first -- a report from an
    // unknown build cannot be checked against anything.
    nexus::Finding build;

    build.check = "Nexus build";
    build.detail =
        std::string("nexus ") + NEXUS_VERSION +
        " (" + NEXUS_COMMIT + ").";

    // A build that does not know its own commit cannot be matched to
    // the source it came from, which is exactly the question worth
    // asking when something here looks wrong.
    if (std::string(NEXUS_COMMIT).find("unknown") != std::string::npos) {
        build.health = nexus::Health::Warning;
        build.detail += " This build carries no commit, so it cannot"
                        " be matched to a source tree.";
    } else if (std::string(NEXUS_COMMIT).find("-dirty") !=
               std::string::npos) {
        build.health = nexus::Health::Warning;
        build.detail += " Built from a modified tree.";
    } else {
        build.health = nexus::Health::Ok;
    }

    findings.push_back(std::move(build));

    // The clock before the package database: when it is behind, the
    // database is read with packages missing, and everything below
    // that depends on it is wrong in ways that look like real faults.
    const nexus::Finding clock = checkClock();
    const bool clockBehind = clock.health == nexus::Health::Problem;
    findings.push_back(clock);
    if (auto zone = checkTimezone()) findings.push_back(std::move(*zone));
    if (auto ssh = checkRemoteLogin()) findings.push_back(std::move(*ssh));
    if (auto boot = checkBootCheck()) findings.push_back(std::move(*boot));

    // Whether the system can be examined at all: every finding
    // below this one is worthless if it failed.
    nexus::Finding source_;

    source_.check = "Package database";

    if (havePackages && !source.incomplete.empty()) {
        source_.health = nexus::Health::Warning;
        source_.detail =
            std::to_string(source.components.size()) +
            " components read from " + source.name +
            ", but the read was incomplete.";
        source_.examples.push_back(source.incomplete);
        source_.total = 1;
        source_.suggestion = "nexus doctor   (again; if it persists, "
                             "rpm -qa | wc -l)";
    } else if (havePackages) {
        source_.health = nexus::Health::Ok;
        source_.detail =
            std::to_string(source.components.size()) +
            " components read from " + source.name + ".";
    } else {
        source_.health = nexus::Health::Problem;
        source_.detail = "No package database could be read.";
        source_.suggestion = "nexus scan";
    }

    findings.push_back(std::move(source_));

    nexus::Finding metal;

    metal.check = "Hardware";

    if (hardware.unreadable.empty()) {
        metal.health = nexus::Health::Ok;
        metal.detail =
            std::to_string(hardware.capabilities().size()) +
            " capabilities detected.";
    } else {
        // Unreadable is not broken. A container has no EFI variables
        // and that is correct, not a fault.
        metal.health = nexus::Health::Warning;
        metal.detail =
            std::to_string(hardware.unreadable.size()) +
            " thing(s) could not be read.";
        metal.examples = hardware.unreadable;
        metal.total = hardware.unreadable.size();
        metal.suggestion = "nexus hardware";
    }

    findings.push_back(std::move(metal));

    // What is protected when the machine is off. Full-disk encryption
    // does nothing while it is running and nothing against root, so
    // the finding says what it covers rather than declaring the
    // system encrypted.
    nexus::Finding locked;

    locked.check = "Encryption";

    if (!encryption.unreadable.empty()) {
        locked.health = nexus::Health::Unknown;
        locked.detail = "Could not be determined.";
        locked.examples = encryption.unreadable;
        locked.total = encryption.unreadable.size();
    } else if (encryption.root == nexus::hardware::Encrypted::Unknown) {
        // Not known is not "no". This used to fall into the branch
        // below, so a root the detector could not see through was
        // announced as readable by anyone with the disk -- a warning
        // stated as fact, on a machine that had asked for its disk
        // passphrase on the same boot.
        locked.health = nexus::Health::Unknown;
        locked.detail =
            "Could not tell what the root filesystem is stored on.";
        locked.suggestion = "lsblk -o NAME,TYPE,FSTYPE,MOUNTPOINTS";
    } else if (encryption.root != nexus::hardware::Encrypted::Yes) {
        locked.health = nexus::Health::Warning;
        locked.detail =
            "The root filesystem is not encrypted; anyone with the "
            "disk can read it.";
    } else if (encryption.swapLeaksMemory()) {
        // The gap almost nobody notices.
        locked.health = nexus::Health::Warning;
        locked.detail =
            "Root is encrypted, swap is not.";
        locked.examples.push_back(
            "swap holds memory contents in plain text on disk");
        locked.total = 1;
    } else {
        locked.health = nexus::Health::Ok;

        locked.detail = "Root";

        if (encryption.homeIsSeparate) {
            locked.detail +=
                encryption.home == nexus::hardware::Encrypted::Yes
                    ? " and home"
                    : " but not home";
        }

        if (encryption.hasSwap) {
            locked.detail +=
                encryption.swap == nexus::hardware::Encrypted::Yes
                    ? " and swap"
                    : "";
        }

        locked.detail += " encrypted";

        if (!encryption.method.empty()) {
            locked.detail += " (" + encryption.method + ")";
        }

        locked.detail +=
            ". This protects the machine when it is off, not while it "
            "is running.";
    }

    findings.push_back(std::move(locked));

    findings.push_back(checkMemory());
    findings.push_back(checkStorage());
    findings.push_back(checkServices());
    RootFstabCheck rootFstab = checkRootFstab(apply);
    if (rootFstab.finding) findings.push_back(std::move(*rootFstab.finding));
    for (auto& card : checkNetworkCards()) findings.push_back(std::move(card));

    if (havePackages && !source.incomplete.empty()) {
        // Not judged. Every "nothing installed satisfies this" would be
        // a claim about packages this read never saw -- 305 of them,
        // on the laptop where this was found, libsystemd included.
        nexus::Finding deps;

        deps.check = "Dependencies";
        deps.health = nexus::Health::Unknown;
        deps.detail =
            "Not judged: the package list was read incompletely, so "
            "anything it lacks may be missing from the read rather "
            "than from the machine.";

        findings.push_back(std::move(deps));
    } else if (havePackages) {
        const auto detail = nexus::diagnose(
            installed, roots,
            buildDetector(),
            protectedIds);

        for (nexus::Finding finding : detail.findings) {
            // With the clock behind, "nothing installed satisfies this"
            // is the database skipping packages, not the machine
            // missing them (the Asus, 1 October). Said as what it is.
            if (clockBehind && finding.health == nexus::Health::Problem) {
                finding.health = nexus::Health::Unknown;
                finding.detail =
                    "Not judged while the clock is behind (see Clock): " +
                    finding.detail;
            }
            // "Unused" with nothing to judge it against is a question
            // mark on a healthy machine (the Asus, 2 November): on an
            // image-based system nothing records what was wanted, so
            // the line could never say anything. Shown only when it can.
            if (finding.check == "Unused" &&
                finding.health == nexus::Health::Unknown) {
                continue;
            }
            findings.push_back(finding);
        }
    }

    // Whether this machine can receive updates at all.
    //
    // An image-based system updates by pulling a newer image from
    // where it was installed from. Installed from a local build,
    // there is nowhere to pull from and no fix can ever arrive --
    // which nothing else reports, because everything works.
    if (nexus::system::commandExists("bootc")) {
        // --format=json is not understood by every version, and a
        // check that gives up without saying why is a check that
        // reports a healthy machine it never examined.
        auto status = nexus::system::runCommand(
            "bootc status --format=yaml 2>/dev/null", false);

        if (!status.ok || status.text.empty()) {
            status = nexus::system::runCommand(
                "bootc status 2>/dev/null", false);
        }

        // bootc status needs root. Run as a normal user -- which is
        // how anybody runs doctor -- it printed nothing, and this
        // check reported "did not report a status" on every machine,
        // including the one it exists for: installed from localhost
        // and unable ever to update. Found in the VM on 22 September.
        //
        // rpm-ostree reads the same deployment and answers without
        // root, and its output names the image the machine came from,
        // which is all the localhost test below looks for.
        if (!status.ok || status.text.empty()) {
            status = nexus::system::runCommand(
                "rpm-ostree status 2>/dev/null", false);
        }

        nexus::Finding updates;

        updates.check = "Updates";

        // The booted deployment's origin: what this machine updates
        // from, the same answer `nexus rebase` and `nexus update` use.
        std::string origin;
        for (const auto& d : readDeployments()) {
            if (d.booted) {
                origin = d.image;
                break;
            }
        }

        if (!status.ok || status.text.empty()) {
            updates.health = nexus::Health::Unknown;
            updates.detail =
                "bootc is present but did not report a status.";

            if (::geteuid() != 0) {
                updates.suggestion = "sudo nexus doctor";
            }
        } else if (nexus::system::followsLocalImage(origin, status.text)) {
            // 0.2.35, the Asus (16 Dec): this searched the whole status
            // for "localhost/", and the rollback entry of a machine
            // installed from a local ISO and rebased to ghcr.io still
            // names the local image. The booted origin decides now.
            updates.health = nexus::Health::Warning;
            updates.detail =
                "Installed from a local image, so there is nowhere "
                "to update from.";
            updates.examples.push_back(
                "no fix can reach this machine, however urgent");
            updates.total = 1;
        } else {
            // Which command updates this machine depends on what has
            // been added to it.
            //
            // bootc upgrade refuses a deployment with packages layered
            // on top ("contains local rpm-ostree modifications"), and
            // layering is exactly what `nexus install` and first-boot
            // setup do on an image-based system. So the advice used to
            // be right for a machine nobody had set up and wrong for
            // every machine that had been -- found on a laptop on 23
            // September with six packages layered at first boot.
            // rpm-ostree upgrade pulls the new image and puts the
            // layered packages back on top of it.
            const auto ostree = nexus::system::runCommand(
                "rpm-ostree status 2>/dev/null", false);
            const bool layered =
                ostree.ok &&
                (ostree.text.find("LayeredPackages:") !=
                     std::string::npos ||
                 ostree.text.find("LocalPackages:") !=
                     std::string::npos);

            updates.health = nexus::Health::Ok;

            // `nexus update` is the way in, either way (0.1.63): it
            // runs rpm-ostree upgrade, which keeps layered packages,
            // and it writes the update to `nexus history`. Suggesting
            // `bootc upgrade` sent people around Nexus, so the update
            // never showed in history (seen on the Asus, 2 November).
            //
            // "Signed" is said only where it is checked (0.1.95,
            // round-4 audit L1): this line said "new signed images" on
            // every machine, also one that follows its image without a
            // signature check, while `nexus security` on the same
            // machine warned about exactly that. One answer now
            // (updateSigningOf), and a warning here too.
            const nexus::system::UpdateSigning signing = updateSigningOf(origin);
            if (signing == nexus::system::UpdateSigning::PolicyMissing) {
                updates.health = nexus::Health::Warning;
                updates.detail =
                    "Image-based, but updates are not checked against the "
                    "Nexus key: signed: is set and the policy does not "
                    "require the key.";
                updates.suggestion = "sudo python3 /usr/libexec/nexus/merge-policy";
            } else if (signing == nexus::system::UpdateSigning::NotChecked) {
                updates.health = nexus::Health::Warning;
                updates.detail =
                    "Image-based, but updates are not signature-checked.";
                updates.suggestion = "sudo nexus rebase signed --apply";
            } else {
                const bool checked =
                    signing == nexus::system::UpdateSigning::Enforced ||
                    signing == nexus::system::UpdateSigning::OtherSigned;
                updates.detail =
                    layered ? "Image-based, with packages added on top;"
                              " updating keeps them."
                            : checked
                                ? "Image-based; updates are new signed images."
                                : "Image-based; updates are new images.";
                updates.suggestion = "nexus update   (take it: sudo nexus update --apply)";
            }
        }

        findings.push_back(std::move(updates));

        // Packages an add-on no longer uses (0.2.25, Preview 4). A
        // machine set up before an add-on changed keeps what it layered
        // then: the Acer still had the xournalpp RPM (186 packages with
        // texlive) and the full git after 0.2.18 moved to Flathub and
        // git-core. Named, with the commands to swap; nothing is changed.
        for (const auto& d : readDeployments()) {
            if (!d.booted) continue;
            const auto leftovers = nexus::system::findAddOnLeftovers(d.layered);
            if (leftovers.empty()) break;
            nexus::Finding old;
            old.check = "Old add-on parts";
            old.health = nexus::Health::Warning;
            old.detail = std::to_string(leftovers.size()) +
                " package(s) added by an earlier version of an add-on, which no "
                "longer uses them. They still work; swapping saves space and updates.";
            for (const auto& leftover : leftovers) {
                old.examples.push_back(leftover.package + ": since " + leftover.since +
                                       " the add-on uses " + leftover.now);
                for (const auto& command : leftover.swap) {
                    old.examples.push_back("    " + command);
                }
            }
            old.total = old.examples.size();
            findings.push_back(std::move(old));
            break;
        }
    }

    // A change that started and never finished. The machine may have
    // been left part-way through one, and nothing else will say so.
    //
    // Root's log decides that, whoever asks (0.2.0, ledger I3). Before,
    // this read the caller's own log: without sudo that is a file in
    // the home folder, where a line saying "started" can be written by
    // anyone logged in as that person -- and a change root really left
    // half-done was not looked for at all. What the person's own log
    // says is shown on a line of its own, marked, and does not count
    // towards the verdict.
    {
        const auto interruptedNow = nexus::system::interruptedChanges(
            nexus::system::readAllTransactions());

        if (!interruptedNow.machine.empty()) {
            const auto& unfinished = interruptedNow.machine;
            nexus::Finding interrupted;

            interrupted.check = "Changes";
            interrupted.health = nexus::Health::Warning;
            interrupted.total = unfinished.size();
            interrupted.detail =
                std::to_string(unfinished.size()) +
                " change(s) started and never finished.";

            for (const auto& record : unfinished) {
                if (interrupted.examples.size() >= 5) {
                    break;
                }

                interrupted.examples.push_back(
                    nexus::system::printable(record.when) + "  " +
                    nexus::system::printable(record.request));
            }

            interrupted.suggestion = "nexus history";

            findings.push_back(std::move(interrupted));
        }

        if (!interruptedNow.own.empty()) {
            const auto& unfinished = interruptedNow.own;
            nexus::Finding own;

            own.check = "Your own log";
            // Not a warning: Nexus cannot tell a change you began
            // without sudo from a line some program wrote there.
            own.health = nexus::Health::Unknown;
            own.total = unfinished.size();
            own.detail =
                std::to_string(unfinished.size()) +
                " change(s) started and never finished, going by your own"
                " log (made without sudo, or written by a program you ran)."
                " Not this machine's history.";

            for (const auto& record : unfinished) {
                if (own.examples.size() >= 5) {
                    break;
                }

                own.examples.push_back(
                    nexus::system::printable(record.when) + "  " +
                    nexus::system::printable(record.request));
            }

            own.suggestion = "nexus history";

            findings.push_back(std::move(own));
        }
    }

    // What the package metadata says that Nexus does not model
    // (boolean dependencies and the like) used to be a warning here.
    // It is a note about Nexus, not about the machine, and it made a
    // healthy machine read "Usable, with things worth looking at".
    // `nexus gaps` still lists it.

    nexus::Health worst = nexus::Health::Ok;

    for (const nexus::Finding& finding : findings) {
        if (finding.health == nexus::Health::Problem) {
            worst = nexus::Health::Problem;
        } else if (finding.health == nexus::Health::Warning &&
                   worst == nexus::Health::Ok) {
            worst = nexus::Health::Warning;
        }
    }

    for (const nexus::Finding& finding : findings) {
        std::string mark;

        switch (finding.health) {
            case nexus::Health::Ok:      mark = " ok "; break;
            case nexus::Health::Warning: mark = "warn"; break;
            case nexus::Health::Problem: mark = "FAIL"; break;
            case nexus::Health::Unknown: mark = " ?  "; break;
        }

        std::string name = finding.check;

        while (name.size() < 18) {
            name.push_back(' ');
        }

        std::cout
            << "  [" << mark << "]  " << name
            << finding.detail << "\n";

        for (const std::string& example : finding.examples) {
            std::cout << "              " << example << "\n";
        }

        if (finding.total > finding.examples.size()) {
            std::cout
                << "              ... and "
                << (finding.total - finding.examples.size())
                << " more\n";
        }

        if (!finding.suggestion.empty()) {
            std::cout
                << "              try: " << finding.suggestion << "\n";
        }
    }

    std::cout << "\n";

    switch (worst) {
        case nexus::Health::Ok:
            std::cout << "Nothing wrong that can be seen from here.\n";
            break;
        case nexus::Health::Warning:
            std::cout
                << "Usable, with things worth looking at.\n";
            break;
        case nexus::Health::Problem:
            std::cout
                << "Something is wrong. The findings above say what.\n";
            break;
        case nexus::Health::Unknown:
            std::cout << "Not enough information to judge.\n";
            break;
    }

    // --apply (0.2.32) changes one thing only: the / line above, when
    // there is one Nexus knows how to fix. Everything else doctor finds
    // stays a report with its own command.
    using V = nexus::system::RootFstabVerdict;
    const bool fixable = rootFstab.plan.verdict == V::Move ||
                         rootFstab.plan.verdict == V::AlreadyThere;
    const bool leftAlone = rootFstab.plan.verdict == V::Leave;
    if (apply && fixable) {
        std::cout << "\n";
        const int applied = applyRootFstab(rootFstab);
        return applied != 0 ? applied
                            : (worst == nexus::Health::Problem ? 1 : 0);
    }
    if (apply && leftAlone) {
        // 0.2.33, code review: this said "there is none" right under
        // the Root mount finding.
        std::cout << "Nothing has been changed: Nexus will not change the "
                     "Root mount finding above by itself (see why there). "
                     "--apply fixes nothing else.\n";
    } else if (apply) {
        std::cout << "Nothing for --apply to change: it fixes only the "
                     "Root mount finding, and there is none.\n";
    } else if (fixable) {
        std::cout << "Nothing has been changed. sudo nexus doctor --apply "
                     "fixes the Root mount finding (only that).\n";
    } else {
        std::cout
            << "Nothing has been changed; this command only reports.\n";
    }

    return worst == nexus::Health::Problem ? 1 : 0;
}

}  // namespace nexus_cli
