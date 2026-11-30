// The install summary on the image counts and sizes rpm-ostree's
// checked list, not Nexus's own plan (0.2.24, the Acer, 30 Nov: setup
// said "New 168 packages, Download 141 MB, On disk about 512 MB" and
// rpm-ostree layered 14 packages, 19.6 MB).

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include <nexus/component.hpp>
#include <nexus/system/plan_check.hpp>

using nexus::Component;
using nexus::ComponentType;
using nexus::system::CheckedPlanSize;
using nexus::system::PlanCheck;
using nexus::system::describeCheckedPlan;
using nexus::system::describeUncheckedPlan;
using nexus::system::sizeCheckedPlan;

namespace {

Component package(const std::string& name, const std::string& version,
                  std::uint64_t download, std::uint64_t installed) {
    Component component(name + "-" + version, name, version, ComponentType::Library);
    component.setArchitecture("noarch");
    component.setDownloadSize(download);
    component.setInstalledSize(installed);
    return component;
}

std::string joined(const std::vector<std::string>& lines) {
    std::string text;
    for (const auto& line : lines) text += line + "\n";
    return text;
}

}  // namespace

// The Acer's case: Nexus's plan reached 168 packages because it counted
// what the image already has; rpm-ostree's list of new ones was short.
// Only rpm-ostree's list is counted and sized.
TEST(CheckedPlanSize, CountsOnlyWhatRpmOstreeAddsNotNexusPlan) {
    std::vector<Component> universe;
    for (int i = 0; i < 166; ++i) {
        universe.push_back(package("already-" + std::to_string(i), "1.0-1.fc44",
                                   800000, 3000000));
    }
    universe.push_back(package("gamemode", "1.8.2-1.fc44", 12000000, 30000000));
    universe.push_back(package("mangohud", "0.8.1-1.fc44", 7600000, 20000000));

    PlanCheck layer;
    layer.theirs = {"gamemode", "mangohud"};
    layer.refreshed = {"already-0", "already-1"};   // in the layer before: not new

    const CheckedPlanSize size = sizeCheckedPlan(layer, universe);
    EXPECT_EQ(size.packages, 2u);
    EXPECT_EQ(size.unsized, 0u);
    EXPECT_EQ(size.download, 19600000u);
    EXPECT_EQ(size.onDisk, 50000000u);

    const std::string text = joined(describeCheckedPlan(size));
    EXPECT_NE(text.find("New         2 package(s), from rpm-ostree's checked plan"), std::string::npos) << text;
    EXPECT_NE(text.find("Download    20 MB\n"), std::string::npos) << text;
    EXPECT_NE(text.find("On disk     about 50 MB\n"), std::string::npos) << text;
    EXPECT_EQ(text.find("168"), std::string::npos) << text;
}

// A size belongs to one version: the one rpm-ostree chose.
TEST(CheckedPlanSize, SizesTheVersionRpmOstreeChose) {
    std::vector<Component> universe = {
        package("vlc", "1:3.0.23-1.fc44", 90000000, 300000000),
        package("vlc", "1:3.0.24-1.fc44", 2000000, 6000000),
    };
    PlanCheck layer;
    layer.theirs = {"vlc"};
    layer.changes.versions["vlc"] = "1:3.0.24-1.fc44";

    const CheckedPlanSize size = sizeCheckedPlan(layer, universe);
    EXPECT_EQ(size.download, 2000000u);
    EXPECT_EQ(size.unsized, 0u);
}

// A package with no size in the repository data is not guessed at: the
// summary says "at least" and how many are known, never a bigger number.
TEST(CheckedPlanSize, MissingSizesAreSaidNotOverstated) {
    std::vector<Component> universe = {package("gamemode", "1.8.2-1.fc44", 12000000, 30000000)};
    PlanCheck layer;
    layer.theirs = {"gamemode", "not-in-metadata"};

    const CheckedPlanSize size = sizeCheckedPlan(layer, universe);
    EXPECT_EQ(size.packages, 2u);
    EXPECT_EQ(size.unsized, 1u);
    const std::string text = joined(describeCheckedPlan(size));
    EXPECT_NE(text.find("Download    at least 12 MB (sizes known for 1 of 2)"), std::string::npos) << text;
    EXPECT_NE(text.find("On disk     at least 30 MB (sizes known for 1 of 2)"), std::string::npos) << text;
}

TEST(CheckedPlanSize, NoKnownSizesSaysNotKnown) {
    PlanCheck layer;
    layer.theirs = {"a", "b"};
    const std::string text = joined(describeCheckedPlan(sizeCheckedPlan(layer, {})));
    EXPECT_NE(text.find("Download    not known"), std::string::npos) << text;
    EXPECT_NE(text.find("On disk     not known"), std::string::npos) << text;
    EXPECT_EQ(text.find(" MB"), std::string::npos) << text;
}

// A version rpm-ostree chose that the metadata does not have is unsized,
// not sized from another version.
TEST(CheckedPlanSize, OtherVersionIsNotUsedForTheSize) {
    std::vector<Component> universe = {package("vlc", "1:3.0.23-1.fc44", 90000000, 300000000)};
    PlanCheck layer;
    layer.theirs = {"vlc"};
    layer.changes.versions["vlc"] = "1:3.0.24-1.fc44";
    const CheckedPlanSize size = sizeCheckedPlan(layer, universe);
    EXPECT_EQ(size.unsized, 1u);
    EXPECT_EQ(size.download, 0u);
}

TEST(CheckedPlanSize, NothingCheckedCountsNothing) {
    const std::string text = joined(describeUncheckedPlan());
    EXPECT_NE(text.find("not counted"), std::string::npos) << text;
    EXPECT_EQ(text.find("package(s)"), std::string::npos) << text;
}
