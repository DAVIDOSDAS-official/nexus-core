// Built from nexus 0.2.25's transaction_log.cpp (tests/legacy/README.md):
// prints what 0.2.25 reads from a log, one record per line.
#include <iostream>
#include <nexus/system/transaction_log.hpp>

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "usage: read_log_0_2_25 <log>\n";
        return 2;
    }
    using namespace nexus::system;
    const auto records = readTransactions(argv[1], TransactionSource::Machine);
    for (const auto& r : records) {
        std::cout << "when=" << r.when << " | request=" << r.request
                  << " | resolved=" << r.resolved << " | outcome=" << r.outcome
                  << " | exit=" << r.exitCode
                  << " | kind=" << (r.kind == TransactionKind::Remove ? "remove" : "install")
                  << " | succeeded=" << r.succeeded
                  << " | unfinished=" << r.unfinished << " | packages=";
        for (const auto& p : r.packages) std::cout << p << ",";
        std::cout << "\n";
    }
    std::cout << "unfinished=" << unfinishedTransactions(argv[1]).size() << "\n";
    return 0;
}
