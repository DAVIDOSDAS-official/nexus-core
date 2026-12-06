// Writes a history log with this version's code: every kind of record
// 0.2.26 writes, the new Add-on lines included (tests/legacy/README.md).
#include <iostream>
#include <nexus/system/add_on_record.hpp>
#include <nexus/system/transaction_log.hpp>

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "usage: write_log_current <log>\n";
        return 2;
    }
    using namespace nexus::system;
    const std::string log = argv[1];

    TransactionRecord install;
    install.when = "2026-12-01T10:00:00Z";
    install.request = "htop";
    install.resolved = "htop";
    install.packages = {"htop"};
    install.outcome = "applied";
    install.succeeded = true;

    TransactionRecord setup;
    setup.when = "2026-12-02T10:00:00Z";
    setup.request = "setup: ffmpeg-free gcc make";
    setup.resolved = "ffmpeg-free gcc make";
    setup.packages = {"ffmpeg-free", "gcc", "make"};
    setup.outcome = "staged (rpm-ostree's confirmed list; not compared with "
                    "the machine until it starts the new deployment)";
    setup.exitCode = 0;
    setup.addOns = {{"codecs", {"ffmpeg-free"}}, {"development", {"gcc", "make"}}};

    TransactionRecord started;   // begun, never finished: interrupted
    started.when = "2026-12-03T10:00:00Z";
    started.request = "setup: nmap";
    started.resolved = "nmap";
    started.packages = {"nmap"};
    started.addOns = {{"cybersecurity", {"nmap"}}};

    bool ok = recordTransaction(log, install);
    ok = recordTransaction(log, setup) && ok;
    ok = recordTransaction(log, addOnsOnlyRecord({{"codecs", {"ffmpeg-free"}}},
                                                 "2026-12-04T10:00:00Z")) && ok;
    ok = !beginTransaction(log, started).empty() && ok;
    return ok ? 0 : 1;
}
