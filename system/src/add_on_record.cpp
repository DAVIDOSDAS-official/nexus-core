#include <nexus/system/add_on_record.hpp>

#include <algorithm>
#include <istream>
#include <ostream>
#include <sstream>

#include <nexus/system/process.hpp>

namespace nexus::system {

bool isAddOnName(const std::string& name) {
    if (name.empty() || name.size() > 64) {
        return false;
    }
    return std::all_of(name.begin(), name.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
    });
}

std::string formatAddOnNames(const AddOnPackages& addOns) {
    std::string out;
    for (const auto& [name, packages] : addOns) {
        out += (out.empty() ? "" : ", ") + name;
    }
    return out;
}

std::string formatAddOnPackages(const AddOnPackages& addOns) {
    std::string out;
    for (const auto& [name, packages] : addOns) {
        out += (out.empty() ? "" : "; ") + name + "=";
        std::string list;
        for (const std::string& package : packages) {
            list += (list.empty() ? "" : " ") + package;
        }
        out += list;
    }
    return out;
}

namespace {

std::string trimmed(const std::string& text) {
    const auto first = text.find_first_not_of(" \t");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(" \t");
    return text.substr(first, last - first + 1);
}

}  // namespace

AddOnPackages parseAddOns(const std::string& names,
                          const std::string& packages) {
    AddOnPackages out;

    std::stringstream nameList(names);
    std::string name;
    while (std::getline(nameList, name, ',')) {
        name = trimmed(name);
        if (isAddOnName(name)) {
            out[name];
        }
    }

    std::stringstream groups(packages);
    std::string group;
    while (std::getline(groups, group, ';')) {
        const auto equals = group.find('=');
        if (equals == std::string::npos) {
            continue;
        }
        const std::string owner = trimmed(group.substr(0, equals));
        // Only add-ons the Add-ons line names: the two lines must agree.
        const auto found = out.find(owner);
        if (found == out.end()) {
            continue;
        }
        std::istringstream words(group.substr(equals + 1));
        std::string package;
        while (words >> package) {
            if (isPackageName(package)) {
                found->second.insert(package);
            }
        }
    }
    return out;
}

AddOnPackages addOnPackagesFor(
    const std::map<std::string, std::set<std::string>>& requirements,
    const std::vector<std::pair<std::string, std::string>>& installed) {
    AddOnPackages out;
    for (const auto& [addOn, own] : requirements) {
        if (!isAddOnName(addOn)) {
            continue;
        }
        auto& packages = out[addOn];
        for (const auto& [requirement, package] : installed) {
            if (own.count(requirement) != 0 && isPackageName(package)) {
                packages.insert(package);
            }
        }
    }
    return out;
}

AddOnPackages alreadyLayeredFor(
    const std::map<std::string, std::set<std::string>>& requirements,
    const std::vector<std::pair<std::string, std::string>>& satisfied,
    const std::vector<std::string>& layered) {
    const std::set<std::string> now(layered.begin(), layered.end());
    std::vector<std::pair<std::string, std::string>> kept;
    for (const auto& pair : satisfied) {
        if (now.count(pair.second) != 0) {
            kept.push_back(pair);
        }
    }
    return addOnPackagesFor(requirements, kept);
}

TransactionRecord addOnsOnlyRecord(const AddOnPackages& addOns,
                                   const std::string& when) {
    TransactionRecord record;
    record.when = when;
    record.request = "setup: " + formatAddOnNames(addOns);
    record.resolved = "nothing to install";
    record.outcome = "recorded";
    record.succeeded = true;
    record.addOns = addOns;
    return record;
}

std::string recordedNothingToInstall(const AddOnPackages& addOns) {
    return "recorded: " + formatAddOnNames(addOns) + "; nothing to install";
}

bool confirmRecordOnly(const AddOnPackages& addOns, const std::string& log,
                       bool assumeYes, std::istream& in, std::ostream& out) {
    if (assumeYes) {
        out << "\n-y given: recording " << formatAddOnNames(addOns)
            << " in " << log << ".\n";
        return true;
    }
    out << "\nRecord " << formatAddOnNames(addOns) << " in " << log
        << " (nothing is installed)? [y/N] ";
    std::string answer;
    if (!std::getline(in, answer)) {
        return false;
    }
    return answer == "y" || answer == "Y" || answer == "yes";
}

AddOnsSummary addOnsFromHistory(const std::vector<TransactionRecord>& records,
                                const std::vector<std::string>& layered) {
    AddOnsSummary summary;
    AddOnPackages recorded;

    for (const TransactionRecord& record : records) {
        if (!isMachineRecord(record) || record.unfinished ||
            record.addOns.empty()) {
            continue;
        }
        // Finished and not refused or failed: rpm-ostree wrote the
        // deployment ("staged", with or without the note after it).
        if (record.outcome.rfind("staged", 0) != 0 &&
            record.outcome.rfind("applied", 0) != 0 &&
            record.outcome != "recorded") {
            continue;
        }
        for (const auto& [name, packages] : record.addOns) {
            recorded[name].insert(packages.begin(), packages.end());
        }
    }

    if (recorded.empty()) {
        summary.known = layered.empty() ? AddOnsKnown::None
                                        : AddOnsKnown::NotRecorded;
        return summary;
    }

    summary.known = AddOnsKnown::Recorded;
    const std::set<std::string> now(layered.begin(), layered.end());
    for (const auto& [name, packages] : recorded) {
        AddOnShown one;
        one.name = name;
        one.packages = packages.size();
        for (const std::string& package : packages) {
            one.layered += now.count(package);
        }
        // Nothing to layer (all it needed was in the image): shown.
        // Recorded packages, none of them layered any more: removed.
        if (one.packages == 0 || one.layered > 0) {
            summary.shown.push_back(one);
        } else {
            summary.removed.push_back(name);
        }
    }
    return summary;
}

std::string describeAddOns(const AddOnsSummary& summary) {
    switch (summary.known) {
        case AddOnsKnown::NotRecorded:
            return "not recorded (set up before 0.2.26)";
        case AddOnsKnown::None:
            return "none";
        case AddOnsKnown::Unreadable:
            return "unknown (the machine's log could not be read)";
        case AddOnsKnown::Recorded:
            break;
    }
    std::string out;
    for (const AddOnShown& one : summary.shown) {
        out += (out.empty() ? "" : ", ") + one.name;
        if (one.layered < one.packages) {
            out += " (" + std::to_string(one.layered) + " of " +
                   std::to_string(one.packages) + " packages)";
        }
    }
    if (out.empty()) {
        std::string gone;
        for (const std::string& name : summary.removed) {
            gone += (gone.empty() ? "" : ", ") + name;
        }
        return "none still layered (" + gone + " removed)";
    }
    return out;
}

}
