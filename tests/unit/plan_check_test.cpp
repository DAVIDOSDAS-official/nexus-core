#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <unistd.h>

#include <nexus/system/plan_check.hpp>

using nexus::system::checkPlanWithDnf;
using nexus::system::PlanAgreement;

namespace {

// An executable `dnf` first on PATH, and a machine language, for the
// life of the object.
class FakeDnf {
public:
    FakeDnf(const std::string& script, const std::string& language) {
        dir_ = std::filesystem::temp_directory_path() /
               ("nexus-fake-dnf-" + std::to_string(::getpid()));
        std::filesystem::create_directories(dir_);

        const auto path = dir_ / "dnf";
        {
            std::ofstream out(path);
            out << "#!/bin/sh\n" << script;
        }
        std::filesystem::permissions(
            path, std::filesystem::perms::owner_all);

        save("PATH", path_);
        save("LC_ALL", all_);
        ::setenv("PATH", (dir_.string() + ":" + path_).c_str(), 1);
        ::setenv("LC_ALL", language.c_str(), 1);
    }

    ~FakeDnf() {
        ::setenv("PATH", path_.c_str(), 1);
        if (all_.empty()) { ::unsetenv("LC_ALL"); }
        else { ::setenv("LC_ALL", all_.c_str(), 1); }
        std::error_code error;
        std::filesystem::remove_all(dir_, error);
    }

private:
    static void save(const char* name, std::string& into) {
        const char* value = std::getenv(name);
        into = value == nullptr ? "" : value;
    }

    std::filesystem::path dir_;
    std::string path_;
    std::string all_;
};

// dnf5's table, the way it prints it in English -- and in Serbian when
// the locale says so. The words are real dnf5 translations' shape; what
// matters is that they are not "Installing".
const char* kDnf =
    "if [ \"$LC_ALL\" = C.UTF-8 ]; then\n"
    "  printf 'Package Arch Version Repository Size\\n"
    "Installing:\\n nmap x86_64 4:7.92-11.fc44 fedora 5.0 MiB\\n"
    "Installing dependencies:\\n libssh2 x86_64 1.11.1-9.fc44 fedora 1 MiB\\n'\n"
    "else\n"
    "  printf 'Пакет Арх Верзија Ризница Величина\\n"
    "Инсталирање:\\n nmap x86_64 4:7.92-11.fc44 fedora 5.0 MiB\\n"
    "Инсталирање зависности:\\n libssh2 x86_64 1.11.1-9.fc44 fedora 1 MiB\\n'\n"
    "  echo 'Корисник је прекинуо радњу.' >&2\n"
    "fi\n"
    "exit 1\n";

}

// The Serbian VM, 26 September: every plan at first boot was "refused",
// because the table dnf printed was not one the parser could read.
TEST(PlanCheckTest, DnfIsReadTheSameWhateverTheMachinesLanguage) {
    FakeDnf dnf(kDnf, "sr_RS.UTF-8");

    const auto check =
        checkPlanWithDnf("nmap", std::set<std::string>{"nmap", "libssh2"});

    EXPECT_EQ(check.agreement, PlanAgreement::Agrees);
    EXPECT_EQ(check.theirs.size(), 2u);
    EXPECT_TRUE(check.refusal.empty());
}

// ---------------------------------------------------------------------
// 0.1.91, round-4 audit M1-M3: the whole of what the package manager
// would do is read, and the list confirmed is the one that runs.

