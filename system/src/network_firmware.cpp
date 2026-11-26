#include <nexus/system/network_firmware.hpp>

#include <cctype>
#include <sstream>

namespace nexus::system {

namespace {

bool isHex(const std::string& text) {
    if (text.empty()) return false;
    for (char c : text) {
        if (!std::isxdigit(static_cast<unsigned char>(c))) return false;
    }
    return true;
}

// "Name [8086:51f1] (rev 01)" -> "Name", ids "8086:51f1". The ids are
// the last bracket holding hex:hex; a name may hold brackets of its own.
std::string splitIds(const std::string& text, std::string& ids) {
    std::size_t at = text.size();
    while (true) {
        const std::size_t open = text.rfind(" [", at == 0 ? 0 : at - 1);
        if (open == std::string::npos) break;
        const std::size_t close = text.find(']', open);
        if (close != std::string::npos) {
            const std::string inside = text.substr(open + 2, close - open - 2);
            const std::size_t colon = inside.find(':');
            if (colon != std::string::npos &&
                isHex(inside.substr(0, colon)) &&
                isHex(inside.substr(colon + 1))) {
                ids = inside;
                return text.substr(0, open);
            }
        }
        if (open == 0) break;
        at = open;
    }
    return text;
}

std::string trim(std::string text) {
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) {
        text.pop_back();
    }
    std::size_t start = 0;
    while (start < text.size() &&
           std::isspace(static_cast<unsigned char>(text[start]))) {
        ++start;
    }
    return text.substr(start);
}

bool startsWith(const std::string& text, const std::string& prefix) {
    return text.compare(0, prefix.size(), prefix) == 0;
}

// A firmware file name as the kernel writes it, relative to
// /usr/lib/firmware ("rtw89/rtw8852c_fw.bin"): no spaces, no "..", no
// leading "/" or "-", nothing a shell would read. Anything else is not
// repeated back.
bool plainFileName(const std::string& name) {
    if (name.empty() || name.size() > 200 || name[0] == '.' ||
        name[0] == '-' || name[0] == '/' ||
        name.find("..") != std::string::npos) {
        return false;
    }
    for (char c : name) {
        const bool ok = std::isalnum(static_cast<unsigned char>(c)) ||
                        c == '.' || c == '_' || c == '-' || c == '+' ||
                        c == '/';
        if (!ok) return false;
    }
    return true;
}

}  // namespace

std::vector<NetworkCard> parseLspciNetworkCards(const std::string& lspci) {
    std::vector<NetworkCard> cards;
    std::istringstream in(lspci);
    std::string line;
    bool inCard = false;

    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;

        if (line[0] != '\t' && line[0] != ' ') {
            inCard = false;
            // "0000:00:14.3 Network controller [0280]: Intel ... [8086:51f1] (rev 01)"
            const std::size_t space = line.find(' ');
            const std::size_t colon = line.find("]: ");
            if (space == std::string::npos || colon == std::string::npos ||
                colon < 5 || line[colon - 5] != '[') {
                continue;
            }
            const std::string classCode = line.substr(colon - 4, 4);
            if (classCode != "0200" && classCode != "0280") continue;

            NetworkCard card;
            card.address = line.substr(0, space);
            card.classCode = classCode;
            card.device = trim(splitIds(line.substr(colon + 3), card.ids));
            cards.push_back(card);
            inCard = true;
            continue;
        }

        if (!inCard) continue;
        NetworkCard& card = cards.back();
        const std::string field = trim(line);

        if (startsWith(field, "Subsystem:")) {
            std::string ignored;
            card.subsystem = trim(splitIds(field.substr(10), ignored));
        } else if (startsWith(field, "Kernel driver in use:")) {
            card.driverInUse = trim(field.substr(21));
        } else if (startsWith(field, "Kernel modules:")) {
            std::istringstream list(field.substr(15));
            std::string module;
            while (std::getline(list, module, ',')) {
                module = trim(module);
                if (!module.empty()) card.modules.push_back(module);
            }
        }
    }

    return cards;
}

CardLog readCardLog(const std::string& kernelLog, const std::string& address) {
    CardLog log;
    if (address.empty()) return log;

    const std::string tag = " " + address + ": ";
    std::string required;
    std::string direct;

    std::istringstream in(kernelLog);
    std::string line;
    while (std::getline(in, line)) {
        const std::size_t at = line.find(tag);
        if (at == std::string::npos) continue;
        const std::string message = trim(line.substr(at + tag.size()));

        if (startsWith(message, "Detected ") && log.detectedName.empty()) {
            log.detectedName = trim(message.substr(9));
            continue;
        }

        const std::string suffix = " is required";
        if (message.size() > suffix.size() &&
            message.compare(message.size() - suffix.size(), suffix.size(),
                            suffix) == 0 &&
            required.empty()) {
            const std::string name =
                message.substr(0, message.size() - suffix.size());
            if (plainFileName(name)) required = name;
            continue;
        }

        const std::string load = "Direct firmware load for ";
        if (startsWith(message, load) && direct.empty()) {
            const std::size_t end = message.find(" failed", load.size());
            if (end != std::string::npos) {
                const std::string name =
                    message.substr(load.size(), end - load.size());
                if (plainFileName(name)) direct = name;
            }
        }
    }

    log.missingFirmware = !required.empty() ? required : direct;
    return log;
}

std::string cardName(const NetworkCard& card, const CardLog& log) {
    std::string name;
    if (!log.detectedName.empty()) {
        name = log.detectedName;
    } else if (!card.subsystem.empty() &&
               card.subsystem.find("Device") == std::string::npos) {
        name = card.subsystem;
    } else {
        name = card.device;
    }

    for (const char* word : {"(R)", "(TM)", " Corporation", " Corp.",
                             ", Inc.", " Inc.", " Co., Ltd.", " Co.,Ltd."}) {
        const std::string w = word;
        std::size_t at;
        while ((at = name.find(w)) != std::string::npos) {
            name.erase(at, w.size());
        }
    }
    return trim(name);
}

std::string firmwareProviderCommand(const std::string& file) {
    if (!plainFileName(file)) return "";
    return "dnf repoquery --whatprovides '/usr/lib/firmware/*" + file + "*'";
}

}  // namespace nexus::system
