# Nexus-CORE: where things stand

Only what is true now, for someone picking the project up cold. What changed,
why, and how it was checked is in [docs/HISTORY.md](docs/HISTORY.md): search
it, never read it whole.

**Version 0.2.46**, 1 January 2027 (newest change: patch 185). Keep this
file at 200 lines or fewer; the test `HandoffIsCurrentAndShort` checks that
and the version.

## What it is

- **`nexus`**, a C++20 tool that explains the system. It shows what a request
  would do and costs, checks the plan with the real package manager, and hands
  the work over. dnf, rpm-ostree and flatpak do the work. Nothing changes
  without `--apply`.
- **Nexus Shop**, a Qt 6 window on the same code.
- **Nexus-CORE**, a Fedora 45 bootc image around them: signed images, updates
  that can be undone from the boot menu, add-ons chosen at first boot.

Commands: `nexus help` names every one (a test checks it). Reasons behind the
design: `docs/specifications/00-decisions.md`.

## Editions and releases

| Edition | Desktop | Image that machines follow |
|---|---|---|
| KDE | KDE Plasma | `ghcr.io/davidosdas-official/nexus-core:kde` |
| Minimal | LXQt on labwc, login screen on Miriway | `ghcr.io/davidosdas-official/nexus-core:minimal` |

Server and tiling editions are parked. Showcase is a live wallpaper in the KDE
edition so far, not an edition ([docs/SHOWCASE.md](docs/SHOWCASE.md)).

| Release | Date | Nexus | Tag |
|---|---|---|---|
| **Preview 5** (latest) | 18 Dec 2026 | 0.2.34, Fedora 45 | `preview5` |
| Preview 4 | 5 Dec 2026 | 0.2.25, Fedora 44 | `v0.2.25` |
| Preview 3 | 18 Oct 2026 | KDE 0.1.50, minimal 0.1.49 | `preview3` |
| Previews 1 and 2 | 27 Sept, 8 Oct 2026 | 0.1.16 to 0.1.34 | none |

- ISOs are on archive.org: `nexus-core-preview5`, `nexus-core-minimal-preview5`.
- **The published images are 0.2.45** in both editions (31 Dec 2026); 0.2.46
  is in the code only. GitHub builds them weekly and by hand
  (`weekly-image.yml`). Signing waits for the maintainer's approval, and that
  stays so (decided 30 Dec 2026).
- Updates are checked daily and installed only when asked. The old system
  stays in the boot menu, and a desktop that does not start goes back by
  itself (`image/boot-check/`).

## Tested on real hardware

- **Asus** (Celeron N4020, 4 GB, Secure Boot on): installs, disk encryption,
  updates, rollback, the boot check, add-ons, dual boot with Linux Mint 22.3,
  and with Pop!_OS 24.04 (Secure Boot off), servers, development, the Kali
  toolbox, VPN check. Fedora 45: fresh encrypted btrfs install from the
  0.2.32 ISO, 7 Dec. On 0.2.44: battery level, Showcase smooth on Full and
  paused on battery.
- **Acer** (Core i7-1355U, Iris Xe): KDE edition. On 0.2.44: Showcase power
  use per level, pause on battery.
- **VM only:** `/var` labels on a real start with SELinux enforcing (0.2.45);
  the mouse reaching Showcase in Plasma.

## Still open

Checked against the code of 0.2.45 on 31 December 2026, and the solver's
part against 0.2.46. Security findings are
not repeated here: see [the ledger, section 1](docs/SECURITY-LEDGER.md).

**Faults**
- `nexus server` takes a firewall that is still starting for "off": `cli/src/server.cpp:76`.
- `nexus setup X --apply`, run twice on an add-on already there, writes two
  identical `[recorded]` rows: `cli/src/setup.cpp`.
- `nexus history` leaves a rollback at `[staged]` after the restart into it:
  `cli/src/history.cpp`.
- `nexus history` prints an app's whole permission list on one line: `cli/src/history.cpp`.
- A server backup killed outright leaves the server stopped and the record at
  "started": `cli/src/server.cpp`.
- pacman versions: an unnamed epoch matches any, probably wrongly; not
  measured: `system/src/pacman_source.cpp:48`.
- The installer shows Anaconda's "unknown error" when Nexus stops it over a
  shared EFI partition; the reason is only in its log: `image/config-installer.toml`.
- A package that provides a name without a version counts with its own
  version. rpm accepts any version there, dpkg none: `core/src/conflict_detector.cpp`.
- With several real obstacles, "blocked on" names only one: `core/src/solver.cpp`.
- `rhgb quiet` is twice on the kernel command line; harmless, cause unknown
  (seen 7 Dec; not sure it is still so): `image/Containerfile`.
- `nexus-boot-menu.service` fails in a VM whose disk has no separate /boot;
  not sure it can happen on an installed machine: `image/boot-menu/`.
- The pinned skopeo image is gone from quay.io (404 on 31 Dec); only the
  `PULL=yes` fallback uses it: `image/build-installer.sh:34`.
- Publishing by hand without `STAGE=1` moves the tag without waiting for
  every layer, as `promote.sh` does: `image/publish.sh`.
- The package check still asks for `nikto`, which Fedora 45 does not have:
  `image/verify-packages.sh:42`.
