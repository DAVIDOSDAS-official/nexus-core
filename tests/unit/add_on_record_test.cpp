// Which add-ons `nexus specs` shows (0.2.26, the Acer: "Add-ons:
// hosting" on a machine with codecs, development and cybersecurity
// layered). `nexus setup --apply` records the add-ons in root's log;
// specs shows one only from that record, and only while its packages
// are still layered.

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <unistd.h>

#include <nexus/system/add_on_record.hpp>
#include <nexus/system/transaction_log.hpp>

using namespace nexus::system;

namespace {

struct TemporaryLog {
    std::string path;
    TemporaryLog()
        : path((std::filesystem::temp_directory_path() /
                ("nexus-add-on-log-" + std::to_string(::getpid()) + "-" +
                 std::to_string(std::rand()))).string()) {}
    ~TemporaryLog() {
        std::error_code error;
        std::filesystem::remove(path, error);
        std::filesystem::remove(path + ".lock", error);
        std::filesystem::remove(path + ".new", error);
    }
};

std::string fileText(const std::string& path) {
    std::ifstream in(path);
    std::stringstream text;
    text << in.rdbuf();
    return text.str();
}

// A setup record as commandInstallLayered writes it: rpm-ostree staged
// the deployment, so the outcome is "staged ..." and the packages are
// "Attempted" (staged is not "applied").
TransactionRecord setupRecord(const AddOnPackages& addOns) {
    TransactionRecord record;
    record.when = "2026-12-06T10:00:00Z";
    record.request = "setup: ffmpeg-free gcc make";
    record.resolved = "ffmpeg-free gcc make";
    record.packages = {"ffmpeg-free", "gcc", "make", "libavcodec-free"};
    record.outcome = "staged (rpm-ostree's confirmed list; not compared with "
                     "the machine until it starts the new deployment)";
    record.succeeded = false;
    record.addOns = addOns;
    return record;
}

TransactionRecord fromMachine(TransactionRecord record) {
    record.source = TransactionSource::Machine;
    return record;
}

const AddOnPackages kCodecsAndDevelopment = {
    {"codecs", {"ffmpeg-free"}},
    {"development", {"gcc", "make"}},
};

}  // namespace

// --- Names recorded ------------------------------------------------

TEST(AddOnRecordTest, SetupRecordWritesTheAddOnNamesAndTheirPackages) {
    TemporaryLog log;
    ASSERT_TRUE(recordTransaction(log.path, setupRecord(kCodecsAndDevelopment)));

    const std::string text = fileText(log.path);
    EXPECT_NE(text.find("Add-ons: codecs, development\n"), std::string::npos) << text;
    EXPECT_NE(text.find("Add-on-Packages: codecs=ffmpeg-free; development=gcc make\n"),
              std::string::npos) << text;
}

TEST(AddOnRecordTest, ARecordWithoutAddOnsWritesNoAddOnLines) {
    TemporaryLog log;
    TransactionRecord record = setupRecord({});
    record.request = "gcc";
    ASSERT_TRUE(recordTransaction(log.path, record));
    EXPECT_EQ(fileText(log.path).find("Add-on"), std::string::npos);
}

TEST(AddOnRecordTest, EachPackageGoesToTheAddOnsWhoseRequirementItIs) {
    const std::map<std::string, std::set<std::string>> requirements = {
        {"codecs", {"video-codecs"}},
        {"development", {"c-compiler", "build-tool", "version-control"}},
        {"cybersecurity", {"version-control", "network-scanner"}},
        {"gaming", {"game-launcher"}},   // all of it already there
    };
    const std::vector<std::pair<std::string, std::string>> installed = {
        {"video-codecs", "ffmpeg-free"},
        {"c-compiler", "gcc"},
        {"build-tool", "make"},
        {"version-control", "git"},      // shared by two add-ons
        {"network-scanner", "nmap"},
    };
    const AddOnPackages got = addOnPackagesFor(requirements, installed);
    ASSERT_EQ(got.size(), 4u);
    EXPECT_EQ(got.at("codecs"), (std::set<std::string>{"ffmpeg-free"}));
    EXPECT_EQ(got.at("development"), (std::set<std::string>{"gcc", "make", "git"}));
    EXPECT_EQ(got.at("cybersecurity"), (std::set<std::string>{"git", "nmap"}));
    EXPECT_TRUE(got.at("gaming").empty());
}

// --- Names read back -----------------------------------------------

TEST(AddOnRecordTest, AddOnsAreReadBackFromTheLog) {
    TemporaryLog log;
    ASSERT_TRUE(recordTransaction(log.path, setupRecord(kCodecsAndDevelopment)));

    const auto records = readTransactions(log.path, TransactionSource::Machine);
    ASSERT_EQ(records.size(), 1u);
    EXPECT_EQ(records[0].addOns, kCodecsAndDevelopment);

    const auto summary =
        addOnsFromHistory(records, {"ffmpeg-free", "gcc", "make", "htop"});
    EXPECT_EQ(summary.known, AddOnsKnown::Recorded);
    EXPECT_EQ(describeAddOns(summary), "codecs, development");
}

