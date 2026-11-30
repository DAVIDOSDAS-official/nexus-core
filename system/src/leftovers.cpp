#include <nexus/system/leftovers.hpp>

#include <algorithm>

namespace nexus::system {

std::vector<Leftover> retiredAddOnPackages() {
    // One row per package an add-on used to layer and no longer does.
    // A row is added when an add-on changes where an app comes from;
    // tests/unit/leftovers_test.cpp holds each row against the profiles
    // and aliases, so a row cannot outlive the change it describes.
    return {
        // 0.2.18 (David, 26 Nov): school's PDF annotator from Flathub.
        // Fedora's xournalpp recommends texlive-latex-bin, which
        // rpm-ostree layers: 186 packages for one app.
        {"xournalpp", "0.2.18",
         "Xournal++ from Flathub (com.github.xournalpp.xournalpp)",
         {"nexus app install com.github.xournalpp.xournalpp --apply",
          "sudo nexus remove xournalpp --apply",
          "systemctl reboot"}},
        // 0.2.18: development's version-control is git-core, which every
        // image already has; Fedora's full git adds 63 perl packages.
        {"git", "0.2.18",
         "git-core, already in the image (the same git command, without 63 perl packages)",
         {"sudo nexus remove git --apply",
          "systemctl reboot"}},
    };
}

std::vector<Leftover> findAddOnLeftovers(const std::vector<std::string>& layered) {
    std::vector<std::string> names;
    for (std::string name : layered) {
        // rpm-ostree quotes names with characters a shell would read:
        // 'gcc-c++'.
        if (name.size() >= 2 && name.front() == '\'' && name.back() == '\'') {
            name = name.substr(1, name.size() - 2);
        }
        names.push_back(name);
    }
    std::vector<Leftover> out;
    for (const auto& row : retiredAddOnPackages()) {
        if (std::find(names.begin(), names.end(), row.package) != names.end()) {
            out.push_back(row);
        }
    }
    return out;
}

}
