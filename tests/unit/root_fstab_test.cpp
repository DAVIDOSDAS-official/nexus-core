#include <gtest/gtest.h>

#include <nexus/system/root_fstab.hpp>

using namespace nexus::system;

namespace {

// What Anaconda 45.30 wrote on the first F45 install from the local
// ISO (VM, 2 disks, Installation Destination screen, 7 Dec 2026).
const std::string kBtrfsFstab =
    "#\n"
    "# /etc/fstab\n"
    "#\n"
    "UUID=30c8 / btrfs subvol=root,compress=zstd:1,ro,x-systemd.device-timeout=0 0 0\n"
    "UUID=0250 /boot ext4 ro 1 2\n"
    "UUID=3F47 /boot/efi vfat umask=0077,shortname=winnt 0 2\n"
    "UUID=30c8 /home btrfs subvol=home,compress=zstd:1,x-systemd.device-timeout=0 0 0\n";

const std::string kBtrfsArgs =
    "BOOT_IMAGE=(hd0,gpt2)/boot/ostree/default-abc/vmlinuz-6.19 "
    "root=UUID=30c8 rootflags=subvol=root rd.luks.uuid=luks-1 rw "
    "ostree=/ostree/boot.1/default/abc/0 rhgb quiet";

}  // namespace

TEST(RootFstabTest, BtrfsCompressMovesToRootflagsAndLineIsCommentedOut) {
    const auto plan = planRootFstab(kBtrfsFstab, kBtrfsArgs, "2026-12-07");
    ASSERT_EQ(plan.verdict, RootFstabVerdict::Move) << plan.reason;
    EXPECT_EQ(plan.moving, std::vector<std::string>{"compress=zstd:1"});
    EXPECT_TRUE(plan.hadRootflags);
    EXPECT_EQ(plan.rootflagsBefore, "subvol=root");
    EXPECT_EQ(plan.rootflags, "subvol=root,compress=zstd:1");
    // The / line is gone as a line, kept as a dated comment; nothing
    // else changes, /home's compress included.
    EXPECT_EQ(plan.newFstab.find("\nUUID=30c8 / btrfs"), std::string::npos);
    EXPECT_NE(plan.newFstab.find(
                  "# 2026-12-07 Nexus: / takes its options from the kernel "
                  "command line (rootflags=subvol=root,compress=zstd:1)"),
              std::string::npos);
    EXPECT_NE(plan.newFstab.find("\n# UUID=30c8 / btrfs subvol=root,compress=zstd:1,ro,"),
              std::string::npos);
    EXPECT_NE(plan.newFstab.find(
                  "\nUUID=30c8 /home btrfs subvol=home,compress=zstd:1,"),
              std::string::npos);
    EXPECT_NE(plan.newFstab.find("\nUUID=0250 /boot ext4 ro 1 2\n"),
              std::string::npos);
}

TEST(RootFstabTest, XfsLineWithOnlyGenericOptionsIsFine) {
    const auto plan = planRootFstab(
        "/dev/mapper/fedora-root / xfs defaults,ro,x-systemd.device-timeout=0 0 0\n"
        "UUID=0250 /boot ext4 ro 1 2\n",
        "root=/dev/mapper/fedora-root rw", "2026-12-07");
    EXPECT_EQ(plan.verdict, RootFstabVerdict::Fine);
    EXPECT_TRUE(plan.newFstab.empty());
}

TEST(RootFstabTest, NoRootLineIsNothingToDo) {
    const auto plan = planRootFstab(
        "# UUID=30c8 / btrfs subvol=root,compress=zstd:1 0 0\n"
        "UUID=0250 /boot ext4 ro 1 2\n",
        kBtrfsArgs, "2026-12-07");
    EXPECT_EQ(plan.verdict, RootFstabVerdict::NoRootLine);
    EXPECT_TRUE(plan.newFstab.empty());
}

TEST(RootFstabTest, OptionsAlreadyInRootflagsOnlyTakeTheLineOut) {
    const auto plan = planRootFstab(
        kBtrfsFstab,
        "root=UUID=30c8 rootflags=subvol=root,compress=zstd:1 rw",
        "2026-12-07");
    ASSERT_EQ(plan.verdict, RootFstabVerdict::AlreadyThere) << plan.reason;
    EXPECT_TRUE(plan.moving.empty());
    EXPECT_EQ(plan.rootflags, "subvol=root,compress=zstd:1");
    EXPECT_FALSE(plan.newFstab.empty());
}

TEST(RootFstabTest, NoRootflagsYetIsAppended) {
    const auto plan = planRootFstab(
        "UUID=30c8 / btrfs compress=zstd:1,ro 0 0\n", "root=UUID=30c8 rw",
        "2026-12-07");
    ASSERT_EQ(plan.verdict, RootFstabVerdict::Move) << plan.reason;
    EXPECT_FALSE(plan.hadRootflags);
    EXPECT_EQ(plan.rootflags, "compress=zstd:1");
}

// Which subvolume the machine starts from is never changed here.
TEST(RootFstabTest, SubvolNotOnTheKernelCommandLineIsLeft) {
    const auto missing = planRootFstab(kBtrfsFstab, "root=UUID=30c8 rw",
                                       "2026-12-07");
    EXPECT_EQ(missing.verdict, RootFstabVerdict::Leave);
    EXPECT_TRUE(missing.newFstab.empty());
    EXPECT_TRUE(missing.rootflags.empty());

    const auto other = planRootFstab(
        kBtrfsFstab, "root=UUID=30c8 rootflags=subvol=root2 rw",
        "2026-12-07");
    EXPECT_EQ(other.verdict, RootFstabVerdict::Leave);
}