namespace {

using nexus::system::PackageChanges;
using nexus::system::PlanCheck;

// Stand-in programs first on PATH, added one at a time. (A constructor
// taking a list of pairs was ambiguous with one brace-enclosed pair on
// some compilers: the Acer, 13 November.)
class FakeTools {
public:
    FakeTools() {
        dir_ = std::filesystem::temp_directory_path() /
               ("nexus-test-tools-" + std::to_string(::getpid()));
        std::filesystem::create_directories(dir_);
        const char* old = std::getenv("PATH");
        path_ = old == nullptr ? "" : old;
        ::setenv("PATH", (dir_.string() + ":" + path_).c_str(), 1);
    }
    FakeTools(const FakeTools&) = delete;
    FakeTools& operator=(const FakeTools&) = delete;
    ~FakeTools() {
        ::setenv("PATH", path_.c_str(), 1);
        std::error_code error;
        std::filesystem::remove_all(dir_, error);
    }
    void add(const std::string& name, const std::string& script) {
        const auto path = dir_ / name;
        { std::ofstream out(path); out << "#!/bin/sh\n" << script; }
        std::filesystem::permissions(path, std::filesystem::perms::owner_all);
    }
private:
    std::filesystem::path dir_;
    std::string path_;
};

// dnf 5, as printed for an upgrade that obsoletes another package and
// takes dependents with it (shape of dnf5's table; the wording of a
// real Fedora 44 run is still to be captured on the Asus).
const char* kDnf5Mixed =
    "Package           Arch    Version        Repository  Size\n"
    "Installing:\n"
    " newtool          x86_64  2.0-1.fc44     updates     1 MiB\n"
    "   replacing oldtool x86_64 1.0-1.fc44   @System     1 MiB\n"
    "Upgrading:\n"
    " libfoo           x86_64  2.1-1.fc44     updates     1 MiB\n"
    "   replacing libfoo x86_64 2.0-1.fc44    @System     1 MiB\n"
    "Downgrading:\n"
    " libbar           x86_64  0.9-1.fc44     fedora      1 MiB\n"
    "Removing dependent packages:\n"
    " plugin-old       x86_64  1.0-1.fc44     @System     1 MiB\n"
    "Removing unused dependencies:\n"
    " leftover         noarch  1.0-1.fc44     @System     1 KiB\n"
    "\n"
    "Transaction Summary:\n"
    " Installing:         1 package\n"
    " Upgrading:          1 package\n"
    " Replacing:          2 packages\n"
    " Removing:           2 packages\n"
    " Downgrading:        1 package\n";

// dnf 4: rules of "=", an obsolete under Installing, no colon after
// "Transaction Summary".
const char* kDnf4Obsolete =
    "Dependencies resolved.\n"
    "================================================================\n"
    " Package       Arch     Version         Repository        Size\n"
    "================================================================\n"
    "Installing:\n"
    " newtool       x86_64   2.0-1.fc40      updates          10 k\n"
    "     replacing  oldtool.x86_64 1.0-1.fc40\n"
    "\n"
    "Transaction Summary\n"
    "================================================================\n"
    "Install  1 Package\n";

// The Asus, 13 November: `rpm-ostree install --dry-run vlc`, cut short.
const char* kRpmOstree =
    "Checking out tree 49857f4... done\n"
    "Enabled rpm-md repositories: updates fedora\n"
    "Importing rpm-md... done\n"
    "rpm-md repo 'updates' (cached); generated: 2026-11-13T01:23:21Z solvables: 32207\n"
    "Resolving dependencies... done\n"
    "Installing 5 packages:\n"
    "  gcc-16.2.1-3.fc44.x86_64 (updates)\n"
    "  vlc-1:3.0.24-1.fc44.x86_64 (updates)\n"
    "  vlc-plugin-pipewire-3-7.fc44.x86_64 (fedora)\n"
    "  daala-libs-0^20250205git24f889a-1.fc44.x86_64 (fedora)\n"
    "  perl-Text-Tabs+Wrap-2024.001-521.fc44.noarch (fedora)\n"
    "Exiting because of '--dry-run' option\n";

}

TEST(PlanCheckTest, NamesComeOutOfFullPackageVersions) {
    using nexus::system::packageNameFromNevra;
    EXPECT_EQ(packageNameFromNevra("vlc-1:3.0.24-1.fc44.x86_64"), "vlc");
    EXPECT_EQ(packageNameFromNevra("vlc-plugin-pipewire-3-7.fc44.x86_64 (fedora)"),
              "vlc-plugin-pipewire");
    EXPECT_EQ(packageNameFromNevra("daala-libs-0^20250205git24f889a-1.fc44.x86_64"),
              "daala-libs");
    EXPECT_EQ(packageNameFromNevra("perl-Text-Tabs+Wrap-2024.001-521.fc44.noarch"),
              "perl-Text-Tabs+Wrap");
    EXPECT_EQ(packageNameFromNevra("oldtool.x86_64"), "oldtool");
}

TEST(PlanCheckTest, EveryKindOfChangeInADnf5TableIsRead) {
    const PackageChanges c = nexus::system::parseDnfTransaction(kDnf5Mixed);
    EXPECT_EQ(c.install, (std::set<std::string>{"newtool"}));
    EXPECT_EQ(c.upgrade, (std::set<std::string>{"libfoo"}));
    EXPECT_EQ(c.downgrade, (std::set<std::string>{"libbar"}));
    EXPECT_EQ(c.remove, (std::set<std::string>{"plugin-old", "leftover"}));
    // libfoo's own old version is the upgrade, not a replacement.
    EXPECT_EQ(c.replaced, (std::set<std::string>{"oldtool"}));
    EXPECT_TRUE(c.beyondInstalling());
    // The bug the audit found: "replacing" read as a package name.
    EXPECT_EQ(c.install.count("replacing"), 0u);
    EXPECT_EQ(c.upgrade.count("replacing"), 0u);
}