TEST(AddOnRecordTest, ASecondSetupAddsToTheFirst) {
    TemporaryLog log;
    ASSERT_TRUE(recordTransaction(log.path, setupRecord({{"codecs", {"ffmpeg-free"}}})));
    ASSERT_TRUE(recordTransaction(log.path, setupRecord({{"cybersecurity", {"nmap"}}})));
    const auto summary = addOnsFromHistory(
        readTransactions(log.path, TransactionSource::Machine), {"ffmpeg-free", "nmap"});
    EXPECT_EQ(describeAddOns(summary), "codecs, cybersecurity");
}

TEST(AddOnRecordTest, OnlyRootsLogCounts) {
    // The person's own log: they can write anything into it.
    TransactionRecord own = setupRecord(kCodecsAndDevelopment);
    own.source = TransactionSource::Own;
    TransactionRecord unknown = setupRecord(kCodecsAndDevelopment);
    unknown.source = TransactionSource::Unknown;
    const auto summary =
        addOnsFromHistory({own, unknown}, {"ffmpeg-free", "gcc", "make"});
    EXPECT_NE(summary.known, AddOnsKnown::Recorded);
    EXPECT_TRUE(summary.shown.empty());
}

TEST(AddOnRecordTest, AnUnfinishedOrFailedSetupDoesNotCount) {
    TransactionRecord started = fromMachine(setupRecord(kCodecsAndDevelopment));
    started.outcome = "started";
    started.unfinished = true;
    TransactionRecord failed = fromMachine(setupRecord(kCodecsAndDevelopment));
    failed.outcome = "failed";
    const auto summary = addOnsFromHistory({started, failed}, {"ffmpeg-free"});
    EXPECT_EQ(summary.known, AddOnsKnown::NotRecorded);
}

TEST(AddOnRecordTest, OddNamesInTheLogAreLeftOut) {
    const AddOnPackages got = parseAddOns(
        "codecs, Bad Name, ../x, \x1b[31mred",
        "codecs=ffmpeg-free ba\x01d \x1b[2J; notnamed=gcc; ../x=make");
    ASSERT_EQ(got.size(), 1u);
    EXPECT_EQ(got.at("codecs"), (std::set<std::string>{"ffmpeg-free"}));
}

// --- An add-on whose packages were removed later --------------------

TEST(AddOnRecordTest, AnAddOnWhosePackagesWereRemovedIsNotShown) {
    const std::vector<TransactionRecord> records = {
        fromMachine(setupRecord(kCodecsAndDevelopment))};
    // `nexus remove ffmpeg-free` later: codecs has nothing layered.
    const auto summary = addOnsFromHistory(records, {"gcc", "make"});
    EXPECT_EQ(describeAddOns(summary), "development");
    EXPECT_EQ(summary.removed, (std::vector<std::string>{"codecs"}));
}

TEST(AddOnRecordTest, AnAddOnWithSomePackagesRemovedSaysHowMany) {
    const std::vector<TransactionRecord> records = {
        fromMachine(setupRecord(kCodecsAndDevelopment))};
    const auto summary = addOnsFromHistory(records, {"ffmpeg-free", "gcc"});
    EXPECT_EQ(describeAddOns(summary), "codecs, development (1 of 2 packages)");
}

TEST(AddOnRecordTest, EveryAddOnRemovedSaysSo) {
    const std::vector<TransactionRecord> records = {
        fromMachine(setupRecord(kCodecsAndDevelopment))};
    const auto summary = addOnsFromHistory(records, {"htop"});
    EXPECT_EQ(describeAddOns(summary),
              "none still layered (codecs, development removed)");
}

TEST(AddOnRecordTest, AnAddOnThatNeededNothingIsShown) {
    // Everything it asked for was in the image already: nothing layered,
    // nothing to have been removed.
    const std::vector<TransactionRecord> records = {
        fromMachine(setupRecord({{"gaming", {}}}))};
    EXPECT_EQ(describeAddOns(addOnsFromHistory(records, {})), "gaming");
}

// --- A log with no record ------------------------------------------

TEST(AddOnRecordTest, LayeredPackagesWithNoRecordAreNotRecordedNotGuessed) {
    TemporaryLog log;
    // A setup from before 0.2.26: packages, no add-on names.
    ASSERT_TRUE(recordTransaction(log.path, setupRecord({})));
    const auto summary = addOnsFromHistory(
        readTransactions(log.path, TransactionSource::Machine),
        {"ffmpeg-free", "gcc", "make", "cockpit-bridge"});
    EXPECT_EQ(summary.known, AddOnsKnown::NotRecorded);
    EXPECT_TRUE(summary.shown.empty());
    EXPECT_EQ(describeAddOns(summary), "not recorded (set up before 0.2.26)");
}