TEST(RootFstabTest, ConflictingValueIsLeft) {
    const auto plan = planRootFstab(
        kBtrfsFstab, "root=UUID=30c8 rootflags=subvol=root,compress=lzo rw",
        "2026-12-07");
    EXPECT_EQ(plan.verdict, RootFstabVerdict::Leave);
    EXPECT_NE(plan.reason.find("compress=lzo"), std::string::npos);
}

// A key the kernel does not know in rootflags= stops the machine from
// starting: anything off the list is left for a person.
TEST(RootFstabTest, UnknownOrNonBtrfsOptionsAreLeft) {
    EXPECT_EQ(planRootFstab("UUID=1 / btrfs subvol=root,nodatacow 0 0\n",
                            "rootflags=subvol=root", "d").verdict,
              RootFstabVerdict::Leave);
    EXPECT_EQ(planRootFstab("UUID=1 / xfs inode64 0 0\n", "", "d").verdict,
              RootFstabVerdict::Leave);
    EXPECT_EQ(planRootFstab("UUID=1 / ext4 data=journal 0 0\n", "", "d").verdict,
              RootFstabVerdict::Leave);
}

TEST(RootFstabTest, OddInputIsLeftNotRewritten) {
    // Two / lines.
    EXPECT_EQ(planRootFstab("UUID=1 / btrfs compress 0 0\n"
                            "UUID=2 / btrfs compress 0 0\n", "", "d").verdict,
              RootFstabVerdict::Leave);
    // rootflags= twice.
    EXPECT_EQ(planRootFstab(kBtrfsFstab,
                            "rootflags=subvol=root rootflags=subvol=root",
                            "d").verdict,
              RootFstabVerdict::Leave);
    // Characters that do not belong on a kernel command line.
    EXPECT_EQ(planRootFstab("UUID=1 / btrfs subvol=root,compress=zstd;1 0 0\n",
                            "rootflags=subvol=root", "d").verdict,
              RootFstabVerdict::Leave);
    EXPECT_EQ(planRootFstab(kBtrfsFstab, "rootflags=subvol=root,\"x\"", "d")
                  .verdict,
              RootFstabVerdict::Leave);
    // Nothing at all.
    EXPECT_EQ(planRootFstab("", "", "d").verdict, RootFstabVerdict::NoRootLine);
}

TEST(RootFstabTest, OptionLists) {
    for (const char* generic : {"ro", "rw", "defaults", "x-systemd.device-timeout=0",
                                "noatime", "relatime", "nodev", "nosuid",
                                "noexec", "nofail", "noauto", "_netdev"}) {
        EXPECT_TRUE(rootOptionIsGeneric(generic)) << generic;
    }
    EXPECT_FALSE(rootOptionIsGeneric("compress=zstd:1"));
    EXPECT_FALSE(rootOptionIsGeneric("lazytime"));
    EXPECT_FALSE(rootOptionIsGeneric("sync"));
    for (const char* moves : {"subvol=root", "compress=zstd:1", "compress",
                              "compress-force=zstd", "ssd", "discard=async",
                              "space_cache=v2", "commit=120", "autodefrag"}) {
        EXPECT_TRUE(rootOptionCanMove(moves)) << moves;
    }
    for (const char* stays : {"lazytime", "subvol=", "user_subvol_rm_allowed",
                              "nodatacow", "inode64"}) {
        EXPECT_FALSE(rootOptionCanMove(stays)) << stays;
    }
}

// 0.2.33, code review: mount flags beside the btrfs options no longer
// stop the move, and on a line of their own they are not reported.
TEST(RootFstabTest, MountFlagsBesideBtrfsOptionsDoNotStopTheMove) {
    const auto plan = planRootFstab(
        "UUID=30c8 / btrfs subvol=root,compress=zstd:1,noatime,nofail 0 0\n",
        kBtrfsArgs, "2026-12-07");
    ASSERT_EQ(plan.verdict, RootFstabVerdict::Move) << plan.reason;
    EXPECT_EQ(plan.rootflags, "subvol=root,compress=zstd:1");
    ASSERT_EQ(plan.moving.size(), 1u);
    EXPECT_EQ(plan.moving[0], "compress=zstd:1");

    EXPECT_EQ(planRootFstab("UUID=1 / xfs defaults,noatime,nodev 0 0\n", "",
                            "d").verdict,
              RootFstabVerdict::Fine);
}

// 0.2.34, cloud review: a value btrfs does not take stops the root
// mount at the next start just as an unknown key does; never moved.
TEST(RootFstabTest, UnknownValuesAreNeverMoved) {
    for (const char* bad : {"compress=lz4", "compress=zstd:0", "compress=zstd:16",
                            "compress=zstd:01", "compress-force=zlib:10",
                            "discard=on", "commit=30s", "commit=0",
                            "commit=301", "space_cache=v1", "subvolid=abc"}) {
        EXPECT_FALSE(rootOptionCanMove(bad)) << bad;
        const auto plan = planRootFstab(
            std::string("UUID=30c8 / btrfs subvol=root,") + bad + " 0 0\n",
            kBtrfsArgs, "d");
        EXPECT_EQ(plan.verdict, RootFstabVerdict::Leave) << bad;
        EXPECT_TRUE(plan.rootflags.empty()) << bad;
    }
    for (const char* good : {"compress=zstd", "compress=zstd:3", "compress=zstd:15",
                             "compress=lzo", "compress=zlib:9", "compress=no",
                             "compress-force=zstd:1", "discard=async",
                             "discard=sync", "commit=120", "space_cache=v2",
                             "subvolid=257"}) {
        EXPECT_TRUE(rootOptionCanMove(good)) << good;
    }
}
