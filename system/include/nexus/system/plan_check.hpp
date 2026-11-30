#pragma once

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace nexus {
class Component;
}

namespace nexus::system {

enum class PlanAgreement {
    Agrees,        // the package manager would do the same thing
    Differs,       // it would do something else
    Refused,       // it will not do it at all, and said why
    Unavailable    // it could not be asked
};

// Everything a package manager says it would do, by kind. Read from
// its own dry run (0.1.91, round-4 audit M2): until then only the rows
// under Installing/Upgrading/Reinstalling were read, so a plan that
// also removed, downgraded or replaced packages looked like one that
// only installed, and dnf's "replacing" lines were taken for a package
// called "replacing".
struct PackageChanges {
    std::set<std::string> install;     // new, and their dependencies
    std::set<std::string> upgrade;
    std::set<std::string> reinstall;
    std::set<std::string> downgrade;
    std::set<std::string> remove;      // removed, dependents, unused
    std::set<std::string> replaced;    // obsoleted by something new, as packageKey

    // Rows under a heading this reader does not know, as
    // "<heading>: <name>" (0.1.98, round-5 audit L3). They used to be
    // skipped, so a change dnf announced in words Nexus had not seen
    // was a change nobody was shown. Not knowing what a change is, is
    // a reason to ask, not to leave it out.
    std::set<std::string> unknown;

    // packageKey -> epoch:version-release, where the tool's list gives
    // one (rpm-ostree's NEVRA lines).
    std::map<std::string, std::string> versions;

    // install + upgrade + reinstall, as packageKey(name, arch): "glibc"
    // for this machine's own architecture (or noarch), "glibc.i686" for
    // another (0.1.94, round-5 audit M1: by name alone a new 32-bit
    // library looked installed because the 64-bit one was).
    std::set<std::string> installKeys;

    // What a person approving "install X" would not expect.
    bool beyondInstalling() const {
        return !downgrade.empty() || !remove.empty() || !replaced.empty() ||
               !unknown.empty();
    }
    // One line per change other than installing, e.g. "remove foo".
    std::vector<std::string> describeBeyondInstalling() const;
};

// dnf 4 and dnf 5 transaction tables, in the C locale.
PackageChanges parseDnfTransaction(const std::string& text);

// `apt-get -s` lines: "Inst name ...", "Remv name ...".
PackageChanges parseAptSimulation(const std::string& text);

// `rpm-ostree install --dry-run` lists, e.g.
//     Installing 193 packages:
//       vlc-1:3.0.24-1.fc44.x86_64 (updates)
PackageChanges parseRpmOstreeDryRun(const std::string& text);

// "vlc-1:3.0.24-1.fc44.x86_64" -> "vlc"; "bar.x86_64" -> "bar".
std::string packageNameFromNevra(const std::string& nevra);

// "vlc-1:3.0.24-1.fc44.x86_64" -> "1:3.0.24-1.fc44".
std::string evrFromNevra(const std::string& nevra);

// "glibc" for this machine's architecture or noarch, "glibc.i686" else.
std::string packageKey(const std::string& name, const std::string& arch);

// "vlc-1:3.0.24-1.fc44.x86_64 (updates)" -> packageKey("vlc", "x86_64").
std::string packageKeyFromNevra(const std::string& nevra);

struct PlanCheck {
    PlanAgreement agreement = PlanAgreement::Unavailable;

    std::set<std::string> theirs;

    // The whole of what the tool said it would do.
    PackageChanges changes;

    // rpm-ostree only: packages it lists that the running system
    // already has (layered earlier, recomputed and possibly moved to a
    // newer version). Not new to the machine.
    std::set<std::string> refreshed;

    // Of those, the ones whose version would change, by packageKey
    // (0.1.98, round-5 audit L4: "may move to newer versions" named
    // nothing). A move to an OLDER version is also in
    // changes.downgrade, and asked about like any downgrade.
    struct VersionMove {
        std::string from;
        std::string to;
        bool older = false;
    };
    std::map<std::string, VersionMove> moved;
    // Refreshed packages whose versions could not both be read.
    std::set<std::string> unread;

    std::vector<std::string> onlyOurs;
    std::vector<std::string> onlyTheirs;

    // What the package manager said when it refused. Kept in full:
    // the message is the entire value of asking.
    std::vector<std::string> refusal;

