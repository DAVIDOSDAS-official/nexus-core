#include <gtest/gtest.h>

#include <nexus/system/network_firmware.hpp>

using nexus::system::cardName;
using nexus::system::firmwareProviderCommand;
using nexus::system::parseLspciNetworkCards;
using nexus::system::readCardLog;

namespace {

// `lspci -D -nnk` on the Acer under Pop!_OS 24.04 (26 Nov 2026), the
// Wi-Fi card and the device after it: the card working.
const char* kAcerWorking =
    "0000:00:14.3 Network controller [0280]: Intel Corporation Raptor Lake PCH CNVi WiFi [8086:51f1] (rev 01)\n"
    "\tSubsystem: Intel Corporation Device [8086:0094]\n"
    "\tKernel driver in use: iwlwifi\n"
    "\tKernel modules: iwlwifi\n"
    "0000:00:15.0 Serial bus controller [0c80]: Intel Corporation Alder Lake PCH Serial IO I2C Controller #0 [8086:51e8] (rev 01)\n"
    "\tSubsystem: Acer Incorporated [ALI] Device [1025:171e]\n"
    "\tKernel driver in use: intel-lpss\n"
    "\tKernel modules: intel_lpss_pci\n";

// The same card under Nexus Preview 3 (25 Nov): "Kernel modules:
// iwlwifi" and no "Kernel driver in use" line (the brief). The rest of
// the block is the Pop!_OS output above, with that line taken out.
const char* kAcerNoDriver =
    "0000:00:14.3 Network controller [0280]: Intel Corporation Raptor Lake PCH CNVi WiFi [8086:51f1] (rev 01)\n"
    "\tSubsystem: Intel Corporation Device [8086:0094]\n"
    "\tKernel modules: iwlwifi\n"
    "0000:00:15.0 Serial bus controller [0c80]: Intel Corporation Alder Lake PCH Serial IO I2C Controller #0 [8086:51e8] (rev 01)\n"
    "\tKernel driver in use: intel-lpss\n";

// The kernel log on the Acer under Nexus (25 Nov), word for word from
// the brief, with lines around it as `journalctl -k -b -o cat` prints.
const char* kAcerLog =
    "i915 0000:00:02.0: [drm] Finished loading DMC firmware i915/adlp_dmc_ver2_16.bin (v2.16)\n"
    "iwlwifi 0000:00:14.3: Detected Intel(R) Wi-Fi 6E AX211 160MHz\n"
    "iwlwifi 0000:00:14.3: Direct firmware load for iwlwifi-so-a0-gf-a0-89.ucode failed with error -2\n"
    "iwlwifi 0000:00:14.3: no suitable firmware found!\n"
    "iwlwifi 0000:00:14.3: iwlwifi-so-a0-gf-a0-89 is required\n"
    "Bluetooth: hci0: Minimum firmware build 1 week 10 2014\n";

// The Acer's kernel log under Pop!_OS 24.04 (26 Nov), the card working.
const char* kAcerLogWorking =
    "iwlwifi 0000:00:14.3: enabling device (0000 -> 0002)\n"
    "iwlwifi 0000:00:14.3: PCI dev 51f1/0094, rev=0x370, rfid=0x2010d000\n"
    "iwlwifi 0000:00:14.3: Detected Intel(R) Wi-Fi 6E AX211 160MHz\n"
    "iwlwifi 0000:00:14.3: loaded firmware version 89.f7dcb3ee.0 so-a0-gf-a0-89.ucode op_mode iwlmvm\n";

}  // namespace

TEST(NetworkFirmwareTest, AWorkingCardHasItsDriver) {
    const auto cards = parseLspciNetworkCards(kAcerWorking);
    ASSERT_EQ(cards.size(), 1u);   // the serial bus controller is not one
    EXPECT_EQ(cards[0].address, "0000:00:14.3");
    EXPECT_EQ(cards[0].classCode, "0280");
    EXPECT_TRUE(cards[0].wireless());
    EXPECT_EQ(cards[0].ids, "8086:51f1");
    EXPECT_EQ(cards[0].device, "Intel Corporation Raptor Lake PCH CNVi WiFi");
    EXPECT_EQ(cards[0].subsystem, "Intel Corporation Device");
    EXPECT_EQ(cards[0].driverInUse, "iwlwifi");
    EXPECT_EQ(cards[0].modules, (std::vector<std::string>{"iwlwifi"}));

    const auto log = readCardLog(kAcerLogWorking, "0000:00:14.3");
    EXPECT_TRUE(log.missingFirmware.empty());
}

