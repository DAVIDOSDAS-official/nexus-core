#include <gtest/gtest.h>

#include <nexus/system/specs.hpp>

#include <fstream>
#include <iterator>

using namespace nexus::system;

TEST(SpecsTest, CpuModelIsTheFirstModelName) {
    const std::string cpuinfo =
        "processor\t: 0\n"
        "vendor_id\t: GenuineIntel\n"
        "model name\t: Intel(R) Core(TM) i3-1115G4 @ 3.00GHz\n"
        "processor\t: 1\n"
        "model name\t: Intel(R) Core(TM) i3-1115G4 @ 3.00GHz\n";
    EXPECT_EQ(parseCpuModel(cpuinfo),
              "Intel(R) Core(TM) i3-1115G4 @ 3.00GHz");
}

TEST(SpecsTest, CpuModelEmptyWhenAbsent) {
    EXPECT_EQ(parseCpuModel("processor\t: 0\nflags\t: fpu\n"), "");
    EXPECT_EQ(parseCpuModel(""), "");
}

TEST(SpecsTest, CpuCoresCountsProcessorLines) {
    const std::string cpuinfo =
        "processor\t: 0\n"
        "model name\t: x\n"
        "processor\t: 1\n"
        "model name\t: x\n"
        "processor\t: 2\n"
        "processor\t: 3\n";
    EXPECT_EQ(parseCpuCores(cpuinfo), 4);
    // "processor" must be the whole key, not a prefix of another.
    EXPECT_EQ(parseCpuCores("processor_foo\t: 9\n"), 0);
    EXPECT_EQ(parseCpuCores(""), 0);
}

TEST(SpecsTest, MemoryReadsTotalAndAvailable) {
    const std::string meminfo =
        "MemTotal:        3813376 kB\n"
        "MemFree:          512000 kB\n"
        "MemAvailable:    1600000 kB\n"
        "Buffers:           20000 kB\n";
    std::uint64_t total = 0, avail = 0;
    parseMemKiB(meminfo, total, avail);
    EXPECT_EQ(total, 3813376ULL);
    EXPECT_EQ(avail, 1600000ULL);
}

TEST(SpecsTest, MemoryMissingFieldStaysZero) {
    std::uint64_t total = 0, avail = 0;
    parseMemKiB("MemTotal:        2048 kB\n", total, avail);
    EXPECT_EQ(total, 2048ULL);
    EXPECT_EQ(avail, 0ULL);
}

TEST(SpecsTest, UptimeSecondsFromFirstField) {
    EXPECT_EQ(parseUptimeSeconds("11564.72 90580.19\n"), 11564);
    EXPECT_EQ(parseUptimeSeconds("0.00 0.00\n"), 0);
    EXPECT_EQ(parseUptimeSeconds("garbage"), 0);
}

TEST(SpecsTest, UptimeFormatsLargestTwoUnits) {
    EXPECT_EQ(formatUptime(30), "up less than a minute");
    EXPECT_EQ(formatUptime(60), "1 min");
    EXPECT_EQ(formatUptime(125), "2 mins");
    EXPECT_EQ(formatUptime(3600), "1 hour");
    EXPECT_EQ(formatUptime(3 * 3600 + 12 * 60), "3 hours, 12 mins");
    // Largest two only: days + hours, minutes dropped.
    EXPECT_EQ(formatUptime(2 * 86400 + 4 * 3600 + 5 * 60),
              "2 days, 4 hours");
    // A zero middle unit is skipped, not shown as "0 hours".
    EXPECT_EQ(formatUptime(86400 + 5 * 60), "1 day, 5 mins");
}

TEST(SpecsTest, OsReleaseValueStripsQuotes) {
    const std::string os =
        "NAME=\"Nexus-CORE\"\n"
        "VERSION_ID=44\n"
        "VARIANT_ID=kde\n"
        "PRETTY_NAME=\"Fedora Linux 44 (Workstation Edition)\"\n";
    EXPECT_EQ(parseOsReleaseValue(os, "NAME"), "Nexus-CORE");
    EXPECT_EQ(parseOsReleaseValue(os, "VERSION_ID"), "44");
    EXPECT_EQ(parseOsReleaseValue(os, "VARIANT_ID"), "kde");
    EXPECT_EQ(parseOsReleaseValue(os, "PRETTY_NAME"),
              "Fedora Linux 44 (Workstation Edition)");
    EXPECT_EQ(parseOsReleaseValue(os, "MISSING"), "");
    // A key that is only a prefix of a line must not match.
    EXPECT_EQ(parseOsReleaseValue(os, "VERSION"), "");
}