TEST(PlanCheckTest, ADnf4ObsoleteIsAReplacementNotAPackageCalledReplacing) {
    const PackageChanges c = nexus::system::parseDnfTransaction(kDnf4Obsolete);
    EXPECT_EQ(c.install, (std::set<std::string>{"newtool"}));
    EXPECT_EQ(c.replaced, (std::set<std::string>{"oldtool"}));
    EXPECT_TRUE(c.remove.empty());
}

TEST(PlanCheckTest, AnInstallThatAlsoRemovesDoesNotAgreeEvenWithTheSameNames) {
    FakeTools tools;
    tools.add("dnf",
        std::string("printf '%s' '") + kDnf5Mixed + "'\nexit 1\n");
    const auto check = checkPlanWithDnf(
        "newtool", std::set<std::string>{"newtool", "libfoo"});
    EXPECT_EQ(check.agreement, PlanAgreement::Differs);
    EXPECT_TRUE(check.onlyOurs.empty());
    EXPECT_TRUE(check.onlyTheirs.empty());
    EXPECT_TRUE(check.changes.beyondInstalling());
}

TEST(PlanCheckTest, RpmOstreesListLessWhatIsAlreadyHereIsWhatIsNew) {
    FakeTools tools;
    tools.add("rpm-ostree", std::string("cat <<'EOF'\n") + kRpmOstree + "EOF\n");
    tools.add("rpm", "for a in \"$@\"; do case \"$a\" in gcc) echo gcc;; -q|--qf|*NAME*) ;; "
                "*) echo \"package $a is not installed\";; esac; done\nexit 4\n");
    const auto check = nexus::system::checkPlanWithRpmOstree(
        "vlc", std::set<std::string>{"vlc", "vlc-plugin-pipewire"});
    EXPECT_EQ(check.agreement, PlanAgreement::Differs);
    EXPECT_EQ(check.refreshed, (std::set<std::string>{"gcc"}));
    EXPECT_EQ(check.theirs, (std::set<std::string>{
        "vlc", "vlc-plugin-pipewire", "daala-libs", "perl-Text-Tabs+Wrap"}));
    EXPECT_EQ(check.onlyTheirs,
              (std::vector<std::string>{"daala-libs", "perl-Text-Tabs+Wrap"}));
}

TEST(PlanCheckTest, RpmOstreeAddingNothingUnapprovedAgrees) {
    FakeTools tools;
    tools.add("rpm-ostree", std::string("cat <<'EOF'\n") + kRpmOstree + "EOF\n");
    tools.add("rpm", "echo gcc\nexit 4\n");
    const auto check = nexus::system::checkPlanWithRpmOstree(
        "vlc", std::set<std::string>{"vlc", "vlc-plugin-pipewire", "daala-libs",
                                     "perl-Text-Tabs+Wrap"});
    EXPECT_EQ(check.agreement, PlanAgreement::Agrees);
}

TEST(PlanCheckTest, ARemovalTakesWhatDnfSaysNotWhatNexusPlanned) {
    FakeTools tools;
    tools.add("dnf",
        "cat <<'EOF'\n"
        "Package  Arch  Version  Repository  Size\n"
        "Removing:\n"
        " target   x86_64 1-1 @System 1 MiB\n"
        "Removing dependent packages:\n"
        " needs-target x86_64 1-1 @System 1 MiB\n"
        "Removing unused dependencies:\n"
        " libonlyfortarget x86_64 1-1 @System 1 MiB\n"
        "EOF\nexit 1\n");
    const auto check = nexus::system::checkRemovalWithDnf(
        {"target", "libonlyfortarget"}, {"target", "libonlyfortarget"});
    EXPECT_EQ(check.agreement, PlanAgreement::Differs);
    EXPECT_EQ(check.onlyTheirs, (std::vector<std::string>{"needs-target"}));

    const auto asked = nexus::system::decideRemoval(
        {"target", "libonlyfortarget"}, check, false);
    EXPECT_TRUE(asked.allowed);
    EXPECT_EQ(asked.willChange.size(), 3u);   // the count confirmed is dnf's
    const auto unattended = nexus::system::decideRemoval(
        {"target", "libonlyfortarget"}, check, true);
    EXPECT_FALSE(unattended.allowed);         // more than planned, under -y
}