TEST(AddOnRecordTest, NoLogAndNothingLayeredIsNone) {
    TemporaryLog log;   // never written
    const auto summary = addOnsFromHistory(
        readTransactions(log.path, TransactionSource::Machine), {});
    EXPECT_EQ(describeAddOns(summary), "none");
}

TEST(AddOnRecordTest, AnUnreadableLogIsSaid) {
    AddOnsSummary summary;
    summary.known = AddOnsKnown::Unreadable;
    EXPECT_EQ(describeAddOns(summary),
              "unknown (the machine's log could not be read)");
}

// --- Chosen add-ons that are already here (0.2.26, the Acer) --------
//
// `nexus setup codecs --apply` with codecs already layered said "This
// machine already is what you asked for" and wrote nothing, so specs
// said "not recorded" for good. Now --apply, after a yes, records the
// add-ons from the layered packages that already satisfy them.

TEST(AddOnRecordTest, AlreadyThereRecordsOnlyLayeredPackagesForEachAddOn) {
    const std::map<std::string, std::set<std::string>> requirements = {
        {"codecs", {"video-codecs", "audio-codecs"}},
        {"development", {"c-compiler"}},
    };
    const std::vector<std::pair<std::string, std::string>> satisfied = {
        {"video-codecs", "ffmpeg-free"},   // layered
        {"audio-codecs", "pipewire"},      // came with the image
        {"c-compiler", "gcc"},             // came with the image
    };
    const AddOnPackages got =
        alreadyLayeredFor(requirements, satisfied, {"ffmpeg-free", "htop"});
    ASSERT_EQ(got.size(), 2u);
    EXPECT_EQ(got.at("codecs"), (std::set<std::string>{"ffmpeg-free"}));
    EXPECT_TRUE(got.at("development").empty());
}

TEST(AddOnRecordTest, AlreadyThereRecordInstallsNothingAndReadsBack) {
    TemporaryLog log;
    const AddOnPackages already = {{"codecs", {"ffmpeg-free"}}};
    const TransactionRecord record =
        addOnsOnlyRecord(already, "2026-12-06T12:00:00Z");
    EXPECT_TRUE(record.packages.empty());
    EXPECT_EQ(record.request, "setup: codecs");
    EXPECT_EQ(record.resolved, "nothing to install");
    EXPECT_EQ(record.outcome, "recorded");
    ASSERT_TRUE(recordTransaction(log.path, record));

    const std::string text = fileText(log.path);
    EXPECT_EQ(text.find("Added:"), std::string::npos) << text;
    EXPECT_EQ(text.find("Attempted:"), std::string::npos) << text;
    EXPECT_NE(text.find("Add-ons: codecs\n"), std::string::npos) << text;

    const auto summary = addOnsFromHistory(
        readTransactions(log.path, TransactionSource::Machine), {"ffmpeg-free"});
    EXPECT_EQ(describeAddOns(summary), "codecs");
    // And it goes, like any other, when its packages are removed.
    EXPECT_EQ(describeAddOns(addOnsFromHistory(
                  readTransactions(log.path, TransactionSource::Machine), {"htop"})),
              "none still layered (codecs removed)");
}

TEST(AddOnRecordTest, AlreadyThereSaysRecordedAndNothingToInstall) {
    EXPECT_EQ(recordedNothingToInstall({{"codecs", {"ffmpeg-free"}}}),
              "recorded: codecs; nothing to install");
    EXPECT_EQ(recordedNothingToInstall({{"codecs", {}}, {"development", {"gcc"}}}),
              "recorded: codecs, development; nothing to install");
}

TEST(AddOnRecordTest, AlreadyThereAsksYesOrNoLikeAnyApply) {
    const AddOnPackages already = {{"codecs", {"ffmpeg-free"}}};
    const std::string path = "/var/lib/nexus/transactions.log";
    for (const std::string& yes : {"y\n", "Y\n", "yes\n"}) {
        std::istringstream in(yes);
        std::ostringstream out;
        EXPECT_TRUE(confirmRecordOnly(already, path, false, in, out)) << yes;
        EXPECT_NE(out.str().find("Record codecs in " + path +
                                 " (nothing is installed)? [y/N]"),
                  std::string::npos) << out.str();
    }
    for (const std::string& no : {"n\n", "\n", "no\n", "yess\n", ""}) {
        std::istringstream in(no);
        std::ostringstream out;
        EXPECT_FALSE(confirmRecordOnly(already, path, false, in, out))
            << "answer: \"" << no << "\"";
    }
}

TEST(AddOnRecordTest, AlreadyThereWithYesRecordsWithoutReading) {
    std::istringstream in("n\n");   // would be a no if it were read
    std::ostringstream out;
    EXPECT_TRUE(confirmRecordOnly({{"codecs", {"ffmpeg-free"}}},
                                  "/var/lib/nexus/transactions.log", true, in, out));
    EXPECT_NE(out.str().find("-y given"), std::string::npos);
    std::string rest;
    std::getline(in, rest);
    EXPECT_EQ(rest, "n");
}
