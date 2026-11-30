// Packages an add-on no longer uses, named by `nexus doctor` (0.2.25,
// Preview 4). The Acer, set up before 0.2.18, still layered the
// xournalpp RPM and Fedora's full git.

#include <gtest/gtest.h>

#include <algorithm>
#include <set>
#include <string>

#include <nexus/system/alias_file.hpp>
#include <nexus/system/leftovers.hpp>
#include <nexus/system/profile_file.hpp>

#ifndef NEXUS_SOURCE_DIR
#error "NEXUS_SOURCE_DIR is set by tests/CMakeLists.txt"
#endif

using nexus::system::findAddOnLeftovers;

namespace {
const std::string kComponents = std::string(NEXUS_SOURCE_DIR) + "/components";

// The Acer's LayeredPackages on 0.2.24, as rpm-ostree listed them.
const std::vector<std::string> kAcerLayered = {
    "'gcc-c++'", "aircrack-ng", "alsa-utils", "cmake", "cockpit", "cockpit-podman",
    "distrobox", "gamemode", "gamescope", "gdb", "git", "gobuster",
    "gstreamer1-plugin-libav", "gstreamer1-plugins-bad-freeworld",
    "gstreamer1-plugins-ugly", "intel-media-driver", "isoimagewriter", "john", "ktouch",
    "libavcodec-freeworld", "make", "mangohud", "mesa-vulkan-drivers", "ninja-build",
    "nmap", "plasma-nm-openvpn", "python3-pip", "radare2", "thunderbird",
    "wireguard-tools", "wireshark", "xournalpp"};
}

TEST(LeftoversTest, NamesTheAcersXournalppAndGitWithTheCommandsToSwap) {
    const auto found = findAddOnLeftovers(kAcerLayered);
    ASSERT_EQ(found.size(), 2u);
    EXPECT_EQ(found[0].package, "xournalpp");
    EXPECT_EQ(found[0].since, "0.2.18");
    // The Flathub app first, then the package goes: never without it.
    ASSERT_EQ(found[0].swap.size(), 3u);
    EXPECT_EQ(found[0].swap[0], "nexus app install com.github.xournalpp.xournalpp --apply");
    EXPECT_EQ(found[0].swap[1], "sudo nexus remove xournalpp --apply");
    EXPECT_EQ(found[1].package, "git");
    EXPECT_EQ(found[1].swap.front(), "sudo nexus remove git --apply");
    // Every command changes nothing without --apply, or only restarts.
    for (const auto& leftover : found) {
        for (const auto& command : leftover.swap) {
            EXPECT_TRUE(command.find("--apply") != std::string::npos ||
                        command == "systemctl reboot") << command;
        }
    }
}

TEST(LeftoversTest, NothingToSayAfterTheSwap) {
    // David removed both on 30 Nov (sudo rpm-ostree uninstall xournalpp git).
    std::vector<std::string> after;
    for (const auto& name : kAcerLayered) {
        if (name != "git" && name != "xournalpp") after.push_back(name);
    }
    EXPECT_TRUE(findAddOnLeftovers(after).empty());
    EXPECT_TRUE(findAddOnLeftovers({}).empty());
    // Names are matched whole: git-core, gitk or a quoted 'git' are not git
    // unless they are git.
    EXPECT_TRUE(findAddOnLeftovers({"git-core", "gitk", "xournalpp-plugins"}).empty());
    EXPECT_EQ(findAddOnLeftovers({"'git'"}).size(), 1u);
}

// A row stays true only while no add-on layers that package any more:
// held against the profiles and Fedora's aliases themselves.
TEST(LeftoversTest, NoAddOnStillLayersARetiredPackage) {
    const auto loaded = nexus::system::parseProfileDirectory(kComponents + "/profiles");
    ASSERT_FALSE(loaded.profiles.empty());
    const auto rpm = nexus::system::parseAliasFile(kComponents + "/aliases/rpm.aliases");
    ASSERT_TRUE(rpm.problems.empty());

    std::set<std::string> layeredByAnAddOn;
    for (const auto& profile : loaded.profiles) {
        for (const auto& requirement : profile.requirements) {
            bool fromFlathub = false;
            for (const auto& alternative : requirement.alternatives) {
                fromFlathub |= profile.flatpak.count(alternative.capability) > 0;
            }
            if (fromFlathub) continue;
            for (const auto& alternative : rpm.table.expand(requirement).alternatives) {
                layeredByAnAddOn.insert(alternative.capability);
            }
        }
    }
    for (const auto& row : nexus::system::retiredAddOnPackages()) {
        EXPECT_EQ(layeredByAnAddOn.count(row.package), 0u)
            << row.package << " is still what an add-on asks for on Fedora";
    }

    // And the Flathub app the swap installs is the one school names.
    const auto school = std::find_if(loaded.profiles.begin(), loaded.profiles.end(),
                                     [](const auto& p) { return p.name == "school"; });
    ASSERT_NE(school, loaded.profiles.end());
    const auto annotator = school->flatpak.find("pdf-annotator");
    ASSERT_NE(annotator, school->flatpak.end());
    const auto rows = nexus::system::retiredAddOnPackages();
    const auto xournal = std::find_if(rows.begin(), rows.end(),
                                      [](const auto& r) { return r.package == "xournalpp"; });
    ASSERT_NE(xournal, rows.end());
    EXPECT_EQ(xournal->swap[0], "nexus app install " + annotator->second + " --apply");
}