// The Acer under Nexus: no driver, and the log names the file.
TEST(NetworkFirmwareTest, TheAcersCardHasNoDriverAndTheLogNamesTheFile) {
    const auto cards = parseLspciNetworkCards(kAcerNoDriver);
    ASSERT_EQ(cards.size(), 1u);
    EXPECT_TRUE(cards[0].driverInUse.empty());
    EXPECT_EQ(cards[0].modules, (std::vector<std::string>{"iwlwifi"}));

    const auto log = readCardLog(kAcerLog, cards[0].address);
    EXPECT_EQ(log.missingFirmware, "iwlwifi-so-a0-gf-a0-89");
    EXPECT_EQ(log.detectedName, "Intel(R) Wi-Fi 6E AX211 160MHz");
    EXPECT_EQ(cardName(cards[0], log), "Intel Wi-Fi 6E AX211 160MHz");
    EXPECT_EQ(firmwareProviderCommand(log.missingFirmware),
              "dnf repoquery --whatprovides "
              "'/usr/lib/firmware/*iwlwifi-so-a0-gf-a0-89*'");
}

// A driver that only says "Direct firmware load ... failed".
TEST(NetworkFirmwareTest, WithoutIsRequiredTheFailedLoadNamesTheFile) {
    const auto log = readCardLog(
        "r8169 0000:02:00.0: Direct firmware load for rtl_nic/rtl8125b-2.fw failed with error -2\n"
        "rtw89_8852ce 0000:03:00.0: Direct firmware load for rtw89/rtw8852c_fw.bin failed with error -2\n",
        "0000:03:00.0");
    // A folder inside /usr/lib/firmware, as Realtek's are.
    EXPECT_EQ(log.missingFirmware, "rtw89/rtw8852c_fw.bin");
    EXPECT_EQ(firmwareProviderCommand(log.missingFirmware),
              "dnf repoquery --whatprovides "
              "'/usr/lib/firmware/*rtw89/rtw8852c_fw.bin*'");

    const auto plain = readCardLog(
        "brcmfmac 0000:01:00.0: Direct firmware load for brcmfmac4356-pcie.bin failed with error -2\n",
        "0000:01:00.0");
    EXPECT_EQ(plain.missingFirmware, "brcmfmac4356-pcie.bin");
}

// No driver and nothing in the log: no file is made up.
TEST(NetworkFirmwareTest, ACardWithNoLogLineNamesNoFile) {
    const auto cards = parseLspciNetworkCards(
        "0000:03:00.0 Ethernet controller [0200]: Realtek Semiconductor Co., Ltd. RTL8111/8168/8211/8411 PCI Express Gigabit Ethernet Controller [10ec:8168] (rev 15)\n"
        "\tSubsystem: Acer Incorporated [ALI] Device [1025:1430]\n");
    ASSERT_EQ(cards.size(), 1u);
    EXPECT_FALSE(cards[0].wireless());
    EXPECT_EQ(cards[0].ids, "10ec:8168");
    EXPECT_TRUE(cards[0].driverInUse.empty());
    EXPECT_TRUE(cards[0].modules.empty());

    const auto log = readCardLog(kAcerLog, cards[0].address);
    EXPECT_TRUE(log.missingFirmware.empty());
    EXPECT_TRUE(log.detectedName.empty());
    // Subsystem is only "Device": the device name, without "Co., Ltd.".
    EXPECT_EQ(cardName(cards[0], log),
              "Realtek Semiconductor RTL8111/8168/8211/8411 PCI Express "
              "Gigabit Ethernet Controller");
}

// Another card's lines are not this card's.
TEST(NetworkFirmwareTest, OnlyTheCardsOwnLogLinesCount) {
    const auto log = readCardLog(kAcerLog, "0000:00:14.30");
    EXPECT_TRUE(log.missingFirmware.empty());
    EXPECT_TRUE(readCardLog(kAcerLog, "").missingFirmware.empty());
}

// Text from the log goes into a command shown to the person: only a
// plain file name gets one.
TEST(NetworkFirmwareTest, OnlyAPlainFileNameGetsACommand) {
    EXPECT_TRUE(firmwareProviderCommand("").empty());
    EXPECT_TRUE(firmwareProviderCommand("a'; rm -rf ~; '").empty());
    EXPECT_TRUE(firmwareProviderCommand("../x").empty());
    EXPECT_TRUE(firmwareProviderCommand("a/../../etc/x").empty());
    EXPECT_TRUE(firmwareProviderCommand("/etc/shadow").empty());
    EXPECT_TRUE(firmwareProviderCommand("-x").empty());
    const auto log = readCardLog(
        "iwlwifi 0000:00:14.3: $(reboot) is required\n", "0000:00:14.3");
    EXPECT_TRUE(log.missingFirmware.empty());
}