TEST(PlanCheckTest, DnfDecliningToAnswerWithoutRootIsNotARefusal) {
    FakeTools tools;
    tools.add("dnf",
        "echo 'This command has to be run with superuser privileges "
        "(under the root user on most systems).' >&2\nexit 1\n");
    const auto check = nexus::system::checkRemovalWithDnf({"target"}, {"target"});
    EXPECT_EQ(check.agreement, PlanAgreement::Unavailable);
    EXPECT_FALSE(nexus::system::decideRemoval({"target"}, check, false).allowed);
}

TEST(PlanCheckTest, AptSimulationGivesTheRemovals) {
    const auto c = nexus::system::parseAptSimulation(
        "NOTE: This is only a simulation!\n"
        "Remv target [1.0-1]\n"
        "Remv needs-target:amd64 [2.0-1]\n");
    EXPECT_EQ(c.remove, (std::set<std::string>{"target", "needs-target"}));
}

TEST(PlanCheckTest, TheInstallRuleConfirmsTheListThatRuns) {
    using nexus::system::decideInstall;
    PlanCheck dnf;
    dnf.agreement = PlanAgreement::Differs;
    dnf.theirs = {"vlc", "libvlc"};

    // Plain: dnf's list.
    auto d = decideInstall("vlc", {"vlc"}, dnf, nullptr, false);
    EXPECT_TRUE(d.allowed);
    EXPECT_EQ(d.willChange, dnf.theirs);

    // On the image: rpm-ostree's list, which is the one that runs.
    PlanCheck layer;
    layer.agreement = PlanAgreement::Differs;
    layer.theirs = {"vlc", "libvlc", "vlc-plugins-extra"};
    d = decideInstall("vlc", {"vlc"}, dnf, &layer, false);
    EXPECT_TRUE(d.allowed);
    EXPECT_EQ(d.willChange, layer.theirs);

    // rpm-ostree not asked, or refusing: nothing is layered.
    layer.agreement = PlanAgreement::Unavailable;
    EXPECT_FALSE(decideInstall("vlc", {"vlc"}, dnf, &layer, false).allowed);

    // Also removes something: typed confirmation, and never under -y.
    dnf.changes.remove = {"oldplayer"};
    d = decideInstall("vlc", {"vlc"}, dnf, nullptr, false);
    EXPECT_TRUE(d.allowed);
    EXPECT_TRUE(d.typedConfirmation);
    EXPECT_EQ(d.alsoChanges, (std::vector<std::string>{"remove oldplayer"}));
    EXPECT_FALSE(decideInstall("vlc", {"vlc"}, dnf, nullptr, true).allowed);

    // A plan without the requested package is someone else's plan.
    PlanCheck other;
    other.agreement = PlanAgreement::Differs;
    other.theirs = {"vlc-something"};
    EXPECT_FALSE(decideInstall("vlc", {"vlc"}, other, nullptr, false).allowed);
}

TEST(PlanCheckTest, ARemovalThatInstallsIsRefused) {
    PlanCheck check;
    check.agreement = PlanAgreement::Differs;
    check.changes.remove = {"target"};
    check.changes.install = {"replacement"};
    check.theirs = {"target"};
    EXPECT_FALSE(nexus::system::decideRemoval({"target"}, check, false).allowed);
}

// 0.1.93: removing on the image. rpm-ostree's dry run lists the layer
// that would REMAIN (the Asus, 14 Nov); what goes is installed − base −
// remaining.
namespace {
const char* kUninstallDryRun =
    "Checking out tree f9ef3fc... done\n"
    "Resolving dependencies... done\n"
    "Installing 2 packages:\n"
    "  gcc-16.2.1-3.fc44.x86_64 (@commandline)\n"
    "  git-2.56.1-1.fc44.x86_64 (@commandline)\n"
    "Exiting because of '--dry-run' option\n";

// rpm: the base database when --dbpath is given, the running system
// otherwise.
std::string fakeRpm(const std::string& base, const std::string& installed) {
    return "case \"$*\" in *--dbpath*) printf '" + base + "';; *) printf '" +
           installed + "';; esac\n";
}

struct BaseDb {
    std::filesystem::path path = std::filesystem::temp_directory_path() /
        ("nexus-test-basedb-" + std::to_string(::getpid()));
    BaseDb() { std::filesystem::create_directories(path); }
    ~BaseDb() { std::error_code e; std::filesystem::remove_all(path, e); }
};
}

