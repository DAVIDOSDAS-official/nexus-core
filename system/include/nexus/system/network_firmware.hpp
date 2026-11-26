#pragma once

#include <string>
#include <vector>

// A network card with no driver, and the firmware file the kernel
// says it lacks (0.2.14, item 2 of the Preview 4 brief).
//
// The Acer, 25 Nov 2026: a fresh install had no Wi-Fi at all. `nmcli`
// listed only `lo`; `lspci -k` showed "Kernel modules: iwlwifi" and no
// "Kernel driver in use"; the kernel log named the missing file. It
// took an hour to find; `nexus doctor` now says it in one line.
//
// Pure parsing, no programs run: doctor.cpp runs `lspci -D -nnk` and
// `journalctl -k -b -o cat` and hands their output here.

namespace nexus::system {

struct NetworkCard {
    std::string address;        // "0000:00:14.3" (lspci -D)
    std::string classCode;      // "0280" wireless, "0200" ethernet
    std::string device;         // "Intel Corporation Raptor Lake PCH CNVi WiFi"
    std::string subsystem;      // "Intel Corporation Device", may be empty
    std::string ids;            // "8086:51f1"
    std::string driverInUse;    // empty: no driver bound
    std::vector<std::string> modules;   // "Kernel modules:" line

    bool wireless() const { return classCode == "0280"; }
};

// The network controllers (PCI classes 0200 and 0280) in the output of
// `lspci -D -nnk`, in order. Other devices are left out.
std::vector<NetworkCard> parseLspciNetworkCards(const std::string& lspci);

// What the kernel log says about one card. Lines are matched on the
// card's address, as the kernel writes it ("iwlwifi 0000:00:14.3: ...").
struct CardLog {
    // From "Detected Intel(R) Wi-Fi 6E AX211 160MHz": the name the
    // driver gave the card. Often better than lspci's, whose list may
    // not know the subsystem ("Device [8086:0094]" on Pop!_OS 24.04).
    std::string detectedName;

    // From "<name> is required" (iwlwifi's own summary), or else the
    // first "Direct firmware load for <file> failed": the file name
    // as the kernel wrote it. Empty when the log names none.
    std::string missingFirmware;
};

CardLog readCardLog(const std::string& kernelLog, const std::string& address);

// The name to show: the driver's, then lspci's subsystem unless it is
// only "Device", then lspci's device. "Corporation" and the like are
// dropped ("Intel Corporation" -> "Intel").
std::string cardName(const NetworkCard& card, const CardLog& log);

// The command that names the package holding a firmware file. dnf5
// searches file lists only for a pattern that starts with "/": the
// bare '*<file>*' finds nothing (fedora:44 container, 25 Nov 2026).
// Empty for a name that is not a plain file name (a folder inside
// /usr/lib/firmware is allowed: "rtw89/rtw8852c_fw.bin").
std::string firmwareProviderCommand(const std::string& file);

}  // namespace nexus::system
