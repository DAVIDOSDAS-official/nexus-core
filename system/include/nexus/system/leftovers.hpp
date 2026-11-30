#pragma once

// Packages an add-on no longer uses, still layered on a machine set up
// before the add-on changed (0.2.25, Preview 4).
//
// A machine keeps what was layered when it was set up. When an add-on
// later takes an app from somewhere else, nothing removes the old
// package: the Acer, set up before 0.2.18, still layered the xournalpp
// RPM (186 packages with texlive, now a Flathub app) and Fedora's full
// git (63 perl packages, now git-core, already in every image).
// `nexus doctor` names them and shows the commands to swap; it changes
// nothing.

#include <string>
#include <vector>

namespace nexus::system {

struct Leftover {
    std::string package;            // as rpm-ostree lists it: xournalpp
    std::string since;              // the Nexus version that changed it: 0.2.18
    std::string now;                // what the add-on uses instead, in words
    std::vector<std::string> swap;  // the commands, in order, to paste
};

// The layered packages (rpm-ostree's LayeredPackages, quotes and all:
// 'gcc-c++') that an add-on has since replaced, in the order of the
// table below. Empty when there are none.
std::vector<Leftover> findAddOnLeftovers(const std::vector<std::string>& layered);

// Every package the table knows about, for tests that hold it against
// the add-ons' own files.
std::vector<Leftover> retiredAddOnPackages();

}