TEST(PlanCheckTest, OnTheImageWhatGoesIsWhatIsLayeredAndNotKept) {
    BaseDb base;
    FakeTools tools;
    tools.add("rpm-ostree", std::string("cat <<'EOF'\n") + kUninstallDryRun + "EOF\n");
    tools.add("rpm", fakeRpm("bash\\nglibc\\n", "bash\\nglibc\\nnmap\\nnmap-ncat\\ngcc\\ngit\\n"));

    const auto check = nexus::system::checkRemovalWithRpmOstree(
        {"nmap"}, {"nmap"}, base.path.string());
    EXPECT_EQ(check.changes.remove, (std::set<std::string>{"nmap", "nmap-ncat"}));
    EXPECT_EQ(check.refreshed, (std::set<std::string>{"gcc", "git"}));
    EXPECT_EQ(check.agreement, PlanAgreement::Differs);
    EXPECT_EQ(check.onlyTheirs, (std::vector<std::string>{"nmap-ncat"}));

    // The count confirmed is rpm-ostree's, and more than was named is
    // never taken under -y.
    const auto asked = nexus::system::decideRemoval({"nmap"}, check, false);
    EXPECT_TRUE(asked.allowed);
    EXPECT_EQ(asked.willChange.size(), 2u);
    EXPECT_FALSE(nexus::system::decideRemoval({"nmap"}, check, true).allowed);
}

TEST(PlanCheckTest, OnTheImageANameNeverLayeredIsRefusedInRpmOstreesWords) {
    BaseDb base;
    FakeTools tools;
    tools.add("rpm-ostree",
              "echo \"error: Package/capability 'vlc' is not currently requested\" >&2\nexit 1\n");
    tools.add("rpm", fakeRpm("bash\\n", "bash\\nvlc\\n"));
    const auto check = nexus::system::checkRemovalWithRpmOstree(
        {"vlc"}, {"vlc"}, base.path.string());
    EXPECT_EQ(check.agreement, PlanAgreement::Refused);
    ASSERT_FALSE(check.refusal.empty());
    EXPECT_NE(check.refusal.front().find("not currently requested"), std::string::npos);
}

TEST(PlanCheckTest, OnTheImageWithoutTheBaseListNothingIsGuessed) {
    FakeTools tools;
    tools.add("rpm-ostree", std::string("cat <<'EOF'\n") + kUninstallDryRun + "EOF\n");
    tools.add("rpm", fakeRpm("", "bash\\nnmap\\ngcc\\ngit\\n"));
    const auto check = nexus::system::checkRemovalWithRpmOstree(
        {"nmap"}, {"nmap"}, "/nonexistent/nexus-base-db");
    EXPECT_EQ(check.agreement, PlanAgreement::Refused);
    EXPECT_FALSE(nexus::system::decideRemoval({"nmap"}, check, false).allowed);
}

TEST(PlanCheckTest, OnTheImageARemovalThatWouldAddPackagesIsRefused) {
    BaseDb base;
    FakeTools tools;
    tools.add("rpm-ostree", std::string("cat <<'EOF'\n") + kUninstallDryRun + "EOF\n");
    // git is not installed now: the remaining layer would bring it in.
    tools.add("rpm", fakeRpm("bash\\n", "bash\\nnmap\\ngcc\\n"));
    const auto check = nexus::system::checkRemovalWithRpmOstree(
        {"nmap"}, {"nmap"}, base.path.string());
    EXPECT_EQ(check.changes.install, (std::set<std::string>{"git"}));
    EXPECT_FALSE(nexus::system::decideRemoval({"nmap"}, check, false).allowed);
}

// 0.1.94, round-5 audit M1/M2.
TEST(PlanCheckTest, AThirtyTwoBitLibraryIsNotHiddenByItsSixtyFourBitTwin) {
    FakeTools tools;
    tools.add("rpm-ostree",
        "cat <<'EOF'\n"
        "Resolving dependencies... done\n"
        "Installing 2 packages:\n"
        "  steam-1.0.0.85-1.fc44.x86_64 (rpmfusion-nonfree)\n"
        "  glibc-2.43-9.fc44.i686 (updates)\n"
        "Exiting because of '--dry-run' option\n"
        "EOF\n");
    // The Asus: rpm answers by name across architectures, and only the
    // 64-bit glibc is installed.
    tools.add("rpm", "echo glibc.x86_64\nexit 1\n");
    const auto check = nexus::system::checkPlanWithRpmOstree("steam", {"steam"});
    EXPECT_EQ(check.theirs, (std::set<std::string>{"steam", "glibc.i686"}));
    EXPECT_EQ(check.onlyTheirs, (std::vector<std::string>{"glibc.i686"}));
    EXPECT_EQ(check.agreement, PlanAgreement::Differs);
}

