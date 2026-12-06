#pragma once

#include <iosfwd>
#include <map>
#include <set>
#include <string>
#include <vector>

#include <nexus/system/transaction_log.hpp>

namespace nexus::system {

// Which add-ons this machine has, as `nexus specs` says it (0.2.26).
//
// Until 0.2.26 specs guessed: "gaming" if NTSync was set up, "hosting"
// if cockpit-bridge was installed, nothing for the other add-ons. The
// Acer, with codecs, development and cybersecurity layered, showed
// "Add-ons: hosting". Now `nexus setup --apply` writes the add-ons it
// installed, and each one's packages, into root's log
// (/var/lib/nexus/transactions.log), and specs shows an add-on only
// from that record, and only while its packages are still layered.
// Nothing is worked out from packages alone, and the person's own log
// (which they can write anything into) is never read for this.

// An add-on's name as setup knows it: a profile name, [a-z0-9-], at
// most 64 characters. Anything else read from a log is dropped.
bool isAddOnName(const std::string& name);

// "codecs, development".
std::string formatAddOnNames(const AddOnPackages& addOns);

// "codecs=ffmpeg-free gstreamer1-plugin-libav; development=gcc".
std::string formatAddOnPackages(const AddOnPackages& addOns);

// The two lines back. A name that is not an add-on name, or a package
// that is not a package name, is left out; a name in `names` with no
// packages is kept with none (everything it needed was already there).
AddOnPackages parseAddOns(const std::string& names,
                          const std::string& packages);

// For setup: which package went with which add-on. `requirements` is
// each chosen add-on's own requirements, written as checkProfile writes
// them; `installed` is each (requirement, package) setup is about to
// layer. A requirement two add-ons share counts for both. Every chosen
// add-on is in the answer, with no packages if all it needed was there.
AddOnPackages addOnPackagesFor(
    const std::map<std::string, std::set<std::string>>& requirements,
    const std::vector<std::pair<std::string, std::string>>& installed);

// --- Chosen add-ons that are already here ---------------------------
//
// 0.2.26, the Acer: `nexus setup codecs --apply` on a machine that
// already had codecs layered said "This machine already is what you
// asked for", installed nothing and wrote nothing, so `nexus specs`
// said "not recorded" for good. Now that --apply (after a yes) writes a
// record of the add-ons alone, from the layered packages that already
// satisfy each one, and installs nothing.

// Like addOnPackagesFor, but `satisfied` is what already satisfies each
// requirement, and only packages in `layered` count: a package that
// came with the image is not the add-on's to record (see the limits in
// patch 158).
AddOnPackages alreadyLayeredFor(
    const std::map<std::string, std::set<std::string>>& requirements,
    const std::vector<std::pair<std::string, std::string>>& satisfied,
    const std::vector<std::string>& layered);

// The record: "setup: codecs, development" -> "nothing to install",
// outcome "recorded", no packages, the add-ons. Read back by
// addOnsFromHistory like a finished setup.
TransactionRecord addOnsOnlyRecord(const AddOnPackages& addOns,
                                   const std::string& when);

// "recorded: codecs, development; nothing to install".
std::string recordedNothingToInstall(const AddOnPackages& addOns);

// The question every --apply asks: "Record ... ? [y/N]". -y (assumeYes)
// says yes without reading. Only "y", "Y" or "yes" is a yes; anything
// else, or no answer at all, is a no.
bool confirmRecordOnly(const AddOnPackages& addOns, const std::string& log,
                       bool assumeYes, std::istream& in, std::ostream& out);

// --- What specs shows ----------------------------------------------

enum class AddOnsKnown {
    Recorded,      // at least one setup record names add-ons
    NotRecorded,   // packages are layered, but no record says why
    None,          // no record, and nothing layered
    Unreadable     // root's log is there and could not be read
};

struct AddOnShown {
    std::string name;
    std::size_t packages = 0;   // recorded for it, over every setup
    std::size_t layered = 0;    // of those, still layered now
};

struct AddOnsSummary {
    AddOnsKnown known = AddOnsKnown::None;
    std::vector<AddOnShown> shown;      // still layered (or needed nothing)
    std::vector<std::string> removed;   // recorded, none of it layered now
};

// From the records of root's log only (isMachineRecord): finished setup
// records (outcome "staged" or "applied", or "recorded" for add-ons that
// were already here) that name add-ons. Records
// from the person's own log, or of unknown origin, are ignored.
// `layered` is the running deployment's layered packages.
AddOnsSummary addOnsFromHistory(const std::vector<TransactionRecord>& records,
                                const std::vector<std::string>& layered);

// The "Add-ons" line: "codecs, development",
// "codecs, development (3 of 5 packages)", "not recorded (set up before
// 0.2.26)", "none", or "none still layered (codecs removed)".
std::string describeAddOns(const AddOnsSummary& summary);

}
