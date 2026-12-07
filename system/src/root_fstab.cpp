#include <nexus/system/root_fstab.hpp>

#include <sstream>

namespace nexus::system {

namespace {

std::vector<std::string> splitOn(const std::string& text, char separator) {
    std::vector<std::string> parts;
    std::string part;
    std::istringstream in(text);
    while (std::getline(in, part, separator)) {
        if (!part.empty()) parts.push_back(part);
    }
    return parts;
}

std::vector<std::string> words(const std::string& text) {
    std::vector<std::string> out;
    std::istringstream in(text);
    std::string word;
    while (in >> word) out.push_back(word);
    return out;
}

std::string keyOf(const std::string& option) {
    return option.substr(0, option.find('='));
}

// What may go on a kernel command line unquoted: no spaces, quotes,
// commas inside an option, or shell characters (0.2.32).
bool plainOption(const std::string& option) {
    if (option.empty()) return false;
    for (const char c : option) {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                        (c >= '0' && c <= '9') || c == '_' || c == '-' ||
                        c == '.' || c == ':' || c == '/' || c == '=';
        if (!ok) return false;
    }
    return true;
}

std::string join(const std::vector<std::string>& parts) {
    std::string out;
    for (const auto& part : parts) {
        if (!out.empty()) out += ",";
        out += part;
    }
    return out;
}

RootFstabPlan leave(RootFstabPlan plan, std::string reason) {
    plan.verdict = RootFstabVerdict::Leave;
    plan.reason = std::move(reason);
    plan.moving.clear();
    plan.rootflags.clear();
    plan.newFstab.clear();
    return plan;
}

}  // namespace

// 0.2.33, code review of 0.2.32: noatime, nofail and the like made the
// whole line "leave", so compression was never moved and doctor warned
// about lines that do not fail. They are flags of the mount itself
// (libmount sets them with mount_setattr, not fsconfig, so the overlay
// never sees them) or instructions for mount and systemd only. Taking
// the / line out loses nothing: they only ever reached the overlay,
// never the btrfs mount at /sysroot. lazytime, sync and the like are
// filesystem flags and stay off this list.
bool rootOptionIsGeneric(const std::string& option) {
    static const char* const generic[] = {
        "ro", "rw", "defaults", "noatime", "atime", "relatime",
        "norelatime", "strictatime", "nostrictatime", "nodiratime",
        "diratime", "nodev", "dev", "nosuid", "suid", "noexec", "exec",
        "nofail", "auto", "noauto", "_netdev", "user", "nouser", "users",
        "owner", "group"};
    for (const char* name : generic) {
        if (option == name) return true;
    }
    return option.rfind("x-", 0) == 0;
}

bool rootOptionCanMove(const std::string& option) {
    static const char* const bare[] = {
        "compress", "ssd", "nossd", "discard", "autodefrag", "noautodefrag"};
    static const char* const keyed[] = {
        "subvol", "subvolid", "compress", "compress-force", "discard",
        "space_cache", "commit"};
    const auto eq = option.find('=');
    if (eq == std::string::npos) {
        for (const char* name : bare) {
            if (option == name) return true;
        }
        return false;
    }
    if (eq + 1 >= option.size()) return false;
    const std::string key = option.substr(0, eq);
    for (const char* name : keyed) {
        if (key == name) return true;
    }
    return false;
}

RootFstabPlan planRootFstab(const std::string& fstab,
                            const std::string& kernelArgs,
                            const std::string& date) {
    RootFstabPlan plan;

    // The uncommented lines whose mount point is /.
    std::vector<std::string> lines;
    {
        std::istringstream in(fstab);
        std::string line;
        while (std::getline(in, line)) lines.push_back(line);
    }
    std::size_t found = lines.size();
    std::vector<std::string> fields;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const auto these = words(lines[i]);
        if (these.size() < 2 || these[0][0] == '#') continue;
        if (these[1] != "/") continue;
        if (found != lines.size()) {
            plan.line = lines[found];
            return leave(plan, "/etc/fstab has more than one line for /.");
        }
        found = i;
        fields = these;
    }
    if (found == lines.size()) return plan;  // NoRootLine
    plan.line = lines[found];

    std::vector<std::string> fsOptions;
    if (fields.size() >= 4) {
        for (const auto& option : splitOn(fields[3], ',')) {
            if (!rootOptionIsGeneric(option)) fsOptions.push_back(option);
        }
    }
    if (fsOptions.empty()) {
        plan.verdict = RootFstabVerdict::Fine;
        return plan;
    }

    if (fields[2] != "btrfs") {
        return leave(plan, "The / line has " + fields[2] + " options (" +
                               join(fsOptions) +
                               ") that Nexus does not move by itself.");
    }
    for (const auto& option : fsOptions) {
        if (!rootOptionCanMove(option) || !plainOption(option)) {
            return leave(plan, "The / line has an option Nexus does not "
                               "move by itself: " + option + ".");
        }
    }

    // What the kernel already mounts the disk with.
    std::vector<std::string> flags;
    int seen = 0;
    for (const auto& arg : words(kernelArgs)) {
        if (arg.rfind("rootflags=", 0) != 0) continue;
        ++seen;
        plan.hadRootflags = true;
        plan.rootflagsBefore = arg.substr(10);
    }
    if (seen > 1) {
        return leave(plan, "The kernel command line has rootflags= more "
                           "than once.");
    }
    flags = splitOn(plan.rootflagsBefore, ',');
    for (const auto& flag : flags) {
        if (!plainOption(flag)) {
            return leave(plan, "The kernel command line's rootflags= has "
                               "something Nexus does not rewrite: " + flag +
                               ".");
        }
    }

    for (const auto& option : fsOptions) {
        const std::string key = keyOf(option);
        const std::string* same = nullptr;
        for (const auto& flag : flags) {
            if (keyOf(flag) == key) same = &flag;
        }
        if (key == "subvol" || key == "subvolid") {
            // Which subvolume the machine starts from is decided by the
            // kernel command line alone; changing it could stop it
            // starting.
            if (same == nullptr || *same != option) {
                return leave(plan, "The / line's " + option +
                                       " is not what the kernel command "
                                       "line mounts (rootflags=" +
                                       plan.rootflagsBefore + ").");
            }
            continue;
        }
        if (same != nullptr) {
            if (*same == option) continue;
            return leave(plan, "The / line's " + option +
                                   " differs from the kernel command line's " +
                                   *same + ".");
        }
        plan.moving.push_back(option);
    }

    std::vector<std::string> after = flags;
    after.insert(after.end(), plan.moving.begin(), plan.moving.end());
    plan.rootflags = join(after);
    plan.verdict = plan.moving.empty() ? RootFstabVerdict::AlreadyThere
                                       : RootFstabVerdict::Move;

    std::string out;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (i == found) {
            out += "# " + date + " Nexus: / takes its options from the "
                   "kernel command line (rootflags=" + plan.rootflags +
                   "). / is a composefs overlay and refuses them here "
                   "(rhbz 2332319). Was:\n";
            out += "# " + lines[i] + "\n";
        } else {
            out += lines[i] + "\n";
        }
    }
    plan.newFstab = out;
    return plan;
}

}  // namespace nexus::system
