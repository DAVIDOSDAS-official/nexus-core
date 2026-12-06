# Old code, kept to test that newer files still read in it

`0.2.25/` is nexus 0.2.25's history-log reader and writer, byte for byte
from commit 6dba76f (`git show 6dba76f:system/src/transaction_log.cpp`
and `...:system/include/nexus/system/transaction_log.hpp`):

    3d1aed64afa1ff58a8c866f835c8b8a8b5e803c736b0d02bad57aa21c720837a  0.2.25/transaction_log.cpp
    b78ca662fb535c9c02bdf6081433b677299a8fe652c9ccfba9a43b8ee3f3b1bd  0.2.25/include/nexus/system/transaction_log.hpp

It is built with today's system/src/control_file.cpp, which has not
changed since 0.2.25 (`git diff 6dba76f -- system/src/control_file.cpp
system/include/nexus/system/control_file.hpp` is empty on 6 Dec 2026).

Why (0.2.26): 0.2.26 adds `Add-ons:` and `Add-on-Packages:` lines to
setup's record in /var/lib/nexus/transactions.log. /var is shared by
every system version, so after `nexus rollback` to 0.2.25 that nexus
reads a log 0.2.26 wrote. ctest `LogReadByNexus0225` checks it reads
every record the same as one without those lines. Do not edit these
files; if control_file.cpp changes, say so here.