- `NoApplyChangesNothing` watches all of /etc, so another program installing
  at that moment fails it: `tests/no-apply-changes-nothing.sh`.
- Leftovers of a `podman build` typed by hand are not cleaned up: `image/build.sh`.
- Reading every Fedora package takes about 0.9 GB of memory (measured
  31 Dec); tight on a 4 GB machine: `system/src/rpm_repo.cpp`.

**Not done on purpose, or not covered**
- The ISO still calls itself "Fedora-S-dvd" inside; renaming risks an
  installer that cannot find itself: `image/build-installer.sh`.
- "Encrypt my data" ticked by default is for the graphical installer only:
  `image/installer/encrypt-by-default.py`.
- The qcow2 build has the login nexus/nexus. Never publish one: `image/config.toml`.
- Showcase's script for 23 situations is not in the repository: `gui/scene/`.

**Test needed on a laptop** (code is in place)
- After updating to 0.2.45: all three power profiles, a paired Bluetooth
  device reconnecting, the eye following the mouse, and `nexus specs` right
  after login not saying the firewall is off: `image/Containerfile`, `gui/scene/`, `cli/src/specs.cpp`.
- An update with the network off for a minute: `cli/src/update.cpp`.
- The battery in the panel of a new account; the Donation Request switch:
  `image/plasma/`, `image/background-services/`.
- An HP scanner, a printer, Kamoso, KDE Connect, notification sounds:
  `components/profiles/kde.profile`.
- The codecs add-on: an H.264 and an H.265 video in Haruna and Firefox:
  `components/profiles/codecs.profile`.
- Showcase with two screens and on the lock screen; its power against the
  ordinary picture, which the limits count from: `docs/SHOWCASE.md`.
- `sudo nexus doctor --apply` on a btrfs machine installed before 0.2.32,
  then a restart: `cli/src/doctor.cpp`.
- The clock after sleep: `image/clock/nexus-clock-resume`.
- `nexus doctor` naming missing network firmware: `cli/src/doctor.cpp`.
- The gaming add-on's Heroic, Lutris and ProtonUp-Qt opening (not sure:
  only the installs are on record): `components/profiles/gaming.profile`.
- The minimal edition on Fedora 45 on a real machine, and its memory after
  login (621 MB in October; not sure today): `components/profiles/minimal.profile`.

**Test needed in a VM**
- The installer's offer to shrink a full Linux disk (the question itself has
  never been seen): `image/config-installer.toml`.
- The installer with two disks: encryption ticked, unticked, Custom, Reclaim
  space (not sure: no result on record): `image/installer/`.

**Test needed at a real image build on the maintainer's machine**
- Clean-up after Ctrl+C and old nameless images removed: `image/build.sh`.

## Next

Nothing here is started. The full notes are in docs/HISTORY.md.
1. First-boot welcome: first check what KDE's Plasma Welcome allows.
2. `nexus setup tiling`, opt-in, after checking Plasma's own tiling.
3. Smaller updates: split the image by package ("rechunk"); about 2 GB today.
4. Full codecs through rpm-ostree overrides, shown and undoable.
5. `nexus privacy` and a post-quantum check, as read-only reports first; then
   disk unlock with TPM2 or a FIDO2 key; then reproducible images.
6. `nexus gamecheck --tighten`; `nexus server publish` through a tunnel.
7. Shop: KDE look, picks per add-on. Showcase: the desktop around the
   wallpaper.
8. Later: sharing with phones, calls, media app, accounts for a family, the
   pet, NVIDIA (needs such a machine), Bleedroot. See [docs/ROADMAP.md](docs/ROADMAP.md).

Fedora 45 support ends on 8 December 2027; someone has to move Nexus on before then.

## Lessons

- Test on the real thing. Stand-in tests passed for every bug the laptops and
  the VM found.
- Most bugs had one shape: something reported success about its own narrow
  view while the wider claim was false.
- Ask the registry by digest: `rpm-ostree --check` does not see new images.
- A new image can miss layers on ghcr.io for about 15 minutes.
- The Containerfile has stages that start alike (server and desktop): check
  which one an edit lands in.
- A folder that only the image creates in `/var` can get a wrong SELinux
  label; `image/check-var-labels.sh` looks for it.
- Never let another system and Nexus share an EFI partition.
- In Anaconda, Done on Installation Destination re-plans the disk.
- The Asus ignores BootNext; GRUB's next_entry works.
- A clock in the past makes rpm skip packages signed "after" it.
- LXQt takes its compositor from the first `session.conf` with one; labwc
  takes keyboards from `~/.config/lxqt/labwc/environment`.
- `podman untag` without a name removes every name; the next prune deletes it.
- Write an ISO to the whole stick (`/dev/sdX`), never to a partition.
- Paste `sudo` commands one at a time. Scripts of the website go in `.js`
  files. Reddit removes netlify.app links.

## Rules

- [CLAUDE.md](CLAUDE.md) has the working rules: never push, never fake a
  result, nothing without `--apply`.
- The signing key is never shown, pasted or committed; GitHub holds it as a
  secret of the `release` environment.
- No personal e-mail, name, place or time zone in anything public.
- Linux next to Linux only; no claims about Windows.
- A change adds its entry to docs/HISTORY.md and corrects this file in the
  same commit.