TEST(PlanCheckTest, DnfRowsKeepTheirArchitecture) {
    const auto c = nexus::system::parseDnfTransaction(
        "Installing:\n"
        " steam   x86_64  1.0.0.85-1.fc44  rpmfusion-nonfree  1 MiB\n"
        "Installing dependencies:\n"
        " glibc   i686    2.43-9.fc44      updates            5 MiB\n"
        " libfoo  noarch  1-1.fc44         fedora             1 KiB\n");
    EXPECT_EQ(c.installKeys, (std::set<std::string>{"steam", "glibc.i686", "libfoo"}));
}

TEST(PlanCheckTest, AnRpmOstreeAnswerWithNoListIsRefusedNotAgreed) {
    FakeTools tools;
    tools.add("rpm-ostree",
        "echo 'Resolving dependencies... done'\n"
        "echo 'Something in a layout nobody has seen yet'\nexit 0\n");
    tools.add("rpm", "exit 1\n");
    const auto check = nexus::system::checkPlanWithRpmOstree("vlc", {"vlc"});
    EXPECT_EQ(check.agreement, PlanAgreement::Refused);

    PlanCheck dnf;
    dnf.agreement = PlanAgreement::Agrees;
    dnf.theirs = {"vlc"};
    EXPECT_FALSE(nexus::system::decideInstall("vlc", {"vlc"}, dnf, &check, true).allowed);
}

TEST(PlanCheckTest, OnTheImageA32BitLayeredPackageIsShownAsGoing) {
    BaseDb base;
    FakeTools tools;
    tools.add("rpm-ostree", "printf 'Resolving dependencies... done\\nInstalling 1 packages:\\n"
                            "  gcc-16.2.1-3.fc44.x86_64 (@commandline)\\n'\n");
    tools.add("rpm", fakeRpm("glibc.x86_64\\n",
                             "glibc.x86_64\\nglibc.i686\\nsteam.x86_64\\ngcc.x86_64\\n"));
    const auto check = nexus::system::checkRemovalWithRpmOstree(
        {"steam"}, {"steam"}, base.path.string());
    EXPECT_EQ(check.changes.remove, (std::set<std::string>{"steam", "glibc.i686"}));
}

// 0.1.94, round-5 audit M3: what happened is held against what was
// confirmed, and the record keeps what happened.
TEST(PlanCheckTest, WhatWasInstalledIsHeldAgainstWhatWasConfirmed) {
    const auto delta = nexus::system::compareInstalled(
        {"bash", "oldlib"},
        {"bash", "vlc", "libvlc", "glibc.i686"},
        {"vlc", "libvlc"});
    EXPECT_EQ(delta.added, (std::set<std::string>{"vlc", "libvlc", "glibc.i686"}));
    EXPECT_EQ(delta.unconfirmed, (std::set<std::string>{"glibc.i686"}));
    EXPECT_EQ(delta.removed, (std::set<std::string>{"oldlib"}));

    const auto clean = nexus::system::compareInstalled({"bash"}, {"bash", "vlc"}, {"vlc"});
    EXPECT_TRUE(clean.unconfirmed.empty());
    EXPECT_TRUE(clean.removed.empty());
}

// ---------------------------------------------------------------------
// 0.1.98: round-5 audit L3, L4, L5.

TEST(PlanCheckTest, TheVersionComesOutOfAFullPackageName) {
    EXPECT_EQ(nexus::system::evrFromNevra("vlc-1:3.0.24-1.fc44.x86_64 (updates)"),
              "1:3.0.24-1.fc44");
    EXPECT_EQ(nexus::system::evrFromNevra("daala-libs-0^20250205git24f889a-1.fc44.x86_64"),
              "0^20250205git24f889a-1.fc44");
}

