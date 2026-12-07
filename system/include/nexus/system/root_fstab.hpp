#pragma once

#include <string>
#include <vector>

namespace nexus::system {

// The / line in /etc/fstab on a composefs system (0.2.32, first F45
// install from the local ISO, 7 Dec: systemd-remount-fs.service
// failed with "mount: /: fsconfig() failed: overlay: No changes
// allowed in reconfigure").
//
// Since Fedora 42, / is a read-only composefs overlay on top of the
// real disk. systemd-remount-fs applies the / line's options to that
// overlay; options the kernel already mounted the disk with (root=,
// rootflags=) and ro/rw pass, anything else -- compress=zstd:1 on a
// btrfs install made on the Installation Destination screen -- is
// refused, the unit fails, and the option is never applied. Upstream
// (rhbz 2348934, 2332319) says to put the options in rootflags= on the
// kernel command line and take the / line out of fstab.
//
// The pure part: judging the line and writing the new fstab. Reading
// /proc/cmdline, changing the kernel arguments and writing /etc/fstab
// are the CLI's. The installer's %post (image/config-installer.toml)
// applies the same rules; tests/installer-root-fstab-check.sh checks
// the two lists below match it.

// Options that need nothing: they are either flags of the mount the
// overlay accepts on remount or instructions for mount and systemd, not
// the filesystem.
//     ro rw defaults x-* and, from 0.2.33, the atime flags, nodev/dev,
//     nosuid/suid, noexec/exec, nofail, auto/noauto, _netdev, user,
//     nouser, users, owner, group
bool rootOptionIsGeneric(const std::string& option);

// The btrfs options Nexus moves to rootflags=. Only these: a key the
// kernel does not know in rootflags= stops the machine from starting,
// so anything else is left for a person.
//     subvol= subvolid= compress compress= compress-force= ssd nossd
//     discard discard= autodefrag noautodefrag space_cache= commit=
bool rootOptionCanMove(const std::string& option);

enum class RootFstabVerdict {
    NoRootLine,      // no / line: nothing to do
    Fine,            // a / line with only generic options
    Move,            // options to move; newFstab and rootflags filled
    AlreadyThere,    // every option is already in rootflags=; only the
                     // fstab line goes (newFstab filled). The remount
                     // does not fail, so doctor does not report it
                     // (0.2.33); the installer still takes the line out.
    Leave            // something Nexus will not change; reason says what
};

struct RootFstabPlan {
    RootFstabVerdict verdict = RootFstabVerdict::NoRootLine;
    std::string line;                 // the / line as it is
    std::vector<std::string> moving;  // options added to rootflags=
    std::string rootflagsBefore;      // empty when there is none
    bool hadRootflags = false;
    std::string rootflags;            // the value after the change
    std::string newFstab;             // whole new file (Move, AlreadyThere)
    std::string reason;               // for Leave
};

// fstab: the file's text. kernelArgs: the kernel command line
// (/proc/cmdline, or a boot entry's options line). date: YYYY-MM-DD,
// for the note left where the line was.
RootFstabPlan planRootFstab(const std::string& fstab,
                            const std::string& kernelArgs,
                            const std::string& date);

}  // namespace nexus::system