    bool safeToApply() const {
        return agreement == PlanAgreement::Agrees;
    }
};

// Ask the package manager what it would do, without doing it.
//
// This is an interlock, not a debugging aid. Nexus reasons from
// metadata, and metadata does not describe repository architecture
// restrictions, holds, pins or phased updates. apt knows those.
// Modelling every one of them faithfully is a race that gets lost
// slowly; asking the tool that would carry out the work is a race
// that is not run.
//
// A plan Nexus considers perfect can be impossible. That has already
// happened: a thirteen-component Steam plan, internally consistent,
// that apt refused because the only 32-bit build of a Multi-Arch:
// same library was a different version from the installed 64-bit one.
PlanCheck checkPlanWithApt(
    const std::string& requested,
    const std::set<std::string>& expected
);

// The same question, asked of dnf.
//
// dnf's dry run reports what it would install in a table rather than
// as "Inst" lines, so the parsing differs; the interlock does not.
PlanCheck checkPlanWithDnf(
    const std::string& requested,
    const std::set<std::string>& expected
);

// Several names in one dry run (0.2.16, the Acer: setup asked once per
// add-on item). Every name is checked (isPackageName); one that is not
// a package name makes the check Unavailable, and nothing is run.
PlanCheck checkPlanWithDnf(
    const std::vector<std::string>& requested,
    const std::set<std::string>& expected
);

// What rpm-ostree would layer for `requested`, against the packages
// approved (0.1.91, round-4 audit M3). On the image, dnf only checks
// the plan; rpm-ostree carries it out, with its own resolver, and it
// takes weak dependencies dnf's check leaves out. Its list, less what
// the running system already has, is what will be new. theirs = that
// list; onlyTheirs = new packages nobody approved.
//
// 0.1.94 (round-5 audit): compared by packageKey, so other
// architectures are seen; an answer from rpm-ostree with no list in it
// is refused, not read as "nothing to add" (on the Asus rpm-ostree
// lists the whole layer even when nothing changes).
PlanCheck checkPlanWithRpmOstree(
    const std::string& requested,
    const std::set<std::string>& approvedKeys
);

// Several names, one `rpm-ostree install --dry-run` (0.2.16): what one
// transaction holding all of them would layer.
PlanCheck checkPlanWithRpmOstree(
    const std::vector<std::string>& requested,
    const std::set<std::string>& approvedKeys
);

// What dnf / apt would remove for `names`, asked before anything is
// removed (0.1.91, round-4 audit M1). `dnf remove` also takes every
// package that depends on a target, and the unused dependencies left
// behind; Nexus's own plan cannot see rpm's rich dependencies. The
// tool's own answer is the list a person confirms.
PlanCheck checkRemovalWithDnf(
    const std::vector<std::string>& names,
    const std::set<std::string>& planned
);
// On the image (0.1.93): `rpm-ostree uninstall --dry-run` prints the
// layer that would remain ("Installing N packages:", the Asus, 14 Nov),
// not what goes. What goes is worked out: the packages installed now,
// less the image's own (rpm-ostree keeps the base's package database at
// baseDb), less what would remain. A name that was never requested is
// refused by rpm-ostree itself ("not currently requested"); its message
// is shown. Packages the remaining layer would add are put in
// changes.install, which decideRemoval refuses.
PlanCheck checkRemovalWithRpmOstree(
    const std::vector<std::string>& names,
    const std::set<std::string>& planned,
    const std::string& baseDb = "/usr/lib/sysimage/rpm-ostree-base-db"
);

PlanCheck checkRemovalWithApt(
    const std::vector<std::string>& names,
    const std::set<std::string>& planned
);

// What is installed now, to compare before and after a change (0.1.94,
// round-5 audit M3: after the prompt the package manager resolves
// again, and nothing compared what it then did with what was
// confirmed). rpm: packageKey of every package; apt: package names.
std::set<std::string> installedPackageKeys(bool rpm);

struct InstalledDelta {
    std::set<std::string> added;
    std::set<std::string> removed;
    std::set<std::string> unconfirmed;   // added, but not in what was confirmed
};

InstalledDelta compareInstalled(
    const std::set<std::string>& before,
    const std::set<std::string>& after,
    const std::set<std::string>& confirmed
);

// The rule for going ahead, apart from the screen and the prompt, so it
// can be tested on its own.
struct ApplyDecision {
    bool allowed = false;
    // The list that will really be installed or removed: the tool's.
    std::set<std::string> willChange;
    // Changes beyond the obvious ("remove foo", "downgrade bar"); they
    // need a typed "yes", and are refused under -y.
    std::vector<std::string> alsoChanges;
    bool typedConfirmation = false;
    // The list to confirm is longer than Nexus's own plan: Enter at the
    // prompt means no (0.1.98, round-5 audit L5). On the Asus
    // rpm-ostree's list for VLC had 44 packages dnf's did not.
    bool defaultNo = false;
    std::string reason;   // when not allowed
};

// install: `manager` is dnf's or apt's check; `layer` is rpm-ostree's,
// or nullptr where nothing is layered.
ApplyDecision decideInstall(
    const std::string& requested,
    const std::set<std::string>& expected,
    const PlanCheck& manager,
    const PlanCheck* layer,
    bool assumeYes
);

// The same rule for several names installed together (0.2.16): the
// package manager's list must contain every one of them.
ApplyDecision decideInstall(
    const std::vector<std::string>& requested,
    const std::set<std::string>& expected,
    const PlanCheck& manager,
    const PlanCheck* layer,
    bool assumeYes
);

ApplyDecision decideRemoval(
    const std::set<std::string>& planned,
    const PlanCheck& check,
    bool assumeYes
);


// What a layered install will add, counted and sized from rpm-ostree's
// checked list, not from Nexus's own plan (0.2.24, the Acer, 30 Nov:
// setup said "New 168 packages, Download 141 MB, On disk about 512 MB";
// rpm-ostree then layered 14 packages, 19.6 MB. Nexus's count took in
// packages the image already has). Each package rpm-ostree lists as new
// (layer.theirs) is looked up in the repository metadata Nexus read
// (`universe`), by name, architecture and the version rpm-ostree chose.
// A package not found there has no size: it is counted in `unsized`,
// never guessed.
struct CheckedPlanSize {
    std::size_t packages = 0;
    std::uint64_t download = 0;
    std::uint64_t onDisk = 0;
    std::size_t unsized = 0;
};

CheckedPlanSize sizeCheckedPlan(
    const PlanCheck& layer,
    const std::vector<nexus::Component>& universe
);

// "19.6 MB" -> "20 MB"; "1.2 GB"; "640 kB". Decimal units, as dnf and
// rpm-ostree print them.
std::string humanBytes(std::uint64_t bytes);

// The New / Download / On disk lines for that list, each starting with
// two spaces. Where sizes are missing it says so: "at least" when some
// are known, "not known" when none are; never a bigger number.
std::vector<std::string> describeCheckedPlan(const CheckedPlanSize& size);

// When there is no checked list (dnf or rpm-ostree refused, or could
// not be asked): one line saying nothing is counted.
std::vector<std::string> describeUncheckedPlan();

}