namespace {
// dnf 5, with a heading this reader has never seen inside the table,
// repositories loaded before it, and a skipped package.
const char* kDnf5Unknown =
    "Updating and loading repositories:\n"
    " Fedora 44 - x86_64 - Updates          100% |   1.0 KiB/s |  10.0 KiB |  00m01s\n"
    "Repositories loaded.\n"
    "Package           Arch    Version        Repository  Size\n"
    "Installing:\n"
    " newtool          x86_64  2.0-1.fc44     updates     1 MiB\n"
    "Swapping vendor:\n"
    " libquux          x86_64  3.0-1.fc44     elsewhere   1 MiB\n"
    "Skipping packages with conflicts:\n"
    " otherthing       x86_64  1.0-1.fc44     updates     1 MiB\n"
    "Changing reason:\n"
    " libbaz           x86_64  1.0-1.fc44     @System     1 MiB\n"
    "\n"
    "Transaction Summary:\n"
    " Installing:         1 package\n";

// glibc's 64-bit build upgraded and its 32-bit build replaced, in one
// plan: only the first is the upgrade's own old version.
const char* kDnf5Multilib =
    "Package           Arch    Version        Repository  Size\n"
    "Upgrading:\n"
    " glibc            x86_64  2.43-6.fc44    updates     1 MiB\n"
    "   replacing glibc x86_64 2.43-5.fc44    @System     1 MiB\n"
    "   replacing glibc i686   2.43-5.fc44    @System     1 MiB\n";
}

TEST(PlanCheckTest, ARowUnderAnUnknownHeadingIsAskedAboutNotSkipped) {
    const PackageChanges c = nexus::system::parseDnfTransaction(kDnf5Unknown);
    EXPECT_EQ(c.install, (std::set<std::string>{"newtool"}));
    EXPECT_EQ(c.unknown, (std::set<std::string>{"Swapping vendor: libquux"}));
    EXPECT_TRUE(c.beyondInstalling());
    EXPECT_EQ(c.describeBeyondInstalling(),
              (std::vector<std::string>{"unknown change, Swapping vendor: libquux"}));

    // Before the table, after it, skipped and re-marked rows: not changes.
    const PackageChanges plain = nexus::system::parseDnfTransaction(
        "Updating and loading repositories:\n"
        " Fedora 44 - x86_64   100% | 1 KiB/s\n"
        "Installing:\n"
        " newtool x86_64 2.0-1.fc44 updates 1 MiB\n"
        "Skipping packages with conflicts:\n"
        " other x86_64 1.0-1 updates 1 MiB\n"
        "Transaction Summary:\n"
        " Installing: 1 package\n");
    EXPECT_TRUE(plain.unknown.empty());
    EXPECT_FALSE(plain.beyondInstalling());
}

TEST(PlanCheckTest, AnUnknownHeadingInAnInstallPlanNeedsATypedYes) {
    FakeTools tools;
    tools.add("dnf", std::string("cat <<'EOF'\n") + kDnf5Unknown + "EOF\nexit 1\n");
    const auto check = checkPlanWithDnf("newtool", std::set<std::string>{"newtool"});
    EXPECT_EQ(check.agreement, PlanAgreement::Differs);
    const auto asked = nexus::system::decideInstall("newtool", {"newtool"}, check, nullptr, false);
    EXPECT_TRUE(asked.allowed);
    EXPECT_TRUE(asked.typedConfirmation);
    EXPECT_FALSE(nexus::system::decideInstall("newtool", {"newtool"}, check, nullptr, true).allowed);
}

TEST(PlanCheckTest, AReplacedLibraryOfAnotherArchitectureIsNotTheUpgradesOwn) {
    const PackageChanges c = nexus::system::parseDnfTransaction(kDnf5Multilib);
    EXPECT_EQ(c.replaced,
              (std::set<std::string>{nexus::system::packageKey("glibc", "i686")}));
    EXPECT_TRUE(c.beyondInstalling());

    // dnf 4 writes the architecture on the name.
    const PackageChanges four = nexus::system::parseDnfTransaction(
        "Upgrading:\n"
        " glibc   x86_64   2.43-6.fc44   updates   1 M\n"
        "     replacing  glibc.x86_64 2.43-5.fc44\n"
        "     replacing  glibc.i686 2.43-5.fc44\n");
    EXPECT_EQ(four.replaced,
              (std::set<std::string>{nexus::system::packageKey("glibc", "i686")}));
}

namespace {
const char* kRpmOstreeLayer =
    "Resolving dependencies... done\n"
    "Installing 4 packages:\n"
    "  gcc-16.2.1-3.fc44.x86_64 (updates)\n"
    "  git-2.57.0-1.fc44.x86_64 (updates)\n"
    "  make-1:4.4.1-10.fc44.x86_64 (fedora)\n"
    "  vlc-1:3.0.24-1.fc44.x86_64 (updates)\n"
    "Exiting because of '--dry-run' option\n";
}