TEST(SpecsTest, JsonHasEveryFieldAndEscapes) {
    SpecsInfo info;
    info.host = "nexus";
    info.model = "ASUS \"VivoBook\"";  // quotes must be escaped
    info.nexusVersion = "0.1.59";
    info.edition = "kde";
    info.cpuModel = "Intel i3";
    info.cpuCores = 4;
    info.gpus = {"Intel Iris Xe (i915)"};
    info.ramUsedMiB = 2000;
    info.ramTotalMiB = 3724;
    info.disks.push_back({"/var", 13ULL << 30, 229ULL << 30});
    info.ntsync = true;
    info.addons = {"gaming", "hosting"};
    info.addonsLine = "gaming, hosting";
    info.secureBoot = "off";
    info.encryption = "on (LUKS)";
    info.firewall = "on";
    info.signature = "signed";

    const std::string json = specsJson(info);

    EXPECT_NE(json.find("\"host\": \"nexus\""), std::string::npos);
    EXPECT_NE(json.find("\"model\": \"ASUS \\\"VivoBook\\\"\""),
              std::string::npos);
    EXPECT_NE(json.find("\"cpu_cores\": 4"), std::string::npos);
    EXPECT_NE(json.find("\"ntsync\": true"), std::string::npos);
    EXPECT_NE(json.find("\"addons\": [\"gaming\", \"hosting\"]"),
              std::string::npos);
    EXPECT_NE(json.find("\"addons_line\": \"gaming, hosting\""),
              std::string::npos);
    EXPECT_NE(json.find("\"encryption\": \"on (LUKS)\""),
              std::string::npos);
    EXPECT_NE(json.find("\"used_bytes\": 13958643712"), std::string::npos);
    // ntsync false serialises as a bare boolean, not a string.
    SpecsInfo off;
    EXPECT_NE(specsJson(off).find("\"ntsync\": false"), std::string::npos);
}

// Round-4 audit L6 (0.1.99).
TEST(SpecsTest, AnAbsurdUptimeIsZeroNotUndefined) {
    EXPECT_EQ(parseUptimeSeconds("1e300 0\n"), 0);
    EXPECT_EQ(parseUptimeSeconds("inf 0\n"), 0);
    EXPECT_EQ(parseUptimeSeconds("nan 0\n"), 0);
    EXPECT_EQ(parseUptimeSeconds("31000000000 0\n"), 31000000000L);
}

// 0.2.26, the Acer: specs drew its own logo, and it was wrong. The logo
// now comes from image/fastfetch/nexus-logo.txt; these say what is done
// to it on the way to the screen, and nothing else.
TEST(SpecsTest, LogoWithoutColoursIsTheFileWithItsMarksTakenOut) {
    const std::string file = "$2$1o$2  $1o$2\n$2| \\ |\n";
    EXPECT_EQ(renderLogo(file, "", "", ""), "o  o\n| \\ |\n");
}

TEST(SpecsTest, LogoNodesAreColourOneAndLinesColourTwo) {
    const std::string file = "$2$1o$2--$1o$2\n";
    EXPECT_EQ(renderLogo(file, "N", "E", "R"), "ENoE--NoER\n");
}

TEST(SpecsTest, LogoFromTheRepositoryKeepsEveryCharacter) {
    std::ifstream in(std::string(NEXUS_SOURCE_DIR) +
                     "/image/fastfetch/nexus-logo.txt");
    ASSERT_TRUE(in.good());
    const std::string file((std::istreambuf_iterator<char>(in)),
                           std::istreambuf_iterator<char>());
    std::string stripped;
    for (std::size_t i = 0; i < file.size(); ++i) {
        if (file[i] == '$' && i + 1 < file.size() &&
            (file[i + 1] == '1' || file[i + 1] == '2')) {
            ++i;
        } else {
            stripped += file[i];
        }
    }
    EXPECT_EQ(renderLogo(file, "", "", ""), stripped);
}

// 0.2.26, the Acer: "/boot 0 / 1 GiB" where `df -h /boot` said 553M
// used of 2.0G. Below 10 GiB, one decimal.
TEST(SpecsTest, DiskSizesBelowTenGiBShowOneDecimal) {
    constexpr std::uint64_t kMiB = 1024ULL * 1024;
    constexpr std::uint64_t kGiB = 1024 * kMiB;
    DiskUse boot;
    boot.mount = "/boot";
    boot.usedBytes = 553 * kMiB;
    // df -h rounds up, so "2.0G" is any size above 1.9 GiB up to 2 GiB.
    // The Acer's exact byte count was not read; both ends of that range:
    boot.totalBytes = kGiB * 19 / 10 + kMiB;
    EXPECT_EQ(formatDiskUse(boot), "/boot  0.5 / 1.9 GiB");
    boot.totalBytes = 2 * kGiB - kMiB;
    EXPECT_EQ(formatDiskUse(boot), "/boot  0.5 / 1.9 GiB");
    // The old whole-GiB figure for the same disk was "0 / 1".
}

TEST(SpecsTest, DiskSizesAreCutDownToTheTenthNotRoundedUp) {
    constexpr std::uint64_t kGiB = 1024ULL * 1024 * 1024;
    EXPECT_EQ(formatGiB(2 * kGiB), "2.0");
    EXPECT_EQ(formatGiB(9 * kGiB + kGiB / 2), "9.5");
    EXPECT_EQ(formatGiB(9 * kGiB + kGiB * 99 / 100), "9.9");
    EXPECT_EQ(formatGiB(0), "0.0");
}

TEST(SpecsTest, DiskSizesFromTenGiBAreWhole) {
    constexpr std::uint64_t kGiB = 1024ULL * 1024 * 1024;
    EXPECT_EQ(formatGiB(10 * kGiB), "10");
    EXPECT_EQ(formatGiB(237 * kGiB + kGiB * 9 / 10), "237");
}
