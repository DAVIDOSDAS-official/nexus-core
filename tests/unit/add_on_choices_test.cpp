// The add-ons' own files, read by Nexus's own parsers (0.2.18).
//
// David's decisions of 26 Nov, after the Acer's all-add-ons setup
// layered 391 packages: Xournal++ from Flathub (Fedora's package
// recommends texlive-latex-bin: 186 packages), and git-core for git on
// Fedora (the full `git` adds 63 perl packages). Measured in a container
// of the KDE image: the same plan now layers 182.

#include <gtest/gtest.h>

#include <algorithm>
#include <string>

#include <nexus/system/alias_file.hpp>
#include <nexus/system/profile_file.hpp>

#ifndef NEXUS_SOURCE_DIR
#error "NEXUS_SOURCE_DIR is set by tests/CMakeLists.txt"
#endif

namespace {
const std::string kComponents = std::string(NEXUS_SOURCE_DIR) + "/components";

std::vector<std::string> names(const nexus::Requirement& requirement) {
    std::vector<std::string> out;
    for (const auto& alternative : requirement.alternatives) out.push_back(alternative.capability);
    return out;
}
}

TEST(AddOnChoicesTest, SchoolTakesXournalppFromFlathub) {
    const auto loaded = nexus::system::parseProfileDirectory(kComponents + "/profiles");
    const auto school = std::find_if(loaded.profiles.begin(), loaded.profiles.end(),
                                     [](const auto& p) { return p.name == "school"; });
    ASSERT_NE(school, loaded.profiles.end());
    const auto found = school->flatpak.find("pdf-annotator");
    ASSERT_NE(found, school->flatpak.end());
    EXPECT_EQ(found->second, "com.github.xournalpp.xournalpp");
    // GeoGebra stays from Flathub as before.
    EXPECT_EQ(school->flatpak.count("geogebra"), 1u);
}

TEST(AddOnChoicesTest, GitOnFedoraIsGitCoreWithoutPerl) {
    const auto loaded = nexus::system::parseProfileDirectory(kComponents + "/profiles");
    const auto development = std::find_if(loaded.profiles.begin(), loaded.profiles.end(),
                                          [](const auto& p) { return p.name == "development"; });
    ASSERT_NE(development, loaded.profiles.end());
    bool asksForGitItself = false;
    bool asksForVersionControl = false;
    for (const auto& requirement : development->requirements) {
        for (const auto& name : names(requirement)) {
            asksForGitItself |= name == "git";
            asksForVersionControl |= name == "version-control";
        }
    }
    // Asking for "git" by name would pick Fedora's full git first,
    // whatever an alias says: the real name wins (alias.cpp).
    EXPECT_FALSE(asksForGitItself);
    EXPECT_TRUE(asksForVersionControl);

    const auto rpm = nexus::system::parseAliasFile(kComponents + "/aliases/rpm.aliases");
    EXPECT_TRUE(rpm.problems.empty());
    EXPECT_EQ(names(rpm.table.expand(nexus::Requirement(nexus::Constraint("version-control")))),
              (std::vector<std::string>{"version-control", "git-core"}));

    // Debian's package is called git.
    const auto dpkg = nexus::system::parseAliasFile(kComponents + "/aliases/dpkg.aliases");
    EXPECT_TRUE(dpkg.problems.empty());
    EXPECT_EQ(names(dpkg.table.expand(nexus::Requirement(nexus::Constraint("version-control")))),
              (std::vector<std::string>{"version-control", "git"}));
}