TEST(PlanCheckTest, PackagesLayeredEarlierAreListedWithTheirVersions) {
    FakeTools tools;
    tools.add("rpm-ostree", std::string("cat <<'EOF'\n") + kRpmOstreeLayer + "EOF\n");
    // gcc would go back a release, git forward a version, make stays.
    tools.add("rpm", "printf 'gcc.x86_64 16.2.1-4.fc44\\ngit.x86_64 2.56.1-1.fc44\\n"
                     "make.x86_64 1:4.4.1-10.fc44\\n'\nprintf 'package vlc is not installed\\n'\nexit 1\n");
    const auto check = nexus::system::checkPlanWithRpmOstree("vlc", std::set<std::string>{"vlc"});

    EXPECT_EQ(check.refreshed, (std::set<std::string>{"gcc", "git", "make"}));
    ASSERT_EQ(check.moved.size(), 2u);
    EXPECT_TRUE(check.moved.at("gcc").older);
    EXPECT_EQ(check.moved.at("gcc").from, "16.2.1-4.fc44");
    EXPECT_EQ(check.moved.at("gcc").to, "16.2.1-3.fc44");
    EXPECT_FALSE(check.moved.at("git").older);
    EXPECT_TRUE(check.unread.empty());

    // Going back is a downgrade like any other: not "agrees", typed yes.
    EXPECT_EQ(check.changes.downgrade, (std::set<std::string>{"gcc"}));
    EXPECT_EQ(check.agreement, PlanAgreement::Differs);
    PlanCheck dnf;
    dnf.agreement = PlanAgreement::Agrees;
    dnf.theirs = {"vlc"};
    const auto asked = nexus::system::decideInstall("vlc", {"vlc"}, dnf, &check, false);
    EXPECT_TRUE(asked.allowed);
    EXPECT_TRUE(asked.typedConfirmation);
}

TEST(PlanCheckTest, EnterIsNoWhenTheListIsLongerThanNexussOwnPlan) {
    using nexus::system::decideInstall;
    PlanCheck dnf;
    dnf.agreement = PlanAgreement::Agrees;
    dnf.theirs = {"vlc", "vlc-libs"};
    EXPECT_FALSE(decideInstall("vlc", {"vlc", "vlc-libs"}, dnf, nullptr, false).defaultNo);

    // rpm-ostree takes more than was planned (the Asus: 44 more for VLC).
    PlanCheck layer;
    layer.agreement = PlanAgreement::Differs;
    layer.theirs = {"vlc", "vlc-libs", "daala-libs"};
    layer.onlyTheirs = {"daala-libs"};
    const auto longer = decideInstall("vlc", {"vlc", "vlc-libs"}, dnf, &layer, false);
    EXPECT_TRUE(longer.allowed);
    EXPECT_TRUE(longer.defaultNo);

    // dnf's own extra packages count the same way.
    PlanCheck more;
    more.agreement = PlanAgreement::Differs;
    more.theirs = {"vlc", "vlc-libs", "extra"};
    EXPECT_TRUE(decideInstall("vlc", {"vlc", "vlc-libs"}, more, nullptr, false).defaultNo);
}

// 0.2.16: several names installed together. The package manager's list
// must contain every one of them; leaving one out is a different plan.
TEST(PlanCheckTest, ACombinedPlanMustContainEveryNameAskedFor) {
    PlanCheck dnf;
    dnf.agreement = PlanAgreement::Differs;
    dnf.theirs = {"git", "make", "cmake", "libuv"};
    PlanCheck layer;
    layer.agreement = PlanAgreement::Differs;
    layer.theirs = {"git", "make", "cmake", "libuv", "perl-Git"};

    const std::vector<std::string> asked{"git", "make", "cmake"};
    const auto d = nexus::system::decideInstall(asked, {"git", "make", "cmake"}, dnf, &layer, false);
    EXPECT_TRUE(d.allowed);
    EXPECT_EQ(d.willChange, layer.theirs);
    EXPECT_TRUE(d.defaultNo);

    const std::vector<std::string> more{"git", "make", "cmake", "ninja-build"};
    const auto missing = nexus::system::decideInstall(more, {}, dnf, &layer, false);
    EXPECT_FALSE(missing.allowed);
    EXPECT_NE(missing.reason.find("ninja-build"), std::string::npos);

    EXPECT_FALSE(nexus::system::decideInstall(std::vector<std::string>{}, {}, dnf, &layer, false).allowed);
}
