# Nexus-CORE: history

Each entry was true on the day it was written. For today's state read HANDOFF.md.

New entries go at the top of "Changes", newest first. Search this file when
you need it (`grep -n "Patch 123" docs/HISTORY.md`); never read it whole.
Moved here word for word on 31 December 2026 (patch 185), except for names,
a time zone and a key folder, which were replaced by neutral words.

## Changes

**Patch 185 (0.2.46, no version change, branch handoff-cleanup): HANDOFF.md says only what is true now.** By Claude, 31 Dec. Committed locally, not pushed. From main dfa8b06; main c8be2a8 (patch 184) merged in on 1 Jan 2027. Notes, comments and one message; no behaviour changes.
- **Why:** HANDOFF.md was 4339 lines, with old "not done yet" notes beside
  finished work. An outside reviewer reported a page of problems that were
  fixed long ago.
- **Now:** HANDOFF.md is today's state, at most 200 lines. Everything it held
  is in this file, and so are docs/HANDOFF.md and nexus-status.md, which are
  gone. The patches were not in order; here they are newest first.
- **Tests:** `HandoffIsCurrentAndShort` (version and length) and
  `HandoffCheckSelfTest`, which breaks the files and expects a failure.
- **Ledger:** item 12 (Fedora 45) closed; item 6 names Fedora 45.
- **Notes closed as already done**, each checked in the code:

| Old note | Proof |
|---|---|
| Not published, repository not public, website not hosted | images 0.2.45 on ghcr.io; `.github/workflows/weekly-image.yml`; releases `preview3` to `preview5` |
| Move to Fedora 45 is a proposal; never on a booted machine | `image/Containerfile:32`; Asus install 7 Dec (patch 167) |
| Installer ISO workflow never run; weekly build with the new checks not run | runs on 1 and 16 Dec; weekly run 53054871529 on dfa8b06, 31 Dec |
| `showcase.profile` has a requirement that cannot be met | `image/generated/showcase.rpm.list`: 21 packages, 0 unresolved |
| The rpm reader needs over 2.4 GB | measured 31 Dec: 78109 packages, peak 0.9 GB |
| Nexus must ask who you are; no fixed login in the installer | `image/config-installer.toml:26` |
| Installer sets `us-acentos` | `image/config-installer.toml:100` |
| `nexus specs` to build | `cli/src/specs.cpp:342` |
| `nexus vpn check` to build | `cli/src/vpn.cpp:13` |
| Development add-on and `nexus dev help` to build | `components/profiles/development.profile`, `cli/src/dev.cpp:34` |
| Kali toolbox in sizes; its own home folder | `cli/src/cyber.cpp:18` and `:68` (`--isolated`) |
| `nexus server`, Cockpit, hosting to build | `cli/src/server.cpp:488`, `:508`, `:671` |
| `nexus security` and harden to build | `cli/src/security.cpp:33` |
| List of what starts by itself | `cli/src/security.cpp:418` |
| `nexus rollback` and `rebase`; go back by itself (greenboot) | `cli/src/rollback.cpp`; `image/boot-check/nexus-boot-check` |
| A graphical app | `gui/shop/` |
| Dual boot as a real option; USB disks left out | `cli/src/dualboot.cpp:479` |
| Installer puts Nexus first in the boot list | `image/config-installer.toml:741`; Asus 16 Oct |
| Flatpak permissions shown, and asked about when they grow | `cli/src/app.cpp:24`; patch 137 |
| Programs started without a shell | `system/src/process.cpp:290`; the rest is ledger item 4 |
| Servers run as root on the host | `system/src/server.cpp:127`; the rest is ledger item 7 |
| Firewall rules lost by a reload | `system/src/security_audit.cpp:557` |
| Builder image and GitHub actions not pinned | `image/build-installer.sh:33`; `uses:` lines by full commit |
| History mixes the person's log with root's | `cli/src/history.cpp`, "(your own log)" |
| "Encrypt my data" starts unticked | `image/installer/encrypt-by-default.py`; test `tests/installer-encrypt-default-check.sh` |
| The `/` line on btrfs | `cli/src/doctor.cpp:1053`; Asus 7 Dec (F45-6) |
| KDE Connect open for everyone in the firewall | `image/Containerfile:1128` stops the build if it is |
| Clock wrong after sleep has no fix | `image/clock/nexus-clock-resume` (still to be tried) |
| Brightness keys: image not built | `image/Containerfile:1195`; works on the Asus 10 Oct |
| Battery not shown in KDE | `components/profiles/kde.profile:63` (upower); seen on the Asus |
| `sudo dnf install` should point to `nexus install` | `image/dnf-hint/nexus-dnf-hint.sh:26` |
| Setup does not say which repository list is missing | test `tests/setup-missing-lists-check.sh` |
| Black screen: `libglvnd-gles` missing | `image/Containerfile:678` |
| Sanitizer and strace jobs not run on GitHub | `.github/workflows/tests.yml`; green on dfa8b06 |
| Minecraft server and website not tried | Asus 1 Nov, in this file; a join from a second Minecraft is not on record |
| Pop!_OS next to Nexus not tried | Asus 28 Oct, in this file |
| Empty SELinux module `extra_varrun` | `image/first-boot/nexus-first-boot:372` |
| No branch protection on main | GitHub's rule "protect main", seen 30 Dec |

**Patch 184 (0.2.46, branch solver-fixes): choices are obeyed or refused.** By Claude, 31 Dec. Committed locally, not pushed. From main dfa8b06, after an outside review. Each fix has a test that failed on the old code first.
- **Required by name:** requiring `kitty` now finds `kitty:amd64`, as a
  preference has since 0.2.20 (`core/src/solver.cpp`).
- **Through an alias:** `nexus solve terminal-emulator --require kitty`
  was ignored without a word, and so was `--prefer`, because the packages
  come in on their own names. `nexus image`, `setup` and `profile check`
  had the same hole for a profile's `Requires-Exactly`. Fixed once, in the
  solver. A required package that is not there is refused by name. No
  profile we ship uses `Requires-Exactly`.
- **base:** `nexus image` looked for the letters "base" in the name, so a
  profile called "database" got no base. Names are compared whole now.
- **"Blocked on":** reproduced in three ways. The first failure was kept
  also when the search had got past it, so it could name a package that
  would not have helped. Now it is the failure with the fewest choices
  behind it, and of those the first. With several real obstacles it still
  names one of them.
- **"Use ... instead"** no longer offers base; unused `requirementOwner`
  removed (`core/src/composition.cpp`).
- **Not changed:** a Provides without a version still counts as the
  package's own version (`core/src/conflict_detector.cpp`). Checked with
  the real tools: rpm lets it satisfy any version, dpkg never does. They
  can be split, but only after the readers give a package's own name its
  version; otherwise every versioned Debian dependency breaks.
- **Image lists:** minimal, kde and showcase made with the old and the new
  program in one Fedora 45 container: identical, and the same as the
  committed files.

**Patch 183 (0.2.45, branch var-label-lines): labels for Bluetooth's and upower's folders.** By Claude, 31 Dec. Committed locally, not pushed. From main c92d4db.
- **Why:** weekly build 141 stopped at "Check the labels in /var", on
  `/var/lib/bluetooth` (kde) and `/var/lib/upower` (both). Patch 182's
  check had only been tried on a 0.2.34 image, from before either package.
- **Fix:** `nexus-bluetooth.conf` and `nexus-upower.conf` in tmpfiles.d,
  each only where its package is installed. Owner and mode are the
  packages' own: root, 0700 and 0755. Nothing was added to KNOWN.
- **Was there a real fault?** Not for a missing folder: without our lines
  systemd made both with the right label. But a folder with a wrong label
  stayed wrong after a restart without our lines; with them it is mended.
- **Tried on a real start** (VM without root, published kde-0.2.44,
  SELinux enforcing; same bluez, upower, tuned and policy versions as
  build 141): wrong labels on both folders and on files inside, updated to
  0.2.44 plus these lines, one restart. Labels right; content, owner, mode
  and date unchanged; another user cannot open the Bluetooth folder.
- **Label check:** passes on 0.2.44 plus the lines, kde and minimal; fails
  on both without them, as build 141 did.
- **Tests:** `EverydayTools` (42 planted removals, was 38).
- **Test needed:** the weekly build on GitHub; a laptop with a real paired
  device (the VM has no Bluetooth adapter; the pairing was a made-up file).

**Patch 182 (0.2.45, branch laptop-fixes): four faults from the Asus and the Acer.** By Claude, 31 Dec. Committed locally, not pushed. From main after #18.
- **Power profiles.** Cause as reported: tuned-ppd may not write its log.
  Why: an update brings nothing into /var, so tuned made `/var/log/tuned`
  itself and it got the label of `/var/log`. A machine installed fresh
  from the image is fine, so not "every install" but every machine that
  got tuned by updating. Fix: a line in tmpfiles.d makes and labels the
  folder at every boot, before tuned starts.
- **tuned stays (the maintainer's choice, 31 Dec).** Replacing it with
  power-profiles-daemon was tried on the same machine and moved over by
  updating alone. But on a processor without HWP and EPB it offers no
  Performance, and its other two positions change nothing (seen in the
  VM; most likely the Asus too, reported for the Celeron N4000).
- **Check that would have caught it:** `image/check-var-labels.sh`, in the
  weekly build before anything is staged. It fails on the old image and
  passes on the fixed one. It compares labels; it is not a boot.
- **Updates right after a release.** `image/promote.sh` runs
  `image/check-blobs.py` before it moves a tag: the first byte of every
  part with a real GET, 5 clean rounds in a row, 60 s apart, at most 25
  minutes; then it fails and no tag has moved. A release takes at least 4
  minutes longer. The retry in `nexus update` stays. Not covered:
  `image/publish.sh` by hand without STAGE, which moves the tag at once.
- **False "Firewall off".** The guess is right: firewalld counts as
  active the moment it is launched, and `firewall-cmd --state` says "not
  running" until it answers. `readFirewallState()` in `system/` now gives
  on, off, starting or unknown to `nexus specs` and `nexus security`.
  Not changed: `nexus server` still takes "starting" for "off".
- **The eye.** The cause is right (the icon layer takes the hover), but a
  HoverHandler on the window's contentItem, or on the wallpaper's parent,
  hears nothing either (tried). `PointerWatch` looks at the window's own
  mouse events and passes every one on.
- **Settings:** the entry reads "Ultra (uses more power; the fan may speed
  up)". The Acer's figures are in `docs/SHOWCASE.md`.
- **Tried on a real start** in a VM without root (bootc install of a local
  0.2.34 image plus tuned-ppd, SELinux enforcing): the fault; the mended
  label after one restart, both with the folder wrong and with it gone,
  and KDE's own power service switching to each of the three; the mouse,
  clicks, dragging, menus and the Ultra text in Plasma 6.8.4 (animation
  unpaused for the test, the VM reports no battery state); `nexus specs`
  and `nexus security` with firewalld on, off, masked and held still while
  starting. The brief false "off" itself was not reproduced by racing.
- **Tests:** `FirewallState` (7), `ReleaseWaitsForEveryPart` (pretend
  registry, 7 cases), `EverydayTools` (38 planted removals, was 36),
  `SceneEngine` (10 planted faults, was 7).
- **Unchecked:** the full image build, the weekly workflow on GitHub, the
  slider itself in KDE's battery window, and both laptops.
- **Noticed, not changed:** in the VM `nexus-boot-menu.service` fails ("/boot:
  mount point is busy"); that disk has no separate /boot, so it may not
  concern the laptops.

**Patch 181 (0.2.43, branch kde-laptop-parts): power profiles, Bluetooth and six more parts KDE only recommends; Power & Battery always in new panels.** By Claude, 30 Dec. Committed locally, not pushed. From main after #16; patches 175, 176 and 179 are on other branches.
- **Found** on the Asus: KDE said power profiles are not available. The
  image installs no recommended packages, and powerdevil only recommends
  the service behind the slider. The fourth gap of this kind.
- **Power profiles: tuned-ppd**, Fedora's default. Measured in a container:
  tuned-ppd 3 MiB on disk (8 packages), about 52 MB memory;
  power-profiles-daemon 0.2 MiB, about 2 MB. Both offer KDE the same three
  profiles. The memory is the only thing against tuned-ppd, not a strong
  reason to leave Fedora's default.
- **Also added**, each for something that visibly did not work: bluedevil
  with bluez (there was no Bluetooth at all), kf6-sonnet-hunspell (spell
  checking), qt6-qtimageformats (WebP, TIFF), ffmpegthumbs (video
  previews), libcanberra-backend-pulse (notification sounds),
  libsane-hpaio (HP scanners), unar (RAR in Ark). 23 packages, 26 MiB.
  bluetooth.service is on, as in Fedora; it was not in the image before.
- **Everything else KDE recommends** and we do not ship, with size and what
  is missing without it: `docs/KDE-RECOMMENDED.md`.
- **Panel:** `image/plasma/battery-in-panel.sh` changes one line of
  Plasma's default panel at image build. With a battery, the tray of a
  *new* panel has Power & Battery under "always shown". Plasma runs that
  script only for an account without a panel. The build stops if Plasma
  changes the line.
- **Tried with real Plasma 6.8.4 in a container:** a new account with a
  battery has the setting; one without a battery does not (the script was
  pointed at an empty path, the container sees this machine's battery); an
  account that already had its panel kept the file byte for byte. KDE's
  power service listed three profiles and switched to each, tuned followed.
  polkit ran without its sandbox and with a rule that allows the test user,
  because a container has no real login. Ark opened a RAR file with unar
  and not without it.
- **Tests:** `BatteryInPanel` (new); `EverydayTools` checks the eight parts
  and the panel step, 36 planted removals (was 32). The KDE list was
  generated again in a container: eight new lines, nothing else changed.
- **Merged into live-wallpaper (0.2.44):** all tests and the wallpaper
  checks (theme tests, `SceneEngine`, its self-test) passed. The merged
  engine was built on Fedora 45 and picked in a Plasma session in a
  container, beside the new battery setting: on mains it moved (91% of the
  points changed between two pictures), with UPower stopped it stood still
  (0%). The 23 situations of patch 176 were not run again; their script is
  not in the repository.
- **Test needed** on the Asus with a real image: the slider, Bluetooth with
  a real device, an HP scanner, notification sounds, and the battery in the
  panel of a new account. No full image was built.

**Patch 180 (0.2.42, branch update-download-retry): `nexus update --apply` tries a broken-off download again.** By Claude, 30 Dec. Committed locally, not pushed. From main; 0.2.38 to 0.2.41 and patches 175 to 179 are on other branches.
- **Found** on the Asus: the update stopped at layer 52 of 132 with
  "failed to invoke method GetBlob: fetching blob: blob unknown". The
  registry had every blob minutes later.
- **Fix.** Such a download error is tried 3 times in all, after 30 and
  then 120 seconds, and Nexus says so ("GitHub didn't answer, trying
  again in 30 seconds, 2 of 3"). If all fail: nothing in the system
  itself changed, it is usually temporary, what to run later, and the
  original error below. The history says the download broke off.
- **Never tried again:** anything that mentions a signature, the policy,
  a certificate, a refused login, a checksum, disk space or being
  cancelled, also beside a network error; and any error not recognised.
  A failed download of an added Fedora package is not tried again either.
- **Are downloaded layers kept? Yes.** Tried with bootc 1.17.1 in a
  container, against a local registry that lost one blob of 65: 23 layers
  stayed stored, a second try asked for none of them, and the last one
  fetched the other 42. rpm-ostree's source uses the same library and
  stores each layer the same way. Nexus still counts them on the machine
  (`ostree refs`) and says "kept" only when there are more than before.
  Another system change that completes first removes them.
- **Changed on the way:** rpm-ostree's errors now appear when it ends, not
  while it runs, because Nexus reads them. Its progress is live as before.
- **Tests.** `UpdateRetryTest` (4), and 8 new cases in `UpdateTrust`.
- **Verified.** ctest 942: 937 passed, 5 skipped, 0 failed;
  `UpdateTrust` as root in a throwaway Fedora 45 container: all 24 cases
  passed, with stand-ins for rpm-ostree and the registry; shell-quoting
  check 0.
- **Test needed** on the Nexus laptop, with the real rpm-ostree: start
  `sudo nexus update --apply` when an update is waiting, and turn the
  network off for a minute during the download. It should say it tries
  again, carry on, and say "chunk layers already present".

**Patch 178 (0.2.41, branch build-container-cleanup): image/build.sh removes its own unfinished build containers.** By Claude, 30 Dec. Committed locally, not pushed.
- **Found (the maintainer).** 136 leftover build containers ("Storage" in
  `podman ps -a --external`) from interrupted builds kept about 50 GB of
  old images alive, so the prune after each build (patch 173) could not
  remove them.
- **Cause.** podman removes these containers after a build that finished
  or failed, but not after Ctrl+C or a kill (tried with podman 5.7).
- **Fix.** Every build by the script gets a mark: a made-up host name
  (`--add-host nexus-build-<pid>-<time>.invalid:127.0.0.1`), which podman
  writes in the description of each container of that build. When the
  script ends, fails or is stopped (Ctrl+C, TERM, closed terminal) it
  removes the containers with such a mark, one by one by id. It also
  does so at the start, for a build that was killed. A build still
  running elsewhere is left alone (its mark is on a running command
  line), and so is every container without the mark. The mark is not in
  the image and the layer cache still works.
- **Space.** Below 25 GB free where podman keeps images it warns and
  builds on.
- **Test (+1).** `ImageBuildRemovesOnlyItsOwnLeftovers`: a failed build,
  Ctrl+C, TERM, leftovers of a killed build, another build still
  running, other people's containers kept, the warning at 25 GB.
- **Verified.** ctest 939: 934 passed, 5 skipped (the same five), 0
  failed (ctest-0.2.41-20261230-1115.log); shell-quoting check 0. The
  first full run had one failure, SpecsLogo, because the build folder
  was outside the source tree; inside it, it passes. With real podman, a
  tiny Containerfile and a storage of its own: Ctrl+C left 0 of the
  build's 4 containers and both of another build's.
- **Limits.** Only image/build.sh: a `podman build ...` typed by hand
  (image/README.md) has no mark, so its leftovers stay. Leftovers from
  before this patch have no mark either.
- **Not run.** A real image build with it: **Test needed** at the next
  local build.

**Patch 177 (0.2.40, branch donation-notice-off): KDE's yearly donation notification is off by default.** By Claude, 30 Dec. Committed locally, not pushed.
- **Why.** People think Nexus is asking them for money.
- **Fix.** `/etc/xdg/kded5rc` turns off the background service
  `donationmessage`. The build stops if kded6 no longer reads that file.
- **Passed**, on the local Fedora 45 KDE image in a container (kf6-kded
  6.32.0, Plasma 6.8.4): with kded5rc the service is not loaded and the
  other 23 are; the same lines in `kded6rc` change nothing, so the report
  from another distro is right. Turned on again through kded6's own
  switch, it is saved in `~/.config/kded5rc` and stays on after a restart
  of the service. The Background Services page uses the same file (read
  from the program, not clicked).
- `EverydayTools` checks it; its self-test plants four more faults (32).
- **Not run:** the full image build (disk 99% full). **Test needed:** the
  switch in System Settings (it is called "Donation Request") on a Nexus
  machine.

**Patch 176 (0.2.39, branch live-wallpaper): four levels, and themes must name author and licence.** By Claude, 30 Dec. Committed locally, not pushed.
- **Levels.** Full draws 30 pictures a second instead of 60. The old Full is
  a fourth level, Ultra; the settings page says it uses more power. Never
  suggest Ultra on graphics built into the processor. Balanced is unchanged
  and the default.
- **Licence.** Showcase's pictures and interface parts are CC BY-SA 4.0, by
  DAVIDOSDAS (`image/themes/showcase/LICENSE.txt`). `author` and `licence`
  are required in theme.json; the settings page shows them. The Nexus mark
  in the pictures stays under TRADEMARKS.md.
- **Passed:** the theme tests (one new), `SceneEngine` (three new planted
  faults), 23 situations and the settings page in a KDE session in a
  container.
- **Measured in a test window on the Acer, not in KDE** (5 clean runs):
  Full takes 12% CPU and about 36% GPU, over its limits (6% and 25%), and
  about 2 W less than Ultra. Whether it meets its 2.5 W limit is not
  settled: 1.4 W above the average ordinary picture, 2.9 W above the
  quietest. 13 of 32 runs were left out; the rule and their numbers are in
  docs/SHOWCASE.md. **Test needed:** the same in KDE on a Nexus laptop.

**Patch 175 (0.2.38, branch live-wallpaper): the live wallpaper, as an engine that reads a theme folder.** By Claude, 30 Dec. Committed locally, not pushed. The branch starts from kde-upower and has showcase-plan merged in.
- **What.** `gui/scene/` (Qt library `org.nexus.scene`, one shader, a Plasma
  wallpaper) and `system/scene_theme` (reads and checks a theme).
  `image/themes/showcase` is the first theme; `image/themes/default` names
  the fallback. Themes are data only. Format: docs/SHOWCASE.md, "The theme
  folder". It is one more choice in KDE's wallpaper settings and does
  nothing until picked.
- **It stays still** on battery, when the battery is unknown, when locked,
  behind a maximised or full-screen window, and with animations off.
- **Passed:** 18 theme tests, `SceneEngine` and its self-test, two fuzz
  targets (830,050 and 3,331,941 runs), the hardening check on the library,
  and 22 situations in a KDE session in a container (stand-in battery and
  screen locker). The image's install step was tried on the local KDE image,
  with and without Plasma.
- **Measured in a test window on the Acer, not in KDE:** Still costs
  nothing. Balanced and Full are over the plan's proposed limits (table in
  docs/SHOWCASE.md). Power above an ordinary picture: Balanced about
  0.4 W (limit 1 W, met), Full about 3.9 W (limit 2.5 W, over).
- **Found on the way:** a failed `RUN --mount=type=bind` made podman empty
  the mounted folders (in a scratch copy). The image step uses COPY.
- **Not run:** the full image build and the VM. **Needs real hardware
  (test needed):** a Nexus laptop, a real battery, two screens, the real
  lock screen, and the wallpaper following the mouse.

**Patch 174 (0.2.37, branch kde-upower): the KDE edition gets `upower`, the service KDE reads the battery through.** By Claude, 30 Dec. Committed locally, not pushed.
- **Found** while planning Showcase. The local KDE image (0.2.34) has
  `powerdevil` and no `upower`; KDE's Solid library asks
  org.freedesktop.UPower for the battery. So a KDE laptop probably shows
  no battery level and gets no low-battery action. That is read from the
  packages; nobody has looked at a laptop yet. The minimal edition has
  had `upower` since 27 September.
- **Fix.** `kde.profile` requires `battery-status` (the capability the
  minimal edition already uses), and the generated KDE list has `upower`.
  Two packages, `upower` and `upower-libs`, 502 KiB installed.
- **Tests.** `EverydayTools` checks the profile, the alias and the
  generated list; its self-test plants three more removals (28 in all).
- **Verified.** `nexus image base,kde --with-available` in a throwaway
  container gives the committed list line for line. `upower` 1.91.6
  installs into a container of the KDE image, brings only `upower-libs`,
  and its service is enabled. ctest 938: 933 passed, 5 skipped (the same
  five), 0 failed; shell-quoting check 0.
- **Not run.** A real image build. The service itself: Blocked by
  environment (no system bus in the container).
- **Test needed** on a KDE laptop. Before the update, look whether the
  panel shows a battery level. After it, `upower -d` should list the
  battery, and the panel should show the level and notice the charger
  being unplugged.

**Patch 173 (0.2.36, branch doctor-local-origin): the build scripts remove old nameless images after each build.** By Claude, 17 Dec. Committed locally, not pushed.
- **Found (the maintainer, 17 Dec).** Old local builds had filled the disk,
  about 40 GB. Each rebuild moves the tags (`localhost/nexus-os:<stage>`,
  the ISO's copy in root's storage) to the new images; podman keeps the
  old ones without a name until they are pruned.
- **Fix.** `image/build.sh` runs `podman image prune -f` after the last
  stage is built and tagged. Only after a build that finished: after a
  failed one the leftovers are the cache that makes the next try quicker,
  and the next finished build clears them. `image/build-installer.sh`
  runs `podman image prune -f` and `sudo podman image prune -f` (root's
  storage, where the ISO builder reads the image) in its exit handler, so
  on every run, also a failed or stopped one, and also with CLEAN=no.
  `image prune` without `-a` removes only images that have no name and
  no container using them: every tagged image stays, the one just built
  included. In root's storage that also covers nameless images that are
  not Nexus's (there is no way to tell them apart, and nothing can use an
  image with no name). A prune that fails prints the command to run by
  hand and does not change the build's result. CI (weekly-image.yml)
  is not changed: its runners are thrown away after each run.
- **Tests.** New `ImageBuildPrunesOldBuilds`
  (tests/image-build-prune-check.sh): build.sh with a stand-in podman
  prunes once, after the last stage and the tag; a failed stage prunes
  nothing; no `-a` or `system prune`. `InstallerBuildStopsWhenBuilderFails`
  case 10: both storages are pruned after the builder with CLEAN=yes,
  with CLEAN=no and when a later step fails (the stand-in sudo marks
  root's calls). Both checks were run against the old scripts first and
  failed there, as they should.
- **Verified.** ctest 938: 933 passed, 5 skipped (the same five), 0
  failed; shell-quoting check 0. Log kept in the session scratchpad
  (ctest-0.2.36-20261217-074058.log), to be copied to the
  nexus-test-logs folder.
- **Not run.** A real image or ISO build (needs about an hour and the
  disk space this is meant to free): **Test needed** on the next local
  build. After it, `podman images -f dangling=true` and
  `sudo podman images -f dangling=true` should list nothing.

**Patch 172 (0.2.35, branch doctor-local-origin): `nexus doctor` called a machine rebased to ghcr.io "installed from a local image".** By Claude, 16 Dec. Committed locally, not pushed. For after Preview 5 (the maintainer: small, not now).
- **Found (the maintainer, the Asus).** Installed from the local 0.2.32 test ISO,
  then moved with `sudo rpm-ostree rebase
  ostree-image-signed:docker://ghcr.io/davidosdas-official/nexus-core:kde`.
  The booted deployment follows ghcr.io, `nexus rebase` says "Follows:
  ...ghcr..., Updates: yes", and `nexus update --check` reached the
  registry, yet doctor's Updates check said "Installed from a local
  image, so there is nowhere to update from".
- **Cause.** doctor searched the whole `rpm-ostree status` (or `bootc
  status`) text for `localhost/`. The older deployment, kept for
  rollback, still names `localhost/nexus-os:f45-kde`, so any machine
  installed locally and rebased later was called local until that
  entry went away.
- **Fix.** New `isLocalImageOrigin` and `followsLocalImage` in
  system/rollback (pure). doctor reads the booted deployment's origin
  (`readDeployments()`, the same one `nexus rebase` and `nexus update`
  use) once, before the check, and decides by it: is the registry after
  the transport `localhost`, for every transport form
  (`ostree-unverified-registry:`, `ostree-unverified-image:containers-storage:`,
  `docker://`). Only when no booted entry can be read does it fall back
  to the old whole-text search. The signing part of the check uses the
  same origin as before (only moved up).
- **Tests (+3, tests/unit/rollback_test.cpp).**
  `InstalledLocalNowFollowsGhcrIsNotLocal` (the Asus: booted ghcr.io,
  rollback entry localhost; fails on the old check, which found the
  rollback entry's `localhost/`), `BootedLocalImageIsLocal` (each
  transport form; `localhost` inside a ghcr path is not the registry),
  `LocalImageFallsBackToStatusText`.
- **Verified.** Build and `ctest`: 937 tests, 932 passed, 5 skipped, 0
  failed (log ctest-0.2.35-20261216-134252.log, written to Claude's
  scratchpad because the privacy guard blocks the nexus-test-logs
  folder; the maintainer to copy it there). `tools/check-shell-quoting.py`: 0.
- **Test needed (Asus).** `nexus doctor` should say "Image-based;
  updates are new signed images." (or the layered-packages line), with
  no "nowhere to update from". Not run: sanitizer build.

**Patch 171 (0.2.34, branch ci-build-memory-2): the same memory fix for the weekly image's tests job.** By Claude, 8 Dec. Committed locally, not pushed. CI only; version stays 0.2.34.
- **What happened.** Weekly image #131 (manual run on main after PR
  #11): the `tests` job's Tests step was cut off 2m10s in, then the job
  hung until cancelled at 35 minutes (limit 30); no log was kept (the
  runner was gone). `build` and `sign` were skipped. Same cause as patch
  170: `cmake --build build --parallel` with no number.
- **Fix (.github/workflows/weekly-image.yml, `tests` job only).** The
  one Tests step is split into Tools (apt, 20 min as before), "Runner
  size and build parallelism" (prints `nproc` and `free -h`, one
  compiler per 2 GB available, at most `nproc`, at least 1), Build
  (20 min, prints `free -h` after) and Tests (the same `ctest`, 20 min).
  Job limit 45 minutes (was 30). `build`, `sign` and publishing are
  untouched; no test removed or skipped.
- **Checked the rest of CI.** `grep` of `.github/`: no other `cmake
  --build` without a count. installer-iso.yml compiles no C++ (it takes
  the signed image and builds the ISO): unchanged. tests.yml was fixed in
  patch 170; its sanitizers job already uses `-j2`.
- **image/Containerfile (9 Dec, commit 2a3db40, the maintainer asked for it):**
  the nexus compile inside `podman build` (weekly `build` job) also ran
  `cmake --build /build --parallel` with no count; now `--parallel
  "$(nproc)"` (4 on the runner). Nothing else in the Containerfile
  changed. **Verified:** `localhost/nexus-os:f45-kde` rebuilt from
  2a3db40 on Pop!_OS + podman (image 0b8a3f41b44b,
  f45-build-kde-0.2.34-20261209-070031.log): the step ran with
  `--parallel "$(nproc)"`, check-hardening verified every protection on
  nexus and nexus-shop, build exit 0, `nexus --version` in the image:
  `nexus 0.2.34 (2a3db40)`. The one `dracut[E]` line in the log is
  also in the 8 Dec build and did not stop either.
- **Verified.** YAML parses, step names as intended;
  `tools/check-shell-quoting.py`: 0; build with `--parallel 3` and
  `ctest`: 934 tests, 100% passed, including ReleaseGuard (which reads
  weekly-image.yml). **Not verified / Test needed:** a weekly-image run
  on GitHub, after the push.

**Patch 170 (0.2.34, branch ci-build-memory): the Tests workflow's release build ran out of memory on main.** By Claude, 8 Dec. Committed locally, not pushed. CI only; the program is unchanged, so the version stays 0.2.34.
- **What happened.** Run #48 (push to main, merge of PR #10): the
  release job's Build step died after 1.5 minutes, every compile
  "Terminated" and "The runner has received a shutdown signal". The
  two reruns hung until the 30-minute job limit, with no log saved.
- **Why.** `cmake --build build --parallel` with no number becomes
  `make -j` with no limit: the log shows all ~170 files starting within
  two seconds. That many compilers at once ran the runner out of memory
  and took the runner down with it. The PR runs had done the same (42
  compiles started in one second) and were lucky. Nothing differs
  between push and pull_request in the workflow; no LTO. The sanitizers
  job was fine because it already used `-j2`. Build-step times before:
  2–3 minutes in every successful run since 20 Nov (the 13–17 minutes
  is the whole job, tests included).
- **Fix (.github/workflows/tests.yml, release job).** A new step prints
  `nproc` and `free -h` and picks the number of compilers: one per 2 GB
  of available memory, at most `nproc`, at least 1. Build uses that
  number, has its own 20-minute limit and prints `free -h` afterwards.
  The job limit is 45 minutes (was 30). No test was removed or skipped.
- **Verified.** The new step's script run here (12 processors, 7 GB
  available → 3 compilers); YAML parses; build with `--parallel 3` and
  `ctest`: 934 tests, 100% passed (5 skipped as before, need `rpm` or
  root). `tools/check-shell-quoting.py`: 0. **Not verified:** a run on
  GitHub's runner — it needs the push. **Test needed:** after pushing,
  the release job's log should show the runner's size and a Build of a
  few minutes.

**Patch 169 (0.2.34, branch f45): fixes from the cloud review (`/code-review ultra`, PR #10).** By Claude, 8 Dec. Committed locally, not pushed.
- **`sudo nexus doctor --apply` could never work on btrfs (fixed).** It
  asked `rpm-ostree kargs --replace=rootflags=subvol=root,compress=zstd:1`.
  rpm-ostree reads an '=' in the value as KEY=OLD=NEW, looks for a
  "rootflags=subvol" and fails; doctor then put fstab back and exited 1.
  Now one call: `rpm-ostree kargs --delete=rootflags=<old>
  --append=rootflags=<new>` (only `--append` when there was none); the
  undo is the reverse. The 0.2.33 container check missed it because its
  stand-in rpm-ostree accepted anything. **The installer was not
  affected:** `ostree admin instutil set-kargs --replace` takes
  everything after the first '=' as the value (the Asus install of 7 Dec
  shows it working), so it is unchanged.
- **Values are checked, not only names.** A value btrfs does not take
  (compress=lz4, discard=on, commit=30s) on the kernel command line
  stops the root mount at the next start, as an unknown option does.
  Only compress/compress-force no|lzo|zlib[:1-9]|zstd[:1-15], discard
  sync|async, commit 1-300, space_cache v2 and a numeric subvolid are
  moved; anything else is left and reported. C++ and the installer's
  %post alike.
- **0.2.33's "no false warning" was wrong and is undone.** On a remount
  through the new mount API the overlay refuses every filesystem option,
  also one the kernel already mounted the disk with. So a / line whose
  options are all on the kernel command line still fails
  systemd-remount-fs: doctor reports it again, and --apply comments
  the line out without touching the kernel arguments (as the installer
  always did). The header's explanation is corrected; the Leave text
  says "refuses", not "may refuse".
- **Plain `nexus doctor` no longer runs `rpm-ostree kargs`.** The
  report reads /proc/cmdline; only --apply reads the saved arguments
  (and refuses if it cannot). On an overlay root (a container, a
  booted Nexus) the NoApplyChangesNothing test counted that call as
  asking for a change; here it passed only because Pop!_OS's / is not
  an overlay.
- **ISO builder:** the on-exit cleanup also removes the work folder
  (the extracted installer, up to several GB) and the rendered config
  when a later step fails; CLEAN=no keeps them.
- **doctor reads files with the CLI's capped `readWholeFile`** (4 MiB,
  0.1.84 outside review) instead of a new uncapped copy.
- **Not changed:** the review's suggestion to build the helper image
  straight into root's storage (saves minutes per ISO build; not a bug,
  and it changes how the builder starts).
- **Tests:** `RootFstabTest.UnknownValuesAreNeverMoved` (new);
  `InstallerMovesRootOptionsToKernelArgs` gets compress=lz4 and
  discard=on,commit=30s cases (and fails without the value check);
  `InstallerBuildStopsWhenBuilderFails` gets case 9 (a later step fails:
  work folder and helper image removed; fails without the cleanup).
  ctest 934: 929 passed, 5 skipped, 0 failed, normal
  (ctest-0.2.34-20261208-081630.log) and sanitizer
  (ctest-0.2.34-san-20261208-082153.log, 0 sanitizer reports).
  check-shell-quoting 0.
- **Image (8 Dec, Pop!_OS + podman):** `localhost/nexus-os:f45-kde`
  rebuilt alone from 872b598 (image c3cbd711b05e, `nexus 0.2.34
  (872b598)`, f45-build-kde-0.2.34-20261208-084636.log).
- **doctor --apply in a throwaway container: Passed**
  (f45-doctor-apply-container-0.2.34-20261208-091803.log,
  f45-doctor-report-container-0.2.34-20261208-091902.log). The
  stand-in rpm-ostree now reads its options the way libostree does, and
  refuses the old `--replace=rootflags=subvol=root,...` ("No karg
  'rootflags=subvol' found"), which the 0.2.33 one let through.
  - Report only, with the VM's kernel command line put over
    /proc/cmdline: the Move finding and the "already on the kernel
    command line" finding are both shown; nothing changed.
  - --apply: `rpm-ostree kargs --delete=rootflags=subvol=root
    --append=rootflags=subvol=root,compress=zstd:1`, asked after the /
    line was already out; saved arguments end `rootflags=subvol=root,compress=zstd:1`
    with one rootflags=; the same with appends applied first. The undo
    command, run exactly as printed, gives back the old arguments and
    the old fstab byte for byte.
  - No rootflags= yet: `--append` only; undo `--delete`.
  - rpm-ostree refuses: exit 1, fstab back byte for byte.
  - Options already on the kernel command line: --apply comments out
    the line, asks rpm-ostree for nothing.
  - compress=lz4: left, nothing asked, fstab unchanged.
  - `nexus history`: every run with its undo and outcome.
- **NoApplyChangesNothing on an overlay root: Passed** (in the 0.2.34
  container as uid 1000, / an overlay; reduced check, the image has no
  strace; 77 commands; noapply-in-f45-container-0.2.34-20261208-091933.log).
  The same test on the 0.2.33 image fails with "FAILED: nexus doctor /
  asked a tool to change something: rpm-ostree kargs"
  (noapply-in-f45-container-0.2.33-20261208-092051.log), as the review
  said.
- **Not tested:** `sudo nexus doctor --apply` on a real installed btrfs
  machine followed by a restart. Only that shows what the real
  rpm-ostree does with the --delete/--append call.

**Patch 168 (0.2.33, branch f45): fixes from the local code review of the branch.** By Claude, 7 Dec. Committed locally, not pushed. `/code-review` (local) read the whole branch against main; these are the findings the maintainer asked to fix.
- **`sudo nexus doctor --apply` now writes /etc/fstab first, then the
  kernel arguments.** Before, it changed the kernel arguments first.
  rpm-ostree makes a new boot entry for them and may copy /etc into it
  at that moment, so an fstab written afterwards could have stayed in
  the old entry and the / line would be back after the restart. If the
  kernel arguments cannot be changed, the old fstab is put back. A run
  cut off between the two leaves the / line commented out with
  compression still off, which is how the machine runs already, minus
  the failed service.
- **Planned from the saved kernel arguments** (`rpm-ostree kargs`),
  the ones `--replace`/`--append` edit, not /proc/cmdline (this
  start's, which differs after a rootflags= typed at the boot menu or
  with an update waiting). If they cannot be read, --apply changes
  nothing.
- **fstab written safely:** the new file is forced to disk before it
  is renamed over the old one, then /etc is synced, so a power cut
  cannot leave an empty fstab; a failed chmod is no longer hidden.
- **Recorded in `nexus history`**, with the undo command, in root's log.
- **Mount flags no longer block the fix:** noatime, relatime, nodev,
  nosuid, noexec, nofail, noauto, _netdev and the like count as
  harmless (they are flags of the mount, set with mount_setattr, not
  options the overlay sees), in system/root_fstab.cpp and in the
  installer's %post alike. Before, `compress=zstd:1,noatime` was left
  alone entirely. lazytime and sync stay off the list. Reasoned from
  how libmount remounts, not tried on a machine.
- **No false warning:** when every option on the / line is already on
  the kernel command line, the remount passes; doctor no longer warns
  (the installer still takes the line out, as upstream advises).
- **--apply on a finding Nexus leaves alone** now says so, instead of
  "there is none" right under the finding.
- **ISO builder:** the helper image (a several-GB copy of the system
  image) is removed on every exit, also when the build fails; before,
  only a build that finished removed it. CLEAN=no keeps it.
- **Tests:** `RootFstabTest.MountFlagsBesideBtrfsOptionsDoNotStopTheMove`
  (new), option-list test widened; `InstallerMovesRootOptionsToKernelArgs`
  gets a noatime,nofail case and now compares all three lists with the
  C++; `InstallerBuildStopsWhenBuilderFails` gets case 8 (helper removed
  from both storages on failure, kept with CLEAN=no). ctest 933: 928
  passed, 5 skipped, 0 failed, normal
  (ctest-0.2.33-20261207-175910.log) and sanitizer
  (ctest-0.2.33-san-20261207-180433.log, 0 sanitizer reports).
  check-shell-quoting 0.
- **Image (7 Dec, Pop!_OS + podman):** `localhost/nexus-os:f45-kde`
  rebuilt alone from 22021b5 (image 92183d3645c3, `nexus 0.2.33
  (22021b5)`, f45-build-kde-0.2.33-20261207-181335.log).
- **doctor --apply in a throwaway container of that image: Passed**
  (stand-in rpm-ostree; log
  f45-doctor-apply-container-0.2.33-20261207-*.log). Report only:
  finding shown, nothing changed, no kernel-argument change asked. A
  normal user: refused. Kernel arguments refused: fstab back byte for
  byte, "nothing is changed". --apply: rpm-ostree asked
  `kargs --replace=rootflags=subvol=root,compress=zstd:1` only after
  the / line was already commented out; fstab 644 root, backup equal
  to the old file, no fstab.nexus-new left. `nexus history` shows
  both runs with their undo and outcome ("failed, fstab put back",
  "changed, restart to finish"). Second run: nothing to do.
  `noatime,nofail` beside compress: moved. Options already on the
  kernel command line: no warning. Exit code when the kernel-argument
  change fails, captured directly (`$?`, no pipe): **1**, with fstab
  identical to before (f45-doctor-apply-exitcode-0.2.33-20261207-183252.log).
- **Not tested:** `sudo nexus doctor --apply` on a real installed
  btrfs machine followed by a restart (the order change above is
  exactly what that test would show).

**Patch 167 (no version change, branch f45): Phase D, real hardware (Asus): Passed.** Reported by the maintainer, 7 Dec; recorded by Claude. Notes only.
- **ISO:** the 0.2.32 local test ISO (sha256 starts 2646a13e).
- **Install:** fresh install, Installation Destination on Automatic
  with "Free up space", encryption on.
- **Secure Boot: enabled** (`mokutil`: SecureBoot enabled; the
  firmware's factory keys had been restored first).
- **`systemctl --failed`: 0 units.**
- **`nexus doctor`: all ok.** Two warnings, both expected: no time
  zone picked, and updates (the image is local, so there is nowhere
  to check for updates).
- **Not a Nexus bug:** the first USB write failed because `dd` was
  pointed at the partition `/dev/sda1` instead of the whole stick
  `/dev/sda`. The stick then had a GPT inside a partition and the
  machine stopped at a GRUB prompt. Writing to `/dev/sda` fixed it.
- **F45-6 (the / line fix) on real hardware: Passed** (the maintainer, 7 Dec,
  same install). Automatic chose btrfs.
  - `findmnt /sysroot`: `btrfs ro,relatime,seclabel,compress=zstd:1,ssd,discard=async,space_cache=v2,subvolid=257,subvol=/root`,
    so compression is on.
  - `/proc/cmdline` ends `rootflags=subvol=root,compress=zstd:1 rw`.
  - `/var/log/nexus-install-root-fstab.log`: "verdict: move --
    compress=zstd:1", "set-kargs
    --replace=rootflags=subvol=root,compress=zstd:1 -> 0", "fstab: /
    line commented out".
  - `systemctl --failed`: 0 (systemd-remount-fs included).
  - The security ledger marks F45-6 Closed.
- **Seen, not investigated:** `rhgb quiet` appears twice on the kernel
  command line. The machine starts normally; the cause is not yet
  known.

**Patch 166 (0.2.32, branch f45): the / line in fstab on btrfs installs; image ID and layers in nexus-build.txt.** By Claude, 7 Dec. Committed locally, not pushed.
- **Installer:** a new kickstart %post (log
  /var/log/nexus-install-root-fstab.log). When the / line has
  filesystem options beyond ro/rw/defaults/x-* and they are btrfs
  options on a fixed list, it moves them to rootflags= (`ostree admin
  instutil set-kargs --merge --replace=` or `--append=`) and then
  comments the / line out with a dated note. The subvolume must
  already be what the kernel mounts. Anything else (xfs, no / line,
  an option off the list, a conflict, two differing boot entries) is
  left as it is and logged. fstab changes only if the kernel
  arguments did.
- **Installed machines:** `nexus doctor` shows a "Root mount" finding
  where / is an overlay (composefs) and the / line has such options,
  naming the new rootflags=. `sudo nexus doctor --apply` (new; it
  fixes only this) runs `rpm-ostree kargs`, then writes /etc/fstab
  whole with the old one kept as /etc/fstab.before-nexus-<time>, and
  prints the undo command. It takes effect at the next start; the
  previous boot entry stays in the menu. Without --apply nothing
  changes. The rules are in system/root_fstab.cpp; the %post has the
  same rules in Python.
- **nexus-build.txt:** also the image ID (config digest), the number
  of layers, a sha256 of the layer diff_id list, and the list itself.
  These survive re-packing, unlike the manifest digest (patch 165).
  The comment in build-installer.sh gives the commands that read the
  same values on the installed system.
- **Patch 165 corrected:** anaconda-46.6 is in Fedora 46, the
  development release (F45 shipped 3 Nov), not a released Fedora;
  what 46.6 writes and whether F45 gets it are not known.
- **Tests:** `RootFstabTest.*` (10 unit tests: the VM's btrfs fstab
  moves compress=zstd:1 and leaves /home; xfs fine; no / line;
  already in rootflags=; append; subvol not on the command line;
  conflict; off-list options; odd input; the lists);
  `InstallerMovesRootOptionsToKernelArgs` (runs the %post, taken from
  the parsed TOML, on fake fstabs and boot entries with a stub
  `ostree`: 10 checks; broken copies of the %post (ostree failure
  ignored, subvol check removed, compress treated as generic,
  noatime added to the list) all fail it); a ParserFuzz entry.
  ctest 932: 927 passed, 5 skipped, 0 failed, normal and sanitizer
  builds (0 sanitizer reports). Ledger F45-6.
- **Image:** `localhost/nexus-os:f45-kde` rebuilt alone from 8bc2c4d
  (`--target desktop`, NEXUS_PROFILE=kde), image ed04eb32bd1d,
  `nexus 0.2.32 (8bc2c4d)` (f45-build-kde-0.2.32-20261207-145216.log).
- **doctor in a throwaway container of that image: Passed.** / is an
  overlay there; the VM's fstab, its kernel command line
  (`rootflags=subvol=root`, bind-mounted over /proc/cmdline) and a
  stand-in `rpm-ostree`. Report: the Root mount finding names
  rootflags=subvol=root,compress=zstd:1, nothing changed (rpm-ostree
  only asked `status`, by the update check). As a normal user,
  --apply refuses. As root: `rpm-ostree kargs
  --replace=rootflags=subvol=root,compress=zstd:1`, the / line
  commented out with the note, /home and the rest unchanged, 644 root,
  backup kept, undo printed. doctor again: no finding, "Nothing for
  --apply to change".
- **Not tested:** an install from a 0.2.32 ISO on btrfs (2-disk VM);
  `sudo nexus doctor --apply` on the existing btrfs VM and a restart
  (then `systemctl is-failed systemd-remount-fs` should say active,
  and `findmnt -no OPTIONS /sysroot` should show compress=zstd:1);
  the VM-side layer check.

**Patch 165 (no version change, branch f45): first F45 install from the local ISO; systemd-remount-fs fails on btrfs installs.** By Claude, 7 Dec. Notes only; the fix is patch 166.
- **Passed** (the maintainer, VM, 2 disks, ISO from the 0.2.31 tooling, image
  ce523b1): installs encrypted (LUKS2 on vda3, vdb untouched);
  "Encrypt my data" ticked on arrival; the installer waited for Begin
  Installation; /etc/yum.repos.d empty (the builder's helper is not
  what got installed); 0.2.28 (ce523b1), VERSION 45.
- **Failed:** systemd-remount-fs.service, "mount: /: fsconfig() failed:
  overlay: No changes allowed in reconfigure". The / line Anaconda
  45.30 wrote: `UUID=… / btrfs subvol=root,compress=zstd:1,ro,…`.
  The upgraded VM (Preview 4 / F44, rebased to F45) has 0 failed units.
- **Cause** (accepted by the maintainer from the error and upstream, without the VM test): / is a composefs overlay (on since
  Fedora 42), so systemd-remount-fs remounts the overlay with the
  fstab options. A btrfs-only option that is not already on the kernel
  command line (here compress=zstd:1; subvol=root is in rootflags=)
  goes to the overlay through fsconfig(), which refuses it. `ro` alone
  passes. Known upstream: rhbz 2348934 (closed 26 Nov 2026 as a
  duplicate of 2332319). 2332319 ("Switch from /etc/fstab to root=
  and rootflags=") is closed with "Fixed In Version:
  anaconda-46.6-1.fc46"; its Bodhi update FEDORA-2026-e94868f585 was
  pushed on 11 Nov 2026 to Fedora 46, which is the development release
  (Fedora 45 came out on 3 Nov), not a released Fedora. Not known: what
  46.6 writes exactly (the bug does not say), and whether Fedora 45
  gets it; F45's Anaconda is 45.30 and has the old behaviour. Ravier,
  26 Nov: "Existing systems will not be automatically fixed". Side effect: compression on / (and /var) is
  not on, because the remount that would set it fails.
- **Why only this VM:** with 2 disks, Nexus's %pre leaves the disk to
  the Installation Destination screen, and Anaconda's own default is
  btrfs with compress=zstd:1. With one disk the kickstart says
  `autopart --type=lvm` (xfs, no btrfs options), and next to another
  system it is xfs too. So it is the disk layout, not F44 vs F45: an
  F44 btrfs install has the same / line and should fail the same way.
  Existing machines upgrading to F45 are hit only if they were
  installed on btrfs through that screen. To confirm in both VMs:
  `cat /etc/fstab; cat /proc/cmdline; findmnt -no FSTYPE,OPTIONS /sysroot; systemctl is-failed systemd-remount-fs`.
- **Proposed fix (done in patch 166):** a kickstart %post that, only
  when the / line has filesystem options beyond ro/rw/defaults/x-*,
  moves them into rootflags= (`ostree admin instutil set-kargs
  --merge --replace=rootflags=…`, the call the keymap %post already
  makes) and comments out the / line with a dated note, following
  the upstream advice in 2332319. Test: run the %post on fake fstabs with a stub `ostree`
  (btrfs line moved, xfs/LVM line untouched, no / line untouched).
  Existing machines: a `nexus doctor` finding with the same change
  behind `--apply`, never automatic.
- **Digest mismatch explained:** installed 75f122a5… vs
  nexus-build.txt 5079dc8f…. nexus-build.txt records the manifest
  digest of the image in the user's podman storage. The image is then
  re-packed twice: `podman save | sudo podman load` into root's
  storage, and the builder's copy into the ISO (layers compressed
  again). Each writes a new manifest, so a new digest; the files
  inside (the layers' content, diff_ids) are the same. Proposed: also
  record the image ID (config digest) and layer diff_ids in
  nexus-build.txt, which survive re-packing (done in patch 166). The
  re-packing explanation itself is not verified on the VM yet.

**Patch 164 (0.2.31, branch f45): the ISO builder gets its own AppArmor profile on Pop!_OS 26.04.** By Claude, 7 Dec. Committed locally, not pushed.
- Found: the F45 ISO build (a4b98b1) got past the package lookup and
  failed in the `build` pipeline's org.osbuild.rpm stage: "mount:
  /run/osbuild/tree/dev: permission denied", after fchownat()
  "Operation not permitted" (log
  ~/Documents/nexus-test-logs/f45-iso-kde-0.2.30-20261207-115228.log).
- Not the helper (patch 163): in image-builder 87.0.0 the build root
  is `BuildrootFromPackages` (pkg/image/anaconda_container_installer_
  legacy.go → addBuildBootstrapPipelines → manifest.NewBuild), filled
  by org.osbuild.rpm and run on the builder container itself ("Build
  root: <host>"; the manifest asks for org.osbuild.fedora45, osbuild
  193 uses the host runner, CentOS Stream 10 → org.osbuild.centos9).
  `--build-container` is only the solver's root (bib_legacy.go).
- Cause: Pop!_OS 26.04's apparmor 5.0.2 enforces
  /etc/apparmor.d/bwrap-userns-restrict: profile `bwrap` attaches to
  /usr/bin/bwrap and runs its children as `unpriv_bwrap` (`audit deny
  capability`). A --privileged podman container has no profile, so the
  rule reached bwrap inside the builder, and osbuild runs every stage
  through bwrap. Kernel log of the build: 10 unpriv_bwrap denials
  (setuid, chown, sys_resource). Ubuntu 24.04's apparmor 4.0.1 (CI)
  has no such profile. Confirmed by the maintainer (7 Dec) with the 3-case test
  in the pinned builder: plain mount OK, /usr/bin/bwrap mount FAILED,
  copied bwrap OK; kernel `profile="unpriv_bwrap" comm="mount"
  capability=21 sys_admin`.
- Fix (narrow): `image/apparmor/nexus-iso-builder`, a profile for the
  builder container only, whose exec rule is `ix`: bwrap and all it
  starts stay in it with the container's own (full) permissions. It
  attaches to no path. `image/installer/apparmor-builder.sh`
  (needed/load/unload) loads it with `sudo apparmor_parser -r` only
  when `bwrap`/`unpriv_bwrap` are loaded
  (/sys/kernel/security/apparmor/policy/profiles), build-installer.sh
  passes `--security-opt apparmor=nexus-iso-builder` (podman 5.7
  applies an explicit profile to a privileged container:
  setupApparmor), and removes it (`-R`) right after the builder, also
  on failure or when stopped (EXIT trap). Says on screen what it
  loads and that it removed it. Host profiles are never edited,
  unloaded or disabled. CI and other hosts: unchanged.
  `image/installer/apparmor-mount-check.sh`: the 3-case test under the
  profile (needs sudo; PASSED only with all three mounts OK and the
  container and bwrap's child both labelled nexus-iso-builder).
  Ledger F45-5.
- Tests: `InstallerBuilderAppArmorOnlyWhereBwrapIsRestricted`
  (detection: Pop!_OS 26.04 and bwrap-only lists → needed; Ubuntu
  24.04's profiles and no AppArmor → not; the profile: one, no path,
  `ix`, no transition or deny (checked to fail with a `pix ->` rule
  and with `audit deny capability`), compiles with apparmor_parser
  5.0.2 (-Q, no kernel load); apparmor_parser only given this file);
  `InstallerBuildStopsWhenBuilderFails` cases 4-7 (no restriction: no
  profile, no --security-opt; restriction: load, builder under it,
  removal after the failure; load fails: stop before building; killed
  during the build: still removed -- fails with the trap taken out).
- Verified: ctest 921, 916 passed, 5 skipped, 0 failed
  (~/Documents/nexus-test-logs/ctest-0.2.31-20261207-123159.log); then the sanitizer
  build: the same, no sanitizer reports (ctest-0.2.31-san-20261207-123705.log); check-shell-quoting 0.
- **Not run:** apparmor-mount-check.sh and the ISO build (sudo).
- Incident (no harm): while editing a test, a heredoc in my edit
  command ended early and its remaining lines ran as shell commands
  with empty variables, among them `chmod +x /*`, `mkdir /aa-none`,
  `touch /aa-bwrap/...`. All were refused (no root); checked: nothing
  at / changed or was created. Edits are now made from files, not
  nested heredocs.

**Patch 163 (0.2.30, branch f45): the F45 ISO builder finds Fedora's repositories; a failed build stops instead of hanging.** By Claude, 7 Dec. Committed locally, not pushed.
- Found: the local F45 ISO build (bb8034f, the maintainer, 7 Dec) stopped in
  bootc-image-builder with "NoReposError: There are no enabled
  repositories / cannot build manifest: cannot depsolve", then hung
  until stopped by hand (log
  ~/Documents/nexus-test-logs/f45-iso-kde-0.2.29-20261207-101450.log).
- Cause, checked: the builder looks up the installer's packages in the
  image's repo files, and osbuild's solver reads them only from
  `<root>/etc/yum.repos.d` (osbuild/solver/dnf.py and dnf5.py). Fedora
  45 moved them to `/usr/share/dnf5/repos.d`
  (RelocateRpmRepoConfigsToUsr); in f45-kde `/etc/yum.repos.d` is
  empty and the 11 files are in /usr/share. Same in the pinned builder
  (image-builder 87.0.0, osbuild 193, built from bootc-image-builder
  6b82cb7, 9 Nov), today's quay.io latest (b928804c..., osbuild 196)
  and the nightly from osbuild main (ghcr.io bd0eda0d..., osbuild 197,
  4 Dec), and in osbuild's main branch source. No upstream issue or
  fix found. So no newer digest helps: the pin is unchanged.
  (rpm-ostree had the same bug, Fedora bz 2519713, fixed in August;
  that is why add-ons work on F45.)
- Fix, without changing the Nexus image: the builder's own
  `--build-container` option. In 87.0.0 (cmd/image-builder/
  bib_legacy.go, manifestForLegacyISO) the build container is used
  only as the root the solver runs in; the installed payload is still
  the image named last. build-installer.sh builds
  `localhost/nexus-iso-buildroot:<tag>` from
  `image/installer/Containerfile.buildroot`: the image plus copies of
  its .repo files in /etc (`image/installer/repos-for-builder.sh`,
  which never overwrites a file already there and fails if no repo
  file results). Built locally, handed to root's storage like the
  image, never pushed, removed by CLEAN. nexus-build.txt names it.
  Count Me: the copies are made from the image's files, which
  nexus-countme-off already set to countme=0 (checked: none has
  countme=1, all identical to /usr/share's); they exist only in the
  helper, so nothing installed and no Count Me step changes.
- Checked with the pinned builder's own solver
  (`osbuild-depsolve-dnf`, unprivileged, no sudo), against the
  repo/key files of f45-kde and of the helper: the image as it is
  gives exactly "NoReposError ... no enabled repositories"; the helper
  resolves 524 packages, anaconda/anaconda-core/anaconda-gui 45.30,
  from fedora, updates and fedora-cisco-openh264.
- The hang: with output piped (`| tee log`) but the keyboard a
  terminal, the script gave `sudo podman run` `-i` (only "-it with a
  terminal on both" was handled), which hands the terminal to the
  builder; podman waits on it after the builder has exited. On the
  Acer (terminal on both) and in CI (no terminal) this never came up.
  Now: `-it` with a terminal on both, otherwise no `-i` and stdin
  from /dev/null. The exact podman internals were not traced (running
  the builder rootless to reproduce needed a privileged container and
  was not done); the test reproduces the mechanism.
- Tests: `InstallerBuilderFindsFedora45Repos` (F45 layout copied byte
  for byte, same name in /etc kept, F44 layout untouched, nothing at
  all refused, wiring), `InstallerBuildStopsWhenBuilderFails` (runs
  build-installer.sh with stand-ins for sudo/podman/df/ISO tools in a
  terminal made by script(1): piped output, terminal on both, no
  terminal; each stops with "The build did not finish" and a non-zero
  exit, the builder gets no -i unless both are terminals, the helper
  is passed as --build-container with the image last; self-test: the
  stand-in hangs on -i with a terminal. Run against 0.2.29's script it
  fails: "did not finish within 60 seconds"). Skipped (77) without
  script(1).
- Verified: ctest 920, 915 passed, 5 skipped, 0 failed
  (~/Documents/nexus-test-logs/ctest-0.2.30-20261207-111837.log); then
  the sanitizer build: the same, no sanitizer reports
  (ctest-0.2.30-san-20261207-112340.log); check-shell-quoting 0.
- **Not run:** the ISO build (the maintainer's sudo). Not known yet: whether
  the rest of the build (osbuild stages, anaconda on F45, branding,
  the install.img step of patch 161) works on F45. installer-iso.yml
  gets the same helper (no workflow change needed); not run in CI.
- **Open (found here, not fixed):** the pinned skopeo digest
  (`SKOPEO=quay.io/skopeo/stable@sha256:ed369b58...`) is gone from
  quay.io ("manifest unknown"). Only the PULL=yes fallback, when
  podman's download breaks off and the system has no skopeo with
  --retry-times, uses it; local (PULL=no) and CI builds do not.

**Patch 162 (0.2.29, branch f45): a local test ISO can be built again.** By Claude, 7 Dec. Committed locally, not pushed.
- Found: `IMAGE=localhost/nexus-os:f45-kde PULL=no ./image/build-installer.sh`
  (the maintainer, 7 Dec, at 7f32b65) stopped with "The installer config still
  has a placeholder; refusing." The placeholder is `@NEXUS_IMAGE@` in
  image/config-installer.toml: the CI build (installer-iso.yml, a
  verified ghcr.io image) fills it with the image name in the %post
  that makes installs require signed updates. For a localhost image
  the script instead ran `sed '/^%post/,/^%end/d'`, which (a) left the
  placeholder in a comment near the top of the file, so the check
  refused every local build since 0.1.8, and (b) would have deleted
  every %post (hostname, keyboard, the nochroot one), so a VM test of
  that ISO would not have tested what users get.
- Fix: `image/installer/render-config.sh` fills the config. Published
  image: placeholder replaced, and the signing %post must name the
  image (refused otherwise, as before). Local image: only the %post
  block that names the placeholder is left out, every other block
  kept; refused if there is not exactly one such block, if a %post has
  no %end, or if a placeholder is left anywhere. An image name with
  anything but letters, digits and `._/:@-` is refused. The comment no
  longer spells out the placeholder. build-installer.sh says "This ISO
  is for a VM test only. Do not publish it." and nexus-build.txt gets
  "local test: yes -- for a VM test only, do not publish".
- Test `InstallerConfigFilledForLocalAndPublished` on the real config:
  local removes exactly the 3 signing lines; published changes exactly
  the bootc switch line; qcow2 config unchanged; 8 refusals write
  nothing; self-test: the old sed's output fails. Both renders parse
  as TOML. docs/SECURITY-LEDGER.md P5-3.
- Verified: ctest 918, 913 passed, 5 skipped, 0 failed
  (~/Documents/nexus-test-logs/ctest-0.2.29-20261207-083656.log); then
  the sanitizer build: the same, no sanitizer reports
  (ctest-0.2.29-san-20261207-084158.log); check-shell-quoting 0.
- **Not run:** the ISO build itself (needs the maintainer's sudo). The images
  were not rebuilt: nothing in them changed (f45-kde c72e719d0b5b
  still reports 0.2.28 (ce523b1), which is right for the ISO test).
  Everything under patch 161's "Not verified" still stands.

**Patch 161 (0.2.28, branch f45): installer: "Encrypt my data" ticked by default; it waits for "Begin Installation".** By Claude, 6 Dec. The Preview 5 installer plan, items 1 and 2 ("Preview 5 (the maintainer, 3 Dec)" under Next). Committed locally, not pushed.
- **Re-checked against Anaconda 45.30** (anaconda-gui/-core
  45.30-1.fc45, in a fedora:45 container, 6 Dec): one
  `encryptionCheckbox` in storage.glade, no `active` property; the file
  ships as /usr/share/anaconda/ui/spokes/storage.glade and Anaconda
  reads UI files from /usr/share/anaconda/ui/ first
  (UIObject._findUIFile); the storage spoke only ever calls
  `set_active(True)` (when the request is already encrypted), so
  unticking works. `inst.pauseatsummary`: in anaconda_options.txt,
  parsed as `--pauseatsummary`, passed by /usr/bin/anaconda into
  `set_runtime_install_session`, and the GUI hub auto-continues only
  when it is not set. Plan unchanged.
- **1. Encrypt my data.** New `image/installer/encrypt-by-default.py`:
  adds `<property name="active">True</property>` to the one checkbox,
  one line, the rest byte for byte; stops on a missing or doubled
  checkbox, an `active` already there, or a file that does not parse.
  build-installer.sh takes storage.glade from the ISO's own
  images/install.img (unsquashfs; the older LiveOS/rootfs.img layout
  through debugfs), patches it into product.img at the same path, and
  stops ("Do not publish it") if any step fails. No copy in the repo.
  New tools: `unsquashfs` (apt `squashfs-tools`), python3; added to
  the tool check and to installer-iso.yml's apt line.
- **2. inst.pauseatsummary.** build-installer.sh's menu edit moved into
  `image/installer/boot-options.sh` (so it can be tested) and adds,
  once each, `systemd.show_status=error rd.systemd.show_status=error
  inst.pauseatsummary` to the install entries only (not basic
  graphics, not rescue). The UEFI menu's check now requires the pause
  too; the build prints "Boot menus with Nexus's options (quiet, pause
  at summary): N of 3".
- Tests: `InstallerEncryptMyDataTicked` (sample with 45.30's checkbox
  object verbatim: one line added, in place, the label not mistaken
  for the checkbox; refuses missing, twice, already active, not XML,
  no file; checked that it fails with the "already active" guard
  removed), `InstallerBootOptions` (install entries get all three once,
  troubleshooting and other lines untouched, idempotent, partial entry,
  missing file; self-test without the pause fails).
  docs/SECURITY-LEDGER.md section 14 (P5-1, P5-2).
- Verified: ctest 917 tests, 912 passed, 5 skipped, 0 failed
  (~/Documents/nexus-test-logs/ctest-0.2.28-20261206-170741.log); then
  the ASan+UBSan build: 917, 912 passed, 5 skipped, 0 failed, no
  sanitizer reports (ctest-0.2.28-san-20261206-171309.log);
  check-shell-quoting 0; installer-iso.yml parses.
- **Images (6 Dec, Pop!_OS + podman, one at a time, from ce523b1):**
  `localhost/nexus-os:f45-kde` c72e719d0b5b and
  `localhost/nexus-os:f45-minimal` 2624cabd551a, both `nexus 0.2.28
  (ce523b1)` (f45-build-kde-0.2.28-20261206-172104.log,
  f45-build-minimal-0.2.28-20261206-172541.log). check-add-ons on
  f45-minimal: all 7 can be installed, Count Me off
  (f45-check-add-ons-minimal-0.2.28-20261206-180815.log). check-add-ons
  was not re-run on this f45-kde (it passed on a1bee83's).
- **Not verified:** an ISO built with this (build-installer.sh needs
  sudo and xorriso/cpio/isomd5sum/mtools/squashfs-tools, none on this
  Pop!_OS); the install.img layout of an F45 ISO; that the pinned
  bootc-image-builder makes an F45 ISO at all. **Test needed** in a VM
  with two disks: box ticked on arrival; untick + Done: no passphrase,
  no encryption; Custom works; Reclaim space encrypts only the new
  partitions; the installer waits at the summary with the account
  filled in; basic graphics and rescue boot as before. Text-mode
  installer: not covered.

**Patch 160 (0.2.27, branch f45): main (0.2.26, patches 157–159) merged into f45.** By Claude, 6 Dec. Committed locally, not pushed.
- `git merge origin/main` (main at cd21ecf, PR #9) into `f45`: no
  conflicts. README.md line 9 keeps "Fedora 45" on f45; HANDOFF keeps
  both histories (157–159 here, the f45 "Phase A" entry under "Next").
- Version 0.2.27. The f45 work's comments said "0.2.26, the Fedora 45
  move"; that number went to main's specs work, so they now say 0.2.27
  (image/Containerfile, check-add-ons.sh, countme/nexus-countme-off,
  signing/merge-policy.py, verify-packages.sh, rpm_version.{hpp,cpp},
  pacman_source.cpp, tests/countme-check.sh, merge-policy-check.sh,
  rpm_version_test.cpp, tests/CMakeLists.txt lines 137 and 144). No
  code changed.
- Verified: ctest 915 tests, 910 passed, 5 skipped, 0 failed
  (~/Documents/nexus-test-logs/ctest-0.2.27-20261206-072633.log); then,
  separately, the ASan+UBSan build: 915, 910 passed, 5 skipped,
  0 failed, no sanitizer reports
  (~/Documents/nexus-test-logs/ctest-0.2.27-san-20261206-073231.log);
  check-shell-quoting 0.
- **Image (6 Dec, Pop!_OS + podman):** `localhost/nexus-os:f45-kde`
  rebuilt alone from a1bee83 (`--target desktop`, NEXUS_PROFILE=kde,
  image 877b881c7760); `nexus --version` in it: `nexus 0.2.27
  (a1bee83)`. check-add-ons: all 8 add-ons can be installed, Count Me
  off (f45-build-kde-0.2.27-20261206-090326.log,
  f45-check-add-ons-kde-0.2.27-20261206-112813.log). Exported with
  `podman save --format oci-archive` to ~/vm/f45-kde.ociarchive,
  3,188,186,112 bytes, sha256
  15122b3857526433d08d8da606e8a516e7af16da91bc7e15535eb60a89d1dcce.
- **Phase C, VM: Passed (the maintainer, 6 Dec).** Fresh 0.2.25 install ->
  update to 0.2.26 -> `nexus setup codecs,gaming,development` ->
  rebase to the f45-kde oci-archive above (0.2.27, a1bee83). On F45:
  it boots; the 16 layered packages are kept; specs "Add-ons: codecs,
  development, gaming"; 0 failed units; the countme timer masked; no
  repository file with countme=1; boot-check "remembered as good".
  Then `nexus rollback` to 0.2.26 on F44: the add-ons are read
  correctly from the log 0.2.27 wrote. Then rolled forward to 0.2.27
  again.
- **The Acer's layered packages on F45: Passed (read-only, 6 Dec).**
  In a throwaway fedora:45 container with RPM Fusion 45 free and
  nonfree enabled, all 30 resolve under the same names (gcc-c++
  aircrack-ng alsa-utils cmake cockpit cockpit-podman distrobox
  gamemode gamescope gdb gobuster gstreamer1-plugin-libav
  gstreamer1-plugins-bad-freeworld gstreamer1-plugins-ugly
  intel-media-driver isoimagewriter john ktouch libavcodec-freeworld
  make mangohud mesa-vulkan-drivers ninja-build nmap plasma-nm-openvpn
  python3-pip radare2 thunderbird wireguard-tools wireshark); none
  missing or renamed. All 30 together solve with no problem (750
  packages, answered no, nothing installed). Note: `john` in F45 is
  still the fc43 build (1.9.0-12.fc43), not rebuilt, but installable.
  (~/Documents/nexus-test-logs/f45-acer-packages-20261206-162452.log)
- **Not tested:** real hardware; the F45 ISO and installer; the
  minimal edition on F45 (not rebuilt from a1bee83).
- **Open, not fixed (noted 6 Dec):**
  - `sudo nexus setup X --apply` run twice on an add-on that is
    already there writes two identical `[recorded]` rows
    (cli/src/setup.cpp, the "already is what you asked for" branch,
    records without reading root's log first). It should say the
    add-on is already recorded and write nothing.
  - `nexus history` prints a Flatpak's whole permission list on one
    line.
  - A rollback row in `nexus history` stays "[staged]" after the
    restart into it.

**Patch 159 (0.2.26, branch specs-fixes): add-ons already there are recorded; 0.2.25 reads the new log.** By Claude, 6 Dec.
- **Already there.** On the Acer `nexus setup codecs` says "This machine
  already is what you asked for", so --apply wrote no record and specs
  said "not recorded" for good. Now, on the image, that case: without
  --apply it says "Nothing to install. With --apply, Nexus records
  codecs in this machine's history (...)"; with --apply it needs root
  (else "Re-run with sudo", nothing changed), asks "Record codecs in
  /var/lib/nexus/transactions.log (nothing is installed)? [y/N]" (-y:
  no question), then writes one record -- `setup: codecs` ->
  `nothing to install`, outcome `recorded`, no packages, the Add-on
  lines -- and prints "recorded: codecs; nothing to install". The
  packages recorded for each add-on are the ones that already satisfy
  its requirements AND are layered on the running deployment (not
  those from the image). specs counts `recorded` like `staged`. A no
  changes nothing (the setup reminder and wallpaper are left too).
  `nexus history` shows it as `setup: codecs -> nothing to install
  [recorded]`.
- **Rollback to 0.2.25.** 0.2.25's reader is kept byte for byte in
  tests/legacy/0.2.25 (from 6dba76f; checksums in tests/legacy/README.md),
  built with today's control_file.cpp (unchanged since 0.2.25) into
  `read_log_0_2_25`, apart from nexus_system. ctest `LogReadByNexus0225`
  writes a log with this version (an install, a setup with Add-on lines,
  a `recorded` record, an interrupted setup with Add-on lines) and
  requires 0.2.25 to read every field as expected, and exactly the same
  as the same log with the Add-on lines deleted. Passed: 0.2.25 reads
  records as "Key: value" stanzas and looks up only the keys it knows.
  (0.2.25's `nexus history` shows the `recorded` row with that outcome.)
- **CI `release` job** (tests.yml, `timeout-minutes: 30`): cancelled at
  35m on main 3f9cc46 (5 Dec) and ad9f8fb (6 Dec), README-only commits
  without add_on_record_test.cpp; GitHub no longer has those jobs' logs
  (BlobNotFound). On 1 Dec whole runs took 22-26 min. The specs-fixes
  run's release job was re-run 6 Dec 09:04; see the report for its
  result. Timeout not changed.
- Tests: `AddOnRecordTest.*` now 20 (+5: layered-only packages,
  record and read back, the message, yes/no answers, -y); ctest
  `LogReadByNexus0225`. Verified: ctest 912 tests, 907 passed,
  5 skipped, 0 failed
  (~/Documents/nexus-test-logs/ctest-0.2.26-20261206-040822.log);
  check-shell-quoting 0. **Test needed** on the Acer: `nexus setup
  codecs` (the new line), `sudo nexus setup codecs --apply` (question,
  answer n: nothing; again, y: "recorded: codecs; nothing to install"),
  then `nexus specs` "Add-ons: codecs" and `nexus history` the new row.

**Patch 158 (0.2.26, branch specs-fixes): `nexus specs` shows the add-ons `nexus setup` recorded, not guesses.** By Claude, 6 Dec. From the Acer ("Add-ons: hosting" with codecs, development and cybersecurity layered). Still 0.2.26: that version is not built or released anywhere yet, and "set up before 0.2.26" below is the wording asked for.
- **Recorded.** `nexus setup --apply`, on the image, now writes two
  lines into its record in root's log (/var/lib/nexus/transactions.log):
  `Add-ons: codecs, development` and
  `Add-on-Packages: codecs=ffmpeg-free; development=gcc make`. Which
  package is for which add-on comes from each chosen add-on's own
  requirements, matched with the requirement each package was chosen
  for (a requirement two add-ons share counts for both). No extra
  solving. New nexus::system add_on_record.{hpp,cpp}; the field is
  `TransactionRecord::addOns`, written and read by transaction_log.cpp.
  On dnf/apt machines (not Nexus) setup writes no add-on record.
- **Read back.** specs reads root's log only (never the person's own
  log, which they can write anything into), takes finished setup
  records ("staged" or "applied"; started, failed or refused ones do
  not count), and shows an add-on only while its packages are layered
  on the running deployment (`rpm-ostree status`, LayeredPackages):
  all of them -> the name; some -> "development (1 of 2 packages)";
  none -> not shown. Every recorded add-on gone -> "none still layered
  (codecs removed)". An add-on that needed nothing layered is shown.
  No add-on record but packages layered -> "not recorded (set up before
  0.2.26)"; no record and nothing layered -> "none"; root's log there
  but not readable by this user -> "unknown (the machine's log could
  not be read)". Not on a machine that is not image-based (no row).
  JSON: `addons` (names shown) and `addons_line` (the row's text).
- **Removed:** the guesses ("gaming" from NTSync, "hosting" from
  cockpit-bridge or a nexus-*.container). The NTSync row stays.
- **Limits.** A package of the add-on that was in the image already
  is not recorded (nothing was layered for it). Flatpak parts (gaming,
  media, school) are not checked. An add-on set up but not yet started
  into (staged, no restart) is not shown until the restart. Setups from
  before this change stay "not recorded" until setup is run again
  (patch 159: also when the add-ons are already there).
- Tests: `AddOnRecordTest.*` (16): names recorded, package to add-on
  matching, names read back, a second setup adds to the first, only
  root's log counts, unfinished/failed setups ignored, odd names in the
  log dropped, an add-on whose packages were removed later (all, some,
  every add-on), one that needed nothing, a log with no record (old
  setup record with layered packages, no log at all), an unreadable
  log. `SpecsTest.JsonHasEveryFieldAndEscapes` checks `addons_line`.
- Verified: ctest 906 tests, 901 passed, 5 skipped, 0 failed
  (~/Documents/nexus-test-logs/ctest-0.2.26-20261206-031313.log);
  check-shell-quoting 0. **Test needed** on the Acer (rpm-ostree):
  `sudo nexus setup codecs --apply`, restart, then `sudo tail -20
  /var/lib/nexus/transactions.log` shows the two Add-on lines and
  `nexus specs` shows "Add-ons: codecs"; before that, on the current
  log, "not recorded (set up before 0.2.26)"; `sudo nexus remove
  ffmpeg-free --apply` (or another codecs package), restart, and codecs
  shows "(n of m packages)" or goes.

**Patch 157 (0.2.26, branch specs-fixes from main): `nexus specs` logo and disk sizes; the Secure Boot hint and a test for command hints.** By Claude, 5–6 Dec. From real-hardware reports on the Acer.
- **Logo.** specs drew its own copy of the node-graph N, by hand in
  code, and that copy was wrong: counted one column per character, its
  right-hand line stood at columns 11, 10, 10, 9, 8 (leaning left a
  column a row), its first two rows both began a diagonal (the doubled
  one), and its lines were teal (ESC[38;5;31m). fastfetch drew the mark
  right from image/fastfetch/nexus-logo.txt on the same Acer. Now specs
  uses that file, copied in at build time (cmake/nexus_logo.h.in ->
  build/generated/nexus_logo.h; editing the file re-runs cmake), drawn
  by `renderLogo` in nexus::system: $1 (nodes) ESC[36m, $2 (lines)
  ESC[37m, the colours fastfetch uses for the same file. Full size, no
  smaller version; no new logo drawn.
  ctest `SpecsLogo` runs the built nexus under `script` (so it sees a
  terminal) and compares its first 11 lines with the file, character for
  character and colour for colour; `SpecsLogoSelfTest` moves the middle
  node one column in a copy and requires a failure. Unit tests
  `SpecsTest.Logo*`.
- **Disk sizes.** The Acer: "/boot 0 / 1 GiB" where `df -h /boot` said
  553M used of 2.0G -- whole GiB, cut down. Now one decimal below
  10 GiB, still cut down, never rounded up: "0.5 / 1.9 GiB" (df -h rounds
  up, so its "2.0G" is a size above 1.9 GiB). Whole GiB from 10. specs
  reads /boot (the kernels partition), the same mount as doctor, not
  /boot/efi. Tests `SpecsTest.DiskSizes*`; the Acer's exact byte count
  was not read, so the test covers both ends of what df shows as 2.0G.
- **`secureboot` is the main name everywhere.** `nexus security` said
  "see: nexus secure-boot", a second name that works; it now says
  `nexus secureboot`, the name README and `nexus --help` use. The
  `nexus help` page (guide.cpp) listed `secure-boot` as the main name;
  it now lists `secureboot` and says `secure-boot` is the second name.
  Both still run the same command. ctest `HintsNameRealCommands`
  (+ self-test): every "see: nexus X" / "try: nexus X" in cli/src and
  system/src, and every command `nexus help` lists in its column, uses
  a name `nexus --help` lists. Checked: it failed on the old hint; the
  self-test plants a made-up command, a hint with a second name and a
  help-page line with one, and each fails.
- **Add-ons line: not changed; the history log cannot say which
  add-ons were chosen.** specs reads no record of `nexus setup`: it
  shows "gaming" if NTSync is set up and "hosting" if `cockpit-bridge`
  is on the PATH or /etc/containers/systemd has a nexus-*.container;
  codecs, development, cybersecurity and the rest have no check, so
  they never appear. The plan was to read what `nexus setup --apply`
  wrote to root's log (/var/lib/nexus/transactions.log) and confirm
  against what is layered. That log does not hold the add-on names: on
  the image, setup writes one record, `Request: setup: <packages>`,
  whose words are the resolved package names (install.cpp,
  commandInstallLayered: `record.request = "setup: " + joined`, joined
  from setup's `wanted` list); on dnf/apt, one record per package with
  no "setup" at all; Flatpaks through `nexus app install`. Getting
  "codecs" back from that would be guessing from packages again.
  Proposed: setup also writes the chosen add-on names into the record,
  and specs reads those from the machine log only and checks the
  packages are still layered. Done in patch 158.
- Verified: see the ctest line at the top; check-shell-quoting 0.
  **Test needed** on the Acer: `nexus specs` in Konsole and on the
  text console, the logo straight, nodes teal and lines white; /boot as
  "0.5 / 1.9 GiB".
- Note for merging: branch f45 is also at 0.2.25; whichever lands second
  needs the next number.

**Patch 156 (no version bump): the weekly image build retries the cosign download too.** By Claude, 1 Dec. Same one retry, 30 s later, as patch 155 gave installer-iso.yml; still only when the run signs. Verified: YAML parses; check-workflow-secrets, check-shell-quoting and pin-actions (dry run) report 0 problems. Not run: the workflow itself (GitHub only).

**Patch 155 (no version bump; the image does not change): the Installer ISO workflow tries again when a download fails.** By Claude, 1 Dec. The workflow's first two runs failed, neither from Nexus code.
- **Run 1, step Tools:** security.ubuntu.com answered "503 Service
  Unavailable" for isomd5sum. apt now retries each file 5 times (was 3),
  and the update and install are tried up to 3 times, a minute apart.
- **Run 2, cosign-installer:** curl exit 22 downloading
  cosign-linux-amd64.sig for v2.4.1. Checked 1 Dec: the file exists
  (HTTP 200, and it is listed in the v2.4.1 release's files), so the error was temporary on GitHub's side.
  weekly-image.yml already used the same installer commit (398d4b0) and
  cosign v2.4.1, so nothing to align. The installer step now runs a
  second time, 30 s later, if the first fails.
- Verified: the workflow file parses as YAML; check-workflow-secrets,
  check-shell-quoting and pin-actions (dry run) report 0 problems.
  Not run: the workflow itself (it runs only on GitHub). ctest not
  rerun: no code changed.

**Patch 154 (0.2.25): Firefox's window buttons, the false "Update available", old add-on parts in doctor.** By Claude, 30 Nov. From the maintainer's 0.2.24 on the Acer.
- **Firefox had only a close button.** Cause confirmed in the built
  kde-0.2.24 image: kde-gtk-config was not installed (no gtkconfig kded
  module), and GTK's layout was GNOME's default, `gsettings get
  org.gnome.desktop.wm.preferences button-layout` = 'appmenu:close'.
  Fix: new capability gtk-app-settings in kde.profile, resolving to
  kde-gtk-config (Fedora) / kde-config-gtk-style (Debian); kde.rpm.list
  regenerated with image/generate-lists.sh (the only change is that
  line). Also a system default for every edition,
  image/gtk/90_nexus-window-buttons.gschema.override
  (':minimize,maximize,close'), compiled with --strict at build time and
  read back with gsettings; the build fails if it reads anything else.
  kde-gtk-config writes the person's own Plasma choice over it at login.
- **"Update available: Nexus 0.2.24" with 0.2.24 running.** Hypothesis
  (compares the full checksum with layered packages) **ruled out**:
  both the notifier and `nexus update` run the same code
  (cli/src/update.cpp, `nexus update notify` is the same command with
  notify set), and both compare the image's `Digest:` line, which
  layered packages do not change. Test with the maintainer's exact status (34
  layered, b685294a...) and the registry at the same digest: not
  available, nothing announced. The real bug: a build already
  downloaded and waiting for a restart was only recognised by a
  "Staged: yes" line, which plain `rpm-ostree status` does not print. So
  between `sudo nexus update --apply` and the restart, the daily check
  announced the build that was waiting. The notification stays until
  clicked (-t 0) and KDE keeps it in its history, so it was still there
  after the restart into 0.2.24. Fixed in nexus::system: the deployment
  that starts next counts as waiting when it is a different build
  (parseSystemUpdate), and the registry's build is compared with it
  too (compareWithRegistry, both forms). `nexus update` now says
  "Ready ... waits for a restart" in that window instead of "up to
  date". A pending deployment of the same build (packages added or
  removed) is not called staged. The "rebuilt with Fedora's latest
  updates" naming moved from the CLI to nameAgainstRunning, so the
  running version is never announced bare.
  "Since his first install": The maintainer pushes several builds a day, each a
  real new image, plus this window after every update.
- **`nexus doctor` names old add-on parts.** New nexus::system
  findAddOnLeftovers (system/src/leftovers.cpp): layered packages an
  add-on has since replaced, with the commands to swap. Now: xournalpp
  (0.2.18: Flathub, `nexus app install com.github.xournalpp.xournalpp
  --apply`, then `sudo nexus remove xournalpp --apply`) and git (0.2.18:
  git-core is in the image, `sudo nexus remove git --apply`). Shown as
  a warning "Old add-on parts"; read-only, changes nothing. The maintainer
  already ran `sudo rpm-ostree uninstall xournalpp git` on the Acer, so
  doctor will say nothing there after the restart; the Flathub
  Xournal++ is his to add if he wants it.
- Tests: `UpdateNotifyTest.*` (4; TheBuildWaitingForARestartIsNotAnnounced
  **fails on 0.2.24's code**, checked by putting the old comparison back;
  ALayeredDeploymentOfTheRegistrysBuildIsUpToDate passes on both, which
  is what rules the hypothesis out), `LeftoversTest.*` (3, one holds
  the table against the real profiles and aliases),
  `EverydayToolsSelfTest` (25 breaks, 5 new). ctest 881: 876 passed,
  5 skipped (rpm / root, as before), 0 failed
  (~/Documents/nexus-test-logs/ctest-0.2.25-1718.log).
  check-shell-quoting: 0.
- Verified in throwaway containers of the 0.2.24 images (not a 0.2.25
  build): kde-gtk-config 6.8.3 installs and brings gtkconfig.so and the
  GTK window-decorations module; with the override compiled, gsettings
  reads ':minimize,maximize,close' on KDE **Passed** and on minimal
  **Passed**. **Not run:** the 0.2.25 image build (not asked; no ISO).
- **Needs real hardware:** Firefox showing minimize and maximize on the
  Acer; no notification during the next update's restart window;
  `nexus doctor` on a machine that still layers xournalpp or git.

**Patch 153 (0.2.24): four fixes from the maintainer's 0.2.23 update on the Acer.** By Claude, 30 Nov.
- **Print key opens Spectacle's chooser.** /etc/xdg/spectaclerc:
  launchAction=TakeRectangularScreenshot (was TakeFullscreenScreenshot).
  Print runs plain `spectacle` (Spectacle's own kglobalaccel file), so
  launchAction decides; the overlay lets you drag a region or pick the
  screen or a window. Still saved to ~/Pictures/Screenshots and copied.
  Keys and values checked against Spectacle 6.8.3's spectacle.kcfg in
  the image, not guessed. Shift+Print still takes the whole screen.
- **Prompt shows ~ for /var/home too.** /home links to /var/home on the
  image and bash's \w only shortens $HOME's spelling. The prompt now uses
  __nexus_pwd, which shortens $HOME and its /home <-> /var/home twin;
  /var/homework or another user's folder are shown as they are.
- **fastfetch's Disk line is the user's files.** The default showed the
  read-only composefs root at 100% in red, and /etc. The disk module is
  now `"folders": "/var"`, key "Disk (your files)". fastfetch 2.68.1's
  `folders` matches mount points exactly (tested in the image).
- **Setup/install summary from the checked plan.** On the image,
  "New / Download / On disk" are printed after the checks, from
  rpm-ostree's list of new packages (layer.theirs), sized from the
  repository data for the version rpm-ostree chose
  (nexus::system::sizeCheckedPlan / describeCheckedPlan). Missing sizes
  are said ("at least ... (sizes known for N of M)" or "not known"),
  never guessed. No checked plan: "not counted". Before, Nexus counted
  its own plan, which took in packages the image already has (168 /
  141 MB said; 14 / 19.6 MB layered). humanBytes moved to system/.
- Tests (each fails on the old behaviour): `Prompt` (14 HOME/PWD cases;
  the old prompt fails the /var/home ones), `EverydayToolsSelfTest`
  (20 breaks, new: whole screen at once), `Fastfetch` /
  `FastfetchSelfTest` (12 breaks, new: default disk, plain disk module,
  unnamed line), `CheckedPlanSize.*` (6 unit tests),
  `SetupSummaryFromCheckedPlan` (fails on 0.2.23's install.cpp). New
  image-only check tests/spectacle-image-check.sh (fails on the 0.2.23
  KDE image: launchAction=TakeFullscreenScreenshot). fastfetch-check.sh
  --image now also runs with a read-only root and /var mounted, and
  fails on any Disk line for / or /etc, read-only, or at 100% (fails on
  0.2.23). ctest 874: 869 passed, 5 skipped, 0 failed
  (ctest-0.2.24-20261130-1334.log).
- **Built here** (desktop target, under systemd-inhibit, from an
  uncommitted tree, so the images say d940624-dirty):
  kde-0.2.24 f230cddc8349 (6.66 GB) and minimal-0.2.24 ed5878efb0b0
  (4.74 GB), both exit 0 (image-{kde,minimal}-0.2.24-20261130-134005.log).
- Verified in the built images: Spectacle check **Passed** (KDE;
  minimal has no Spectacle, the defaults file is harmless there);
  fastfetch --image **Passed** on both; prompt **Passed** on both (all 8
  HOME/folder combinations, in a login shell reading /etc/profile.d).
- **Real hardware (the maintainer, the Acer, 0.2.24, 30 Nov):** Print overlay
  **Passed**; prompt shows ~ **Passed**; fastfetch "Disk (your files)"
  line **Passed**. Still **Needs real hardware:** setup's new numbers
  (needs a booted image with rpm-ostree). A separate /var/home partition
  would not be shown.
  ISO not touched.

**30 Nov (no version change): the published 0.2.23 images checked; Preview 4 prepared.** By Claude.
- Published images on ghcr, both nexus 0.2.23 (f98efa9), built 29 Nov:
  kde sha256:bc1027f8a5a854cb435664356ca9f546bffb06a55cf71da0c222779c9982802e,
  minimal sha256:a66909b96fddca45ec4c1b1df22ec01ec69e394c018c9c42da5aa83a66a79f60.
- In a throwaway container of each, on the Acer (Pop!_OS, Intel Iris
  Xe): `nexus setup codecs` (no --apply) **Passed** on both:
  gpu-vendor-intel, plan = libavcodec-freeworld,
  gstreamer1-plugins-bad-freeworld, gstreamer1-plugins-ugly,
  gstreamer1-plugin-libav, intel-media-driver; no ffmpeg, no openh264.
  A container is not a booted system, so `--commands` showed dnf, not
  the single rpm-ostree transaction: **Needs real hardware.**
  `tests/fastfetch-check.sh --image` **Passed** on both (the N in
  teal and white, "Nexus-CORE 0.2.23 (kde|minimal) x86_64").
- tests/fastfetch-check.sh marked executable in git (it was 100644;
  ctest runs it through bash, so ctest was not affected).
- docs/PREVIEW-4.md: how to build the two ISOs (GitHub's Installer ISO
  workflow, never run before, or image/build-installer.sh here), how
  to check them, and the Acer install checklist.
- the maintainer's decision: Preview 4 ships without the welcome and tiling
  (items 4 and 5); they head Preview 5 in Next.
- This machine needs `sudo apt install xorriso cpio isomd5sum mtools`
  before a local ISO build (missing since the reinstall).

**Patch 152 (0.2.23): the codecs add-on is offered by both editions.** By Claude, 28 Nov.
- Found verifying the 0.2.22 builds: in a container of the built KDE
  image, `nexus setup codecs` said "Unknown profile: codecs". The
  Containerfile offers add-ons from a list of its own (a new profile "is
  not offered here until it is added to this list", on purpose), and
  0.2.20 added codecs.profile but not to that list. 0.2.20's entry
  above says first boot lists every profile; in the image it lists
  that list. Wrong then, corrected here.
- codecs.profile copied into the image and offered by KDE and minimal
  (the maintainer's decision of 27 Nov: offered at first boot and in setup).
- Test: `EverydayTools` now checks that every add-on the setup
  reminder names is offered by both editions (gaming by KDE only) and
  that codecs.profile is copied; 19 planted breaks, all caught. Run
  against 0.2.22's tree it fails with exactly these three problems.
  ctest 867: 862 passed, 5 skipped, 0 failed
  (ctest-0.2.23-20261128-030533.log).

**Patch 151 (0.2.22): fastfetch, with Nexus-CORE's logo and name.** By Claude, 27 Nov.
- the maintainer's decision (27 Nov): fastfetch in both editions, showing
  Nexus-CORE, not Fedora; not run when a terminal opens.
- Installed in the os stage (fastfetch 2.68.1, 2.1 MB, Fedora) and
  rpm -q'd. Its logo: Nexus-CORE's node-graph N, as the maintainer drew it (four
  corner nodes and a centre node, 21x11, plain ASCII),
  /usr/share/nexus/fastfetch/nexus-logo.txt. Nodes teal, lines white.
- **Where fastfetch reads a system-wide config: checked, not guessed.**
  `fastfetch --list-config-paths` on Fedora 44 names the user's own
  folder, then /etc/xdg/fastfetch/, then /etc/fastfetch/. The config is
  /etc/xdg/fastfetch/config.jsonc, so a person's own
  ~/.config/fastfetch/config.jsonc still wins.
- **Colours: checked, not guessed.** `fastfetch --help logo-type` says
  "file: Text file, printed with color code replacement" and the help
  lists `--logo-color-[1-9]`; in a container a one-line logo with `$1`
  and `$2` printed ESC[36m and ESC[37m with logo type "file", and `$1`
  literally with "file-raw".
- Why it is needed: os-release says ID=fedora (Nexus is built on it),
  and fastfetch chooses its logo from ID. The OS line uses
  `{pretty-name} {arch}` (a variable `fastfetch --help os-format`
  lists): "Nexus-CORE <version> (<edition>) x86_64".
- Tests (new): `Fastfetch` (the logo exactly the maintainer's N, plain ASCII,
  with its colour marks; the config uses it as a "file" logo and
  PRETTY_NAME; installed, rpm -q'd and copied; nothing at login runs
  it) and `FastfetchSelfTest` (9 planted breaks, all caught).
  tests/fastfetch-check.sh --image checks a built image. ctest 867:
  862 passed, 5 skipped, 0 failed (ctest-0.2.22-20261127-191303.log).

**Patch 150 (0.2.21): Amazon's cloud SDK and qemu-user-static out of both editions.** By Claude, 27 Nov.
- the maintainer's decision on the step-5 report; glibc-all-langpacks kept.
- **What requires them**, read on the published 0.2.14 images (KDE and
  minimal, the same in both) before changing anything:
  python3-botocore is required by python3-boto3 and python3-s3transfer,
  and nothing requires those two -- so "nothing requires botocore" was
  not true, and the three go together (the maintainer agreed, 27 Nov).
  qemu-user-static: containers-common-extra (podman's) requires
  qemu-user-static-aarch64, -arm and -x86 only "if
  fedora-release-identity-server" (Fedora Server), otherwise only
  recommends qemu-user-static; `rpm -e --test` names no broken
  dependency. `dnf remove --assumeno` of all of them removes exactly 21
  packages (botocore, boto3, s3transfer, 18 qemu-user-static-*), 295
  MiB, nothing else; podman stays. All 21 come from Fedora's bootc base.
- os stage (both editions): removed, then checked gone, with podman and
  containers-common-extra rpm -q'd. The desktop stage refuses an image
  where any came back.
- Tests: `EverydayTools` checks the removal and the guard; self-test
  17 planted breaks, all caught. ctest 865: 860 passed, 5 skipped, 0
  failed (ctest-0.2.21-20261127-185259.log).
- Before/after sizes: from the builds of both editions after 0.2.22
  (below).

**Patch 149 (0.2.20): the codecs add-on, downloaded by the machine; a preference by name now reaches a package built for two architectures.** By Claude, 27 Nov.
- the maintainer's decision (27 Nov): codecs are downloaded on the machine, not
  put in the image. The image stays Fedora-only: its redistribution
  guard (RPM Fusion's and Cisco's packages must not ship inside an
  image) is unchanged.
- New add-on `codecs` (components/profiles/codecs.profile): video-codecs
  = libavcodec-freeworld, gstreamer1-plugins-bad-freeworld, -ugly,
  gstreamer1-plugin-libav, and a hardware video decoder chosen by
  graphics card (Intel: intel-media-driver; AMD, NVIDIA:
  mesa-va-drivers-freeworld). Debian names in dpkg.aliases (checked
  with apt-cache). Listed by `nexus setup` and at first boot (which list
  every profile); the setup reminder names it. On the image it is
  layered like any setup item: one transaction, shown and asked
  (0.2.16).
- **The conflict, reproduced** in throwaway container builds of the KDE
  image (0.2.14, 27 Nov):
  `rpm-ostree install mozilla-openh264 gstreamer1-plugin-openh264` ->
  "package noopenh264-2.6.0-4.fc44.x86_64 from @System conflicts with
  openh264(x86-64) provided by openh264-2.6.0-3.fc44.x86_64 from
  fedora-cisco-openh264"; `rpm-ostree install ffmpeg` -> "conflicting
  requests" (ffmpeg replaces the image's six libav*-free libraries).
  **Resolved by leaving both out:** the add-only set layered cleanly in
  the same kind of build, and libavcodec-freeworld adds H.264/H.265
  beside the -free libraries instead of replacing them. What is lost:
  openh264's H.264 for video calls in Firefox. The replace path
  (`rpm-ostree override remove ... --install ...`) worked in a
  container build for both; it is under Next, for after Preview 4.
- **Two wrong picks found before shipping**, in a container of the KDE
  image: (1) video-codecs resolved to ffmpeg-libs -- RPM Fusion's
  ffmpeg-libs also provides "libavcodec-freeworld" (dnf repoquery), and
  it is the one that conflicts. `Prefers: video-codecs=libavcodec-
  freeworld` fixes it. (2) On this Intel machine the Mesa decoder was
  chosen although `nexus profile check codecs` listed "gpu-vendor-intel
  -> prefer intel-media-driver" under "Applied for this machine". Cause:
  the resolver compared a preference with component ids only, and a
  package built for two architectures (intel-media-driver: x86_64 and
  i686) has the id "name:arch". A preference now matches by id or name
  (core/src/solver.cpp). Checked that it changes neither generated list:
  `nexus image base,kde` and `base,minimal` with the new binary give
  the same packages as committed.
- Checked in a container of the KDE image with the new binary: setup
  plans libavcodec-freeworld, the three gstreamer sets and
  intel-media-driver; dnf's dry run installs 15 packages, 82 MiB,
  removes and replaces nothing.
- Tests (new): `AddOnChoicesTest.CodecsAddOnlyWhatLayeringCanAdd` (the
  add-only set; never ffmpeg, openh264, mozilla-openh264),
  `ArchitectureSolverTest.APreferenceByNameReachesAPackageBuiltForTwo
  Architectures` -- **fails on the old resolver** (checked: it picked
  mesa-va-drivers-freeworld). ctest 865: 860 passed, 5 skipped, 0
  failed (ctest-0.2.20-20261127-184530.log).
- **Needs real hardware:** `sudo nexus setup codecs --apply` on the
  Acer, then an H.264 and an H.265 video in Haruna and in Firefox.

**Patch 148 (0.2.19): the KDE edition for beginners.** By Claude, 27 Nov.
- the maintainer's decision on the step-5 report: KDE beginner-friendly like
  Pop!_OS or Linux Mint; the minimal edition stays minimal.
- kde.profile requires 21 more capabilities, each one package, in
  rpm.aliases (Fedora) and dpkg.aliases (Ubuntu 26.04 names, checked
  with apt-cache): LibreOffice Writer, Calc, Impress; Haruna; Elisa;
  KCalc; cups, plasma-print-manager, cups-filters, gutenprint-cups,
  hplip; Skanlite with sane-backends-drivers-scanners; Kamoso;
  KDE Connect; Plasma System Monitor; Liberation Sans/Serif/Mono,
  Carlito, Noto Serif. image/generated/kde.rpm.list regenerated
  (`PROFILES=kde image/generate-lists.sh`): exactly those 21 added, the
  25 before unchanged. Installed like the rest of the list
  (--setopt=install_weak_deps=False), and the list is now `rpm -q`'d
  after the install.
- **KDE Connect's ports: closed.** From 0.1.82 the desktop stage
  opened them (`--add-service=kdeconnect`, 1714-1764 TCP and UDP)
  wherever kdeconnectd was installed, so adding KDE Connect would have
  opened 102 ports on every KDE machine. That step now opens nothing
  and fails the build if kdeconnect is open. Checked in the built
  image: kdeconnectd installed; firewalld carries the kdeconnect
  service definition (its own file); public zone (the default) has
  dhcpv6-client mdns samba-client only. To use KDE Connect a person
  runs `sudo firewall-cmd --permanent --zone=public
  --add-service=kdeconnect && sudo firewall-cmd --reload`.
- Shop: Deja Dup (org.gnome.DejaDup) and Noto Sans CJK added to Home's
  picks, not to the image. The catalogue reader skipped every font
  ("the Shop lists apps"); it now lets that one font through by name.
- Java: LibreOffice requires java-25-openjdk-headless (237 MB; hard
  dependency of libreoffice-ure), now in the KDE image.
- **Built here** (desktop stage, NEXUS_PROFILE=kde, under
  systemd-inhibit; log image-kde-0.2.19-20261127-133542.log): exit 0;
  "Redistribution: Fedora packages only"; all 21 rpm -q'd. **Size:**
  1,321 packages, 4.94 GB installed (published 0.2.14: 1,148, 4.00
  GB); local image 6.58 GB (published 5.52 GB). A first attempt hung
  for hours on one Fedora mirror download while the laptop slept.
- Tests: `EverydayTools` extended (the 21 required and in the
  generated list, the list rpm -q'd, kdeconnect never added, the build
  refusing it open); self-test 15 planted breaks, all caught.
  `CatalogueTest.NotoCjkIsTheOneFontTheShopLists`. ctest 863: 858
  passed, 5 skipped, 0 failed (ctest-0.2.19-20261127-085727.log).
- **Needs real hardware:** printing to a real printer, scanning, the
  webcam in Kamoso, KDE Connect pairing after opening the ports, the
  Shop installing Noto CJK and Deja Dup.

**Patch 147 (0.2.18): Xournal++ from Flathub, git-core for git.** By Claude, 26 Nov.
- the maintainer's decision on the step-4 report: the all-add-ons plan layered
  391 packages on the KDE image, 186 of them because Fedora's
  `xournalpp` recommends `texlive-latex-bin` (all of texlive, ruby,
  ~40 perl), and 63 perl packages because of the full `git`.
- school.profile: `pdf-annotator=com.github.xournalpp.xournalpp` under
  Flatpak, so setup installs it through `nexus app install` like
  GeoGebra. development.profile asks for `version-control` instead of
  `git`: `git-core` in rpm.aliases, `git` in dpkg.aliases. An alias
  named `git` would not have worked: a real package with the asked-for
  name always wins over the alias (core/src/alias.cpp); the first test
  run showed exactly that.
- **Re-measured** in a throwaway container of the KDE image (0.2.14,
  ghcr, built 26 Nov) with `nexus setup gaming,media,development,school,
  cybersecurity,vpn --commands` and dnf's dry run with weak
  dependencies (what rpm-ostree layers): **391 -> 182 packages**
  (without weak deps 238 -> 156); texlive 66 -> 0, ruby 14 -> 0, perl
  107 -> 0; RPM items 27 -> 25, Flatpaks 6 -> 7. (The earlier 393 was
  the 0.2.10 image and counted 2 upgrades.) git is no longer asked for
  on the image: git-core is already there.
- On plain fedora:44 (neither git nor git-core installed; zchunk added
  so dnf's lists could be read) setup now plans `git-core`. Checked.
- Test (new): `AddOnChoicesTest` (2): school takes Xournal++ from
  Flathub; development does not ask for `git` by name, and
  `version-control` is git-core on Fedora, git on Debian. ctest 862:
  857 passed, 5 skipped, 0 failed (ctest-0.2.18-20261126-171526.log).
- **Test needed** on the Acer: `sudo nexus setup school --apply`
  installs the Xournal++ Flatpak and shows its permissions.

**Patch 146 (0.2.17): `-y` is the same as `--yes`.** By Claude, 26 Nov.
- Only `--yes` was read. `-y`, which dnf and apt both take, fell through
  as a plain word: `nexus setup gaming -y` said "Unknown profile: -y"
  (checked on this machine before the change).
- Now `-y` is read wherever `--yes` is (one place, cli/src/main.cpp,
  for every command that takes it: install, remove, setup, update, app,
  dualboot, language, container). No command passes its words on to
  another program, so `-y` cannot mean something else anywhere
  (checked).
- `nexus --help`: `[--yes | -y]` on install, remove and setup, and an
  Options line for `--yes, -y` saying what it answers and that an
  install that would also remove, replace or downgrade is refused under
  it.
- Test (new ctest `YesShortFlag`, tests/yes-short-flag-check.sh): help
  lists both; `nexus setup gaming -y` and `nexus install make -y` say
  exactly what the `--yes` forms say. **Checked that it fails on the old
  behaviour** (built from 0.2.16's main.cpp: 5 failures, setup exit 1
  vs 0). ctest 860: 855 passed, 5 skipped, 0 failed
  (ctest-0.2.17-20261126-152634.log).

**Patch 145 (0.2.16): on the image, setup layers every package in one rpm-ostree transaction.** By Claude, 26 Nov.
- Release blocker, from the Acer, 26 Nov: `sudo nexus setup <every
  add-on> --apply` on the image ran a full install per item, each its
  own rpm-ostree transaction. Every one recomputed and printed the
  whole layer (423 packages) and asked again: about 30 identical walls
  of text and 30 yes prompts, over an hour.
- Now, on an image-based system, setup collects every package into ONE
  transaction (`commandInstallLayered`, cli/src/install.cpp): Nexus's
  plan for all of them together, one dnf dry run, one `rpm-ostree
  install --dry-run` with every name, the same decideInstall rule
  (now also for a list: the package manager's plan must contain every
  name asked for), one list shown (rpm-ostree's additions beyond dnf's
  plan marked `+` rather than listed twice), one question, one
  `rpm-ostree install --idempotent --allow-inactive a b c ...`, one
  line in `nexus history`. The up-front "Install N things?" question is
  not asked on the image, so the packages are asked about once. All or
  nothing: rpm-ostree writes one deployment either way.
- Flatpaks stay one at a time through `nexus app install`, each with
  its own permissions and its own yes. A machine that is not
  image-based is unchanged: one package at a time, as before.
- `--commands` on the image prints the one rpm-ostree line.
- The decision of what runs as which transaction is `planSetupSteps`
  (system/plan_apply), so it is tested on its own.
- Tests (3 new): `SetupLayersEveryPackageInOneTransactionOnTheImage`
  (30 packages and 2 Flatpaks: one Layer step with all 30, then the 2
  Flatpaks; not image-based: 32 steps). **Checked that it fails on the
  old behaviour:** with the planner made to do one step per package on
  the image, it failed (32 steps, 0 rpm-ostree transactions); restored,
  it passes. `TheCombinedLayerPlanAsksRpmOstreeOnceWithEveryName`
  (stand-in rpm-ostree: called once with `install --dry-run
  --idempotent --allow-inactive git make cmake libstdc++`; a hostile
  name starts nothing). `ACombinedPlanMustContainEveryNameAskedFor`.
  ctest 859: 854 passed, 5 skipped (need `rpm` or root), 0 failed
  (ctest-0.2.16-20261126-151358.log).
- **Test needed** on the Acer (needs rpm-ostree, cannot run here):
  `sudo nexus setup <all add-ons> --apply` shows one plan and asks
  once for the packages, then once per Flatpak; `rpm-ostree status`
  shows one new deployment; `nexus history` one setup line.

**Patch 144 (0.2.15): rsync, parted, KDE Partition Manager, Print Screen that just works, a readable prompt.** By Claude, 26 Nov.
- Found on the Acer, 25 Nov, each a dead end: `rsync: command not
  found` (a copy from the Acer to the Asus), `sudo: parted: command not
  found`, five terminal commands to wipe a USB stick, Print Screen
  asking for a region, an "accept" and "Save As" and copying nothing,
  and Fedora's colourless `[user@host dir]$`.
- rsync and parted: installed in the `os` stage (both editions) and
  checked with `rpm -q`; 3.6 MB. Neither is in Fedora's bootc base or
  in the 0.2.10 image (checked).
- KDE Partition Manager: a `disk-manager` capability in kde.profile,
  preferring kde-partitionmanager (Fedora's name; Debian and Arch:
  partitionmanager, all checked 26 Nov; GNOME Disks after it), and
  image/generated/kde.rpm.list regenerated (`PROFILES=kde
  image/generate-lists.sh` on a fresh base build: 80,148 packages from 8
  repositories, 26 in the list; the one change is
  `kde-partitionmanager # disk-manager`, the other 25 as before).
- Spectacle: /etc/xdg/spectaclerc with keys from Spectacle 6.8.3's own
  spectacle.kcfg: launchAction=TakeFullscreenScreenshot,
  autoSaveImage=true, clipboardGroup=PostScreenshotCopyImage,
  imageSaveLocation ~/Pictures/Screenshots. Tried in a fedora:44
  container under Xvfb as an ordinary user: plain `spectacle` (what
  Print Screen runs) took the whole screen with nothing to answer,
  saved to ~/Pictures/Screenshots and put the image on the clipboard;
  a ~/.config/spectaclerc of the person's own wins key by key
  (kreadconfig6). **Its window still opens**, showing the shot:
  avoiding it means changing what Print Screen runs to background mode
  (`spectacle -b`), which in the same test saved but did not copy.
  the maintainer's choice (26 Nov): keep it so, the window opens.
- Prompt: /etc/profile.d/nexus-prompt.sh, the maintainer's prompt byte for byte,
  for interactive bash only and only while PS1 is still Fedora's or
  bash's default. In a fedora:44 container with Fedora's /etc/bashrc
  and a new user's ~/.bashrc: the terminal's non-login shell and a
  login shell both get it; a PS1 in ~/.bashrc wins in both. The `❯`:
  Fedora's default monospace (Noto Sans Mono) lacks it, Hack and
  Adwaita Mono in the image have it, Konsole falls back to them.
  **Readability, measured** against Konsole 26.08.3's own colour
  schemes (contrast ratio, 3:1 is the usual floor for bold text):
  Breeze, the default, 6.3 / 5.0 / 7.4 (cyan / blue / green); on
  BlackOnWhite cyan 2.6 and green 2.8, their bright variants 1.2 and
  1.3; SolarizedLight 2.9 / 3.4 / 3.0. Readable on the default dark
  scheme, not on the light ones. The maintainer's choice (26 Nov): keep the
  prompt as it is.
- Tests: ctest `Prompt` (Fedora's and bash's default replaced, a
  person's PS1 kept, scripts and sh left alone, ~/.bashrc wins;
  planted breaks caught), `EverydayTools` and `EverydayToolsSelfTest`
  (rsync and parted installed and checked, both files copied in, the
  Spectacle keys, disk-manager required and resolved, Partition Manager
  in the generated list; 7 planted removals caught). The image's `base`
  stage was built here from this tree (log kept:
  ~/Documents/nexus-test-logs/image-base-0.2.15-20261126-100906.log):
  the firmware step installed and rpm -q'd all 15, rsync and parted
  installed and checked. The desktop stages were not built here.
  ctest 856 of 856 with no failure (ctest-0.2.15-20261126-102350.log).
- **Needs real hardware:** on the Acer with Preview 4: Print Screen
  (Wayland, with Klipper), the prompt in Konsole on light and dark
  schemes, Partition Manager wiping a USB stick, `rsync` and `parted`.

**Patch 143 (0.2.14): `nexus doctor` names a network card with no driver.** By Claude, 26 Nov.
- The Acer's missing Wi-Fi took an hour to find (25 Nov). Now doctor
  reads `lspci -D -nnk`, and for a network controller (class 0200 or
  0280) with no "Kernel driver in use" reads the kernel log
  (`journalctl -k -b -o cat`) for that card's address. It reports a
  Problem: "Wi-Fi card Intel Wi-Fi 6E AX211 160MHz has no driver: the
  firmware file iwlwifi-so-a0-gf-a0-89 is missing", with
  `try: dnf repoquery --whatprovides '/usr/lib/firmware/*iwlwifi-so-a0-gf-a0-89*'
  (names the package; then: sudo nexus install <package> --apply)` --
  the Nexus way, not rpm-ostree by hand (the maintainer, 26 Nov). When no
  network card has its driver, two lines more: the command needs the
  internet, so get online first (USB tethering from a phone, or an
  Ethernet cable or USB Ethernet adapter), as the maintainer did on the Acer.
  Without the log: it says so and suggests
  `sudo journalctl -k -b | grep -i firmware`. Cards with their driver:
  one ok line. Both programs run through runProgram (argument vector).
- The name comes from the driver's "Detected ..." line when there is
  one: Pop!_OS's PCI list calls the subsystem only "Device [8086:0094]".
- Found while checking: the brief's `--whatprovides '*<file>*'` finds
  nothing in dnf5; a pattern must start with "/" to search file lists
  (fedora:44 container: the "/" form names iwlwifi-mvm-firmware,
  realtek-firmware for rtw89/..., brcmfmac-firmware). dnf cannot tell
  offline either (its cache has no file lists), so the online command
  is suggested and nothing is looked up.
- Text from the log reaches the screen through printable(), and a
  command only for a plain file name (letters, digits, . _ - + /, no
  "..", no leading / or -).
- Pure parsing in `system/network_firmware.cpp`. Tests
  `NetworkFirmwareTest.*` (6): the Acer's real lspci under Pop!_OS
  (working), the same without the driver line, the kernel log word for
  word from the brief, a Realtek/Broadcom failed load, a card with no
  log line, other cards' lines, hostile names. ctest `DoctorNetworkCard`
  runs `nexus doctor` with stand-in lspci and journalctl: broken and the
  only card (get online first is said; nexus install, not rpm-ostree),
  log unreadable, broken beside a working Ethernet card (get online is
  not said), working. With the check taken out it failed all its
  assertions; with only the get-online lines taken out, that one. On
  this machine (the Acer, Pop!_OS) doctor says "[ ok ] Network cards
  1 card, with its driver." ctest 853 of 853 with no failure.
- Test logs are now kept (the maintainer, 26 Nov): every ctest run writes
  `--output-log` to ~/Documents/nexus-test-logs/ctest-<version>-<time>.log
  (outside the repo). This one: ctest-0.2.14-20261126-094601.log.
- **Needs real hardware:** on a Nexus machine without the firmware
  (remove iwlwifi-mvm-firmware from a test install, or a Preview 3
  install on the Acer before updating), `nexus doctor` names it.

**Patch 142 (0.2.13): Intel Wi-Fi, Bluetooth and sound firmware in the image.** By Claude, 25 Nov.
- The Acer (Intel AX211, 8086:51f1): no Wi-Fi on a fresh Preview 3
  install; the kernel needed iwlwifi-so-a0-gf-a0-89.ucode and had none.
  `sudo rpm-ostree install iwlwifi-mvm-firmware` and a reboot fixed it
  there (confirmed by the maintainer).
- Checked, not assumed (25 Nov): all twelve candidates exist in Fedora
  44 (20261019-1.fc44, updates) and hold what their names say; the
  Acer's file is in iwlwifi-mvm-firmware. Fedora's bootc base, and so
  the published 0.2.10 image, already has nine of them (Realtek,
  MediaTek, Atheros, Broadcom Wi-Fi; AMD, Intel, NVIDIA graphics;
  Intel, Cirrus sound) but none of Intel's Wi-Fi: linux-firmware only
  recommends the split packages.
- Added in the `os` stage (both editions), from Fedora only:
  iwlwifi-mvm, iwlwifi-mld (Wi-Fi 7), iwlbluetooth, iwlwifi-dvm,
  iwlegacy, and alsa-sof-firmware (sound on recent Intel laptops,
  the maintainer's choice, 26 Nov). mld and bluetooth are hard requirements of
  mvm. The step ends with `rpm -q` for these six and the nine from the
  base, so a build without one fails.
- Size: on fedora-bootc:44 this step takes /usr/lib/firmware from 311
  to 425 MiB (+114 MiB; the files are already xz-compressed, so the
  image and ISO grow by about that).
- Tests: ctest `FirmwareInImage` (fails if a name leaves the install or
  the rpm -q) and `FirmwareInImageSelfTest` (a copy without
  iwlwifi-mvm-firmware in each place must fail). The firmware step cut
  from the Containerfile was built on quay.io/fedora/fedora-bootc:44
  here: passed, all 15 rpm -q, the Acer's file present. The whole image
  was not built here (the weekly workflow does). ctest 846 of 846 with
  no failure. One earlier full run failed `NoApplyChangesNothing`; its
  output was overwritten before it was read, so why is not known. It
  passed alone right after and in the next full run (see the "Later"
  note under Next).
- **Needs real hardware:** a fresh install on the Acer has Wi-Fi with
  no extra step (Preview 4 checklist).

**Patch 141 (0.2.12): setup sees every repository, or says which it cannot.** By Claude, 25 Nov.
- The Acer (fresh Preview 3, updated to 0.2.10): `nexus setup` with
  every add-on said "Satisfied: 9 of 44" and "nothing available
  provides this" for git, make, cmake, ninja-build and 14 more, all in
  Fedora 44. Root cause: Nexus reads the package lists from dnf's cache
  (/var/cache/libdnf5, one folder per repository) and took whatever it
  found there for all of them. It fetched lists (`dnf makecache`) only
  when the cache was completely empty, and a repository with no list
  was skipped without a word. Every package found on the Acer is in
  `updates`; every one missed is in `fedora`, or needs something that
  is only there (git needs perl(Getopt::Long), gcc-c++ needs make,
  LibreOffice needs libwpg): checked one by one in a fedora:44
  container. So the Acer's cache almost certainly held `updates` and
  not `fedora`. Why it did is not known (an interrupted download is
  the likeliest); `ls /var/cache/libdnf5` on the Acer will show.
- Now: Nexus asks dnf which repositories are on (`dnf repo list
  --enabled --json`, offline, its log in a scratch folder so a read
  writes nothing in home or /var/log) and checks each has its list.
  As root, for setup/install/options/source, any missing list is
  fetched (dnf makecache, now through runProgram, not a shell), then
  checked again. Still missing, or not root: it names the repository
  and says what to run. setup's `[missing]` line then says "not in the
  lists Nexus could read; the list of fedora is not downloaded", never
  "nothing available provides this"; `nexus install make` no longer
  says "No package named make"; `nexus what-provides` points to
  `nexus options`.
- Also found: dnf skips a repository marked skip_if_unavailable that it
  cannot reach (fedora-cisco-openh264) and still reports success; Nexus
  then says it could not be downloaded. fedora and updates are not
  skippable: a failed download of either fails makecache.
- Tests: `RpmRepoTest.ACacheFolderNamesItsRepository`,
  `…DnfsListOfEnabledRepositoriesIsRead` (dnf 5.4.8's real answer),
  `…AnEnabledRepositoryWithoutAListInTheCacheIsNamed`; ctest
  `SetupMissingLists` (stand-in dnf and rpm, a cache with `updates`
  only): fails on 0.2.11 with the Acer's exact output, passes now.
  ctest 844 of 844 with no failure; shell-quoting check passed.
- Checked in a fedora:44 container with the real dnf 5.4.8 and this
  build: as root with `fedora`'s folder removed, setup fetched it and
  found all 9 of development; as an ordinary user it named `fedora`,
  offered what it could read, and wrote nothing outside /tmp.
- **Needs real hardware:** on the Acer, first `ls /var/cache/libdnf5`
  (to see what was missing), then `sudo nexus setup` with every add-on.

**Patch 140 (0.2.11): the records catch up.** By Claude, 25 Nov.
- Redone after this machine was reinstalled (the first 0.2.11 was never
  pushed and was lost). No code changed.
- Security ledger item 2 (R4-H1) said the signing run "has not run yet"
  though it was already marked closed: Weekly image #111 (20 Nov) ran the
  guard step in both sign jobs after the `release` approval, and it
  passed. The text and the Round 4 table now say so.
- Dates and version at the top of HANDOFF.md and the ledger brought up
  to date.
- Verified on the reinstalled machine (Pop!_OS): build, and ctest 840
  of 840 with no failure (835 passed, 5 skipped: the two
  `RpmVersionFuzzTest` need `rpm`; `PlanApplyTest.DnfAndApt...`,
  `ServerBackup`, `UpdateTrust` need root in a throwaway machine).
  `tools/check-shell-quoting.py` passed. A first run failed
  `NoApplyChangesNothing`: a Proton VPN install through PackageKit
  created `/etc/lighttpd` while it watched; alone afterwards, and in a
  second full run, it passed. Nothing to check on real hardware.

**Patch 139 (0.2.10): Fedora's screenshots show again.** By Claude, 22 Nov.
- The Asus's catalogues (22 Nov): 48,577 screenshots on
  https://dl.flathub.org, 12,102 on http://dl.fedoraproject.org, about
  1,200 on upstream hosts. Plain http was dropped in 0.1.84, so no
  Fedora screenshot showed; `screenshotUrl` asks that server over https.
  Upstream hosts stay left out (they would learn who looked).

**Patch 138 (0.2.9): the outside audit's NX-03, S-3, S-4.** By Claude, 22 Nov.
- NX-03: `copySiteTree` opens the site the way the person would reach it
  (`openAsReader`): realpath once, then / to the folder one openat at a
  time with O_NOFOLLOW, search right on each folder, read on the last.
  A site inside a closed home is refused, saying which folder.
- S-3: the Shop's copy-command only for a valid package name or Flatpak
  id; no command row otherwise.
- S-4: screenshots only from dl.flathub.org, flathub.org,
  dl.fedoraproject.org (`screenshotHostAllowed`).
- S-5 stays open: deciding needs a look at what cosign records.
- Not verified here: the hosts in the real catalogues (Asus).

**Patch 137 (0.2.8): app updates that gain permissions wait for a yes (audit NX-02).** By Claude, 20 Nov.
- `nexus update` reads each app's installed and offered metadata and
  compares them (`comparePermissions`, through the 0.2.6 check). New
  permissions are listed under the app; one that needs a yes, or
  metadata that cannot be read, holds it. A terminal asks a typed `yes`
  per held app; `--yes` (the Shop) leaves held apps and says so; the
  Updates page shows why, and the update dialog counts them.
- `--lines`: `app <id> <version> <held why>` (fourth field; empty or
  missing = goes ahead).
- With something held, `flatpak update` is given the other apps' ids,
  so runtimes not needed by them wait for the next update.
- Ledger: item 2 closed (run #111), item 7's website part verified on the
  Asus, item 17 closed in code.
- Not verified here: flatpak commands (no flatpak), the Shop page.

**Patch 136 (0.2.7): servers no longer run as root on the host.** By Claude, 19 Nov.
- On the Asus, `podman top nexus-website user huser` gave root/root: the
  Quadlets had no hardening at all (ledger item 7, audit S-1).
- `hardenQuadlet` (system/src/server.cpp), used by both generators and
  by refresh: `UserNS=auto`, `NoNewPrivileges=true`, `/data` volumes
  `:Z,U`; the website also drops every capability but
  NET_BIND_SERVICE, is read-only, tmpfs for /config (and /data with no
  domain).
- UserNS=auto needs "containers" lines in /etc/subuid and /etc/subgid;
  Fedora writes none and the Asus had none. The image cannot add them
  (/etc keeps the machine's changed file), so server add/refresh append
  them in place; an overlapping range is refused and said.
- `sudo nexus server refresh <name> --apply`: rewrites a pre-0.2.7
  Quadlet, restarts, checks it is still active after 5 s, and otherwise
  puts the old one back and restarts it. `nexus server` names servers
  still running as root.
- /var/lib/nexus/servers is 0700; a --domain website gets its caddy
  folder (audit S-2).
- Not verified here (no podman): all of it. First test: refresh the
  Asus's website.

**Patch 135 (0.2.6): the outside audit's NX-01, NX-04, NX-05.** By Claude, 18 Nov.
- NX-01: `parseFlatpakPermissions` defaults to needing a yes. Ordinary:
  the user folders, a plain folder of the app's own in home, reading a
  named place, caches and runtime sockets. Needs a yes: secrets (even
  read), anything that starts programs (autostart, ~/.local/bin, .desktop
  files, shell and login scripts, KDE env), dconf, the whole of
  xdg-config/xdg-data, hidden places in home and anything outside it when
  written, raw input devices. Every session-bus name is listed (only four
  were); systemd1, Flatpak, desktop shells, keyrings and wildcards need a
  yes. Apps that asked for these now show "!" and need a typed yes.
- NX-04: the origin's repository must start with Nexus's scope.
- NX-05: `nexus container` and `nexus cyber export` never put a name the
  system already has, or sudo/su/ssh/gpg/nexus/shells, in ~/.local/bin.
- Ledger: section 12 (the audit), open items 17 to 20 (NX-02, NX-03,
  S-1, S-2..S-5). NX-02 is next.
- Not verified here: the Shop's dialog with the new marks (Asus).

**Patch 134 (0.2.5): doctor says when the hardware clock has stopped.**
By Claude, 18 Nov.
- The Asus's hardware clock is stopped: /sys/class/rtc/rtc0/time read
  19:19:14 twice, 5 s apart, and `hwclock --show` timed out waiting for
  its tick. Linux measures time asleep with it, so each sleep is lost
  whole (asleep 14:32 to 20:14, woke at 14:32; chrony stepped 20422 s
  when a server answered, about 6 minutes after waking). A hardware or
  firmware fault, not a setting.
- doctor reads /sys/class/rtc/rtc0/since_epoch twice, 1.2 s apart
  (`rtcIsRunning`), and reports a stopped clock as a Problem with what
  it causes and what to check (firmware setup clock, firmware update,
  CMOS battery). doctor waits 1.2 s only where a hardware clock exists.
- Not verified here (the build box has no /dev/rtc0): the doctor line on
  the Asus.

**Patch 133 (0.2.4): `nexus help` names every command; the clock is
checked properly and re-checked after sleep.** By Claude, 18 Nov.
- `nexus help` (= `nexus guide`) named 15 of the 40 commands. Now all,
  grouped by task: security (+ harden, secure-boot, vpn), apps from
  Flathub (+ permissions), languages, rollback/rebase/notify, profiles,
  games, servers, dual boot, dev, cyber (+ --isolated), and the
  inspection commands. ctest `HelpListsEveryCommand` reads the command
  list from main.cpp, so a command added there and not to the guide
  fails. `nexus --help` gains app permissions, security harden and
  --isolated.
- doctor's Clock line: the Asus (18 Nov), left on for days, ran hours
  behind while doctor said "Right" -- network time "on" was taken as
  right. Now: a Warning when no time server has answered 10 minutes
  after start (`chronyFollowsServer`: chrony's Leap status), and a
  Warning when the system clock is right but the hardware clock is
  more than 2 minutes off (/sys/class/rtc/rtc0/since_epoch, no root
  needed; usually a weak CMOS battery). The Asus's hardware clock was
  4 h 28 min behind at one start.
- Image: /usr/lib/systemd/system-sleep/nexus-clock-resume runs
  `chronyc burst 4/4` after every resume, so the clock is set straight
  at the first answer rather than at chrony's next check.
- Not verified here: the resume hook (needs real hardware: sleep the
  Asus, wake it, `journalctl -b | grep -iE "stepped|wrong by"`), and
  the image-only help text (needs /run/ostree-booted).

**Patch 132 (0.2.3): an isolated Kali toolbox; ptrace and kexec in the
hardening tier; kernel lockdown reported.** By Claude, 17 Nov.
- `nexus cyber create|shell|run|remove ... --isolated`: a plain rootless
  podman container, `nexus-cyber-isolated`, seeing only
  ~/.local/share/nexus-cyber-isolated/work as /work; `--network=pasta`
  said explicitly (not left to containers.conf), `no-new-privileges`,
  no devices, no export (refused, with why). The ordinary toolbox is
  unchanged: distrobox mounts the home and /run/host whatever --home
  says (its own manual), so `--home` was not the fix an outside review
  suggested. `--isolated --root` is refused. `nexus cyber` shows both
  boxes. All podman calls are argument vectors.
- `nexus security harden`: + `kernel.yama.ptrace_scope = 1` (Fedora ships
  0; the cost, gdb -p/strace -p need sudo, is in the preview line) and
  `kernel.kexec_load_disabled = 1`. The maintainer chose this on 17 Nov
  over the earlier rule "nothing anyone would notice". User namespaces
  stay out.
- `nexus security`: "Kernel lockdown" line, reported only
  (`parseLockdown`); setting it would refuse unsigned drivers.
- Ledger: item 2 (GitHub's real answer passes the check), new 15
  (Partly) and 16 (Closed, opt-in).
- Asus: `nexus cyber create small --isolated --apply`, then
  `nexus cyber run --isolated ls /` and `nexus cyber shell --isolated`
  (inside: `ls /var/home` must fail, `ls /work` works);
  `nexus security` (lockdown line); `sudo nexus security harden` (preview
  lists ptrace_scope with its cost).

**Patch 131 (0.2.2): the signing key's guard (ledger item 2, R4-H1);
Nexus's own firewall changes without --reload (item 13).** By Claude.
- `sign` job, first step after checkout: GitHub's API is asked how the
  `release` environment is protected (`actions: read` for that), and
  `tools/check-release-environment.py` stops the job unless it has a
  required reviewer. Before, a lost reviewer rule would have meant
  signing without asking. A missing deployment branch policy is a
  warning, not a stop. The checkout moved to the top (it was behind
  "Anything to sign?"), so the check runs every time.
- `tools/check-workflow-secrets.py`: a `COSIGN_` secret only in a job
  that runs in `release`, only after that check; never workflow-wide,
  never `secrets: inherit` or `toJSON(secrets)`. Text, by indentation;
  no YAML library. ctest `ReleaseGuard` (tests/release-guard-check.sh):
  12 answers judged, the real workflows pass, 7 planted breaks fail
  (each checked to fail for the reason it plants).
- Item 13: `firewallChanges(change)` gives the saved and the running
  change; server add/remove/cockpit use it and reload nothing. If the
  running firewall refuses, that is said and the rule applies from its
  next start. `check-shell-quoting.py` fails on `"--reload"` in Nexus's
  code. Test `SecurityAuditTest.NexussOwnFirewallChangesReloadNothing`.
- Also: tests/history-labels-check.sh reads doctor's blocks from one
  `[ .. ]` line to the next (review of 129: a machine with a real
  interrupted change made it fail). Folded into 129 as delivered.
- Ledger: item 2 Test needed (closed after the next signing run passes
  the step); 13 Closed; new item 14, the maintainer's accounts (FIDO2
  keys, GitHub audit), from two outside threat reviews.
- Not verified here: the step on GitHub itself (it runs at the next
  workflow), and firewalld's answers (T12).

**Patch 130 (0.2.1): ledger item 4, first batch: no shell in the five
files that run most as root.** 814 tests. By Fable; notes as for 129.
- `runProgram(argv, ProgramOptions)` (system/process.hpp): everything
  a command line for /bin/sh said with `2>&1`, `2>/dev/null`,
  `> /dev/null`, `VAR=value command` and `timeout N`, without a shell.
  Options: input (or the caller's own stdin), where the output goes
  (collected, dropped, the terminal), where errors go (dropped, with
  the output, on their own, the terminal), the plain locale (on, as
  runCommand had it), extra variables, a time limit (SIGTERM, then
  SIGKILL; exit 124), and "Ctrl-C belongs to the program" for work
  handed over in the foreground (what std::system did).
  Shorthands: `mergedErrors()`, `shownErrors()`, `nothingKept()`,
  `handedOver(plainLocale)`; `firstLines(text, n)` is `| head -n`.
- A program that cannot be started is exit code 127 (not there) or 126
  (not runnable), never 0, and says so where the shell's "not found"
  line was. The old two-argument `runProgram` goes through the same
  code and keeps its behaviour (the caller's locale, input by pipe).
- Moved, 44 `runCommand` and 6 `std::system` calls: plan_apply.cpp (4:
  apt-get, dnf, rpm-ostree install and uninstall), server.cpp (16 + 2),
  dualboot.cpp (7 + 1), update.cpp (8 + 3), language.cpp (9). No call
  in them needed a shell; none is left. The hand-written `quoted()` in
  update.cpp is gone with its use.
- Behaviour is meant to be the same, and was compared: every read-only
  command, 0.2.0 against 0.2.1, as uid 65534 and as root (77 of 77
  the same, tools/compare-outputs.sh); and the --apply paths in a
  throwaway container with stand-in tools that write down their
  arguments, their locale and where their three streams lead (48
  commands, 171 calls, the same; the files nexus wrote and the history
  too). One difference, on purpose: see ledger section 11, note 7.
- tools/check-shell-quoting.py: the five files are in `MOVED`; any
  `runCommand(`, `std::system(`, `popen(` or `runProgram({"sh", ...})`
  in them fails ctest `ShellQuoting` unless it is in `SHELL_ON_PURPOSE`
  with a reason (empty today). Their old allowances are gone.
- Ledger: item 4 is Partly, with what is left by file. Root calls that
  still go through sh: rollback.cpp, security.cpp (sysctl),
  install.cpp, setup.cpp, gaming.cpp, vpn.cpp, main.cpp; and
  `commandExists` everywhere.
- Tests: 14 for the options (output over 64 KiB every way, a program
  that exits while input is written, killed, missing, an empty
  argument, quotes, `$`, backticks, newlines, the standard streams
  closed, the time limit, Ctrl-C handed over, no descriptor left
  open), 3 for the package tools with stand-ins (one needs root and
  is skipped otherwise).
- Not verified here: the real rpm-ostree, dnf, firewalld, podman,
  systemd, GRUB. On the Asus: read-only commands before and after the
  update should print the same; the list is in the notes.

**Patch 129 (0.2.0): ledger items 8, 9, 10, 11 (round-4 L2, round-1 I3,
USB disks in dual boot, firewall reloads).** 797 tests. By Fable; its
notes (NOTES-129-130.md) came with the patch and are not in the
repository.
- The version is 0.2.0. `compareDotted` and `updateTookEffect` compare
  part by part as numbers; two tests now say so for this step and the
  next (0.2.0 > 0.1.99, 0.1.100 > 0.1.99, and back is "older").
- I3, history: every record carries the log it was read from
  (`TransactionSource`: Machine, Own, Unknown); the file is never asked.
  `nexus history` and the Shop mark rows from the person's own log
  "(your own log)" and say under the list what that means; such a row
  shows the outcome it states and is never turned into "applied" by
  what the machine runs now (the Shop: never the green chip). Log text
  goes through printable(). `readAllTransactions` has two callers,
  history.cpp and the Shop; nothing else read both logs.
- I3, doctor: "Changes ... started and never finished" counts root's
  log only. Before, it read the log of whoever asked: without sudo that
  was the person's own file, and a change root left half-done was not
  looked for at all. The person's own log has a line of its own, marked
  [ ? ], which does not move the verdict.
- R4-L2, "Starts by itself": also .socket and .path units, `*.d`
  drop-ins, `*.wants`/`.requires` links, ~/.local/share/systemd/user,
  autostart-scripts, plasma-workspace/env and shutdown, environment.d;
  shell and login files are named ("runs in every new shell or at
  login"), not judged. Names only, 500 a folder at most; a folder that
  is a link leading out of the home is not read, and said. Up to 40
  names shown (was 6 and "..."). The last two lines always say what was
  not looked at: the whole system's services and autostart, cron and
  at, other accounts.
- Dual boot: lsblk is asked for RM and TRAN. A disk that is USB,
  removable, or an SD card is not looked into, and nothing on it
  reaches the boot menu, unless named: `nexus dualboot --disk /dev/sda`
  (also with add and <number>). The disk Nexus runs from is always
  looked at. What was left out is said, with the command to include it;
  so is an lsblk that gives no RM. An SD card in a built-in slot looks
  like soldered storage to lsblk (mmc, not removable); the kernel's
  word for the card (/sys/block/<name>/device/type: SD or MMC) tells
  them apart. `add` now says when it takes an entry out because its
  system was not found.
- Firewall: the audit's suggested commands make the change twice,
  saved and running (`--permanent ... && ...` without it), and reload
  nothing. The one `--reload` that is meant ("runs with other rules
  than it has saved") says what it drops and how to keep it instead
  (`--runtime-to-permanent`).
- Ledger: 8, 9, 10, 11 closed with their tests. New open item 13:
  `nexus server add | remove | cockpit --apply` run
  `firewall-cmd --reload` themselves (found while doing 11; not
  changed here). New T11, T12 for the Asus.
- Tests: 23 unit tests, ctest `HistoryLabels`
  (tests/history-labels-check.sh: fails on 0.1.99), two more command
  lines in the no-apply test (77), the `parseLsblk` fuzz target also
  runs the choice of disks (4.5M runs in 60 s).
- Not verified here, to check on the Asus: what lsblk prints for a
  real USB stick and SD card (the fixtures are written by hand);
  the firewall pair on a running firewalld; the Shop's History on a
  real screen (looked at offscreen only). Ledger T11 and T12; the exact
  commands are in the notes.

**Patch 128 (0.1.99): security ledger; round-4 L3, L6, L7, L8.** 773
tests.
- `docs/SECURITY-LEDGER.md`: every finding of rounds 1-5, the code
  review, Fable's notes and ChatGPT's list, each Closed / Partly / Open
  / Accepted / Test needed / Confirm, with its evidence (test name,
  patch, re-run by a later round, or the Asus) or the reason. Section 1
  is the open list in order. Linked from SECURITY.md. Rule: a patch
  that changes a status changes the ledger in the same patch.
- R4-L3: printable() also replaces the soft hyphen, U+2028/2029, the
  Hangul fillers, U+180E and the tag characters; the emoji selector
  stays.
- R4-L6: sizes over 1 EB and uptimes over a thousand years (and inf,
  nan) are clamped before the integer cast.
- R4-L7: `permissions: {}` at the top of fedora-version-check,
  security-watch and installer-iso; each job names its own (one job
  each, so nothing behaves differently).
- R4-L8: the network checker scans `gui/` (it looked for `shop/`).
- Duplicate `#include <vector>` in plan_apply.hpp removed.

**Patch 127 (0.1.98): round-5 audit L3, L4, L5; setup shows Flatpak
permissions; small items.** 770 tests.
- L3: a dnf row under a heading Nexus does not know, inside the
  transaction table, is an "unknown change" (shown, typed yes, refused
  under -y) instead of skipped; repositories loading, "Skipping
  packages", "Changing reason" and the summary are not changes. Same for
  an unknown "<Verb> N packages:" list from rpm-ostree. Replacements are
  matched by name AND architecture: "replacing glibc.i686" under an
  upgrade of glibc.x86_64 now shows as a replacement (dnf 4 and 5 forms).
- L4: packages layered earlier that rpm-ostree lists again are compared
  by version (rpm -q '%{NAME}.%{ARCH} %{EVR}' against its NEVRA, rpm's
  own order via compareRpmVersions): "137 layered earlier: 130 keep
  their version, 6 move to a newer one, 1 to an OLDER one", each move
  listed old -> new. Going back is a downgrade: typed yes. Same on
  `nexus remove` on the image.
- L5: when the list to confirm is longer than Nexus's own plan, the
  prompt is [y/N] and Enter is no.
- `nexus setup` lists each Flatpak's permissions in the plan and installs
  it through `nexus app install`: unread = not installed, broad = typed
  yes on the screen it runs on (setup's -y and the first-boot picker's
  --yes are not passed to that question), and it is now in history.
- dev.cpp says when exporting a command or reading a version fails
  (the three ignored std::system results; no compiler warning left).
- Shell-quoting linter: `unit` allowance 3 -> 1, and an allowance
  larger than its use now fails the check.
- The plan-check comment moved from the top of install.cpp to the call
  it describes. New fuzz target planParsers (1.4M runs, ASan/UBSan clean).
- To check on the Asus: `nexus install vlc` shows the version line for
  packages layered earlier, and the prompt is [y/N] (rpm-ostree's list
  is longer than dnf's); `nexus setup gaming` lists what Steam, Heroic,
  Lutris and ProtonUp-Qt can reach.
  Checked on the Asus 15 Nov: the version line ("137 keep their
  version") and the [y/N] prompt; the 56 packages rpm-ostree added were
  exactly the 56 confirmed. Setup's permission list checked with
  `nexus setup school` (GeoGebra: "your whole home folder" marked !);
  gaming showed none because its four Flatpaks are installed.

**Patch 126 (test and wording only, still 0.1.97):** the Asus showed
Flathub's real VLC metadata (15 Nov): the format is read right, but VLC
also talks to KDE's password store by name (org.kde.kwalletd,
org.kde.kwalletd5), which was not marked. It is now "your saved
passwords (KWallet)", broad. Test: VlcAsFlathubServesIt, with that
metadata as served.

**Patch 125 (0.1.97): Flatpak permissions before installing -- round-4 audit L4.**
`flatpak install --noninteractive` grants every permission an app's
metadata asks for, and neither `nexus app install` nor the Shop said
what they were.
- flatpak_permissions.{hpp,cpp}: Flathub's metadata
  (`flatpak remote-info --system --show-metadata flathub <id>`, read
  only) in plain words, broad first. Broad (marked !): host / host-os /
  host-etc, the whole home folder (also read-only), autostart / systemd
  / shell start files, absolute paths outside home written to, every
  device, session or system bus, SSH or GPG agent, talking to
  org.freedesktop.Flatpak (commands outside the sandbox), the keyring,
  the permission store, any system service.
- `nexus app install` shows the list in its preview. With --apply it is
  read again (Flathub is set up first only when it was missing);
  unreadable = not installed; a broad one needs a typed "yes" in a
  terminal, or --yes elsewhere -- asked before anything is changed.
  The history records what it was allowed beyond the usual.
- `nexus app permissions <id>`: lines for the Shop. The Shop's install
  dialog reads them without blocking the window ("IT CAN REACH", broad
  ones in the warning colour, the button turns red), and Install stays
  off until they are read; it then passes --yes.
- 4 unit tests, a fuzz target. 763 tests. The Shop dialog was checked
  offscreen with a stand-in flatpak (screenshot); not on the Asus.
- Not covered: `nexus setup` installs its own curated Flatpaks without
  this list (the media add-on's apps). Next to do if wanted.
- Not verified: the real `flatpak remote-info --show-metadata` output
  on the Asus (check: `flatpak remote-info --system --show-metadata
  flathub org.videolan.VLC`).

**Patch 124 (0.1.96): cli/src/main.cpp is one file per command area.**
- A move, nothing else. main.cpp (11,815 lines) is now main.cpp (the
  command line, 1,441 lines) and 25 files beside it: common, inspect,
  profile, install, remove, source, container, setup, app, language,
  summary, doctor, history, update, rollback, security, server,
  dualboot, gaming, gamecheck, cyber, dev, vpn, specs, guide. The
  largest is install.cpp (996 lines). cli/src/cli.hpp declares what
  more than one file uses: 65 of the 133 names, 38 of them the
  commands' own entry points. Everything else stays in an unnamed
  namespace in its file.
- The namespace is `nexus_cli`, not `nexus::cli`, on purpose. The code
  was written in an unnamed namespace at the top level; inside nexus::
  a plain `system`, `find` or `Version` would be looked up in nexus
  first, and the move would have changed what some names mean. With a
  top-level namespace the lookup is what it was. main() keeps its text
  and gets `using namespace nexus_cli;`.
- Done by a program, so that it can be checked by one. Every top-level
  piece (a definition with the comment above it) went to one file,
  unchanged, in its old order. Checked: all 134 pieces are found
  whole, once each; of the 10,383 lines with text in the old file only
  two are not in the new files, the two `}` that closed namespaces.
  With standard tools, from the commit of 124:
  `git show HEAD~1:cli/src/main.cpp | grep -v '^\s*$' | sort > /tmp/old`
  `cat cli/src/*.cpp cli/src/cli.hpp | grep -v '^\s*$' | sort > /tmp/new`
  `comm -23 /tmp/old /tmp/new` prints `}` twice and nothing else.
  Added: the namespace lines, `#include "cli.hpp"`, file-head comments
  and the declarations in cli.hpp (498 lines).
- Comments that sat above the wrong code went to the code they
  explain; no comment line was changed. The comments of services,
  largest, guide, source and vpn had been left in a stack above the
  `nexus specs` helpers when their functions moved down the file, the
  WireGuard one cut in two with `nexus specs` in the middle (it is one
  comment again, above commandVpn). Three section banners (language,
  gaming, rollback/rebase) whose first helper now lives in common.cpp
  or cli.hpp stay with their section.
- What the move itself needed, outside cli/: tools/check-shell-quoting.py
  read cli/src/main.cpp by name and would have gone on passing while
  reading almost nothing. It reads cli/src/*.cpp now, and each allowance
  went to the file its uses went to, same names, same numbers
  (counted by the linter's own rules: identical before and after).
  A value let through in server.cpp is no longer let through in any
  other file. cli/CMakeLists.txt lists the files.
- New: tools/compare-outputs.sh <old nexus> <new nexus>. Runs every
  command of tests/no-apply-changes-nothing.sh (list and stand-ins
  read out of that script) with both programs and compares output,
  exit code and which stand-in tools were called with which words.
  For the next change that must not change behaviour.
- Proof here (Ubuntu 24.04 container, g++ 13): 759 tests pass in the
  release build as root and as an ordinary user, and with ASan+UBSan;
  NoApplyChangesNothing passes in its full mode (strace). Old program
  (123's code, built as 0.1.96) against new: the 75 commands of the
  no-apply test identical as root and as a user; with 63 more
  read-only commands added (guide, solve, profile, image, options,
  errors and misspellings), 138 of 138 identical; `nexus` alone
  identical. The two programs import the same 99 C library functions.
- What is different, and is not behaviour: the program is 14% larger
  (3.36 -> 3.82 MB: each file carries its own copies of inlined
  library code); building all of the tool takes longer (17 s -> 33 s
  here, two jobs), a change in one command much shorter (17 s -> 2 s);
  a libstdc++ assertion, should one ever fire, names `nexus_cli::`
  where it said `{anonymous}::`.
- Noticed and NOT changed (for later):
  1. The linter allows `unit` three times; it is used once.
  2. dev.cpp (commandDev) ignores the result of std::system three
     times; the compiler warns (it did in main.cpp too).
  3. The comment that opens install.cpp ("Check a plan against the
     package manager's own engine...") describes plan checking, not
     the helpers under it.
  4. gUseRpmVersions and gAvailableLoaded are two globals main() sets
     and the commands read; they are visible in cli.hpp now.
  5. describeImage and the audit call ostree-remote-image: and plain
     ostree refs "not signature-checked"; those are checked by ostree's
     own keys. No Nexus image uses them.
  6. This file's own head still says "Version 0.1.85 (patches 1-111)".
- Not verified here: the Shop beyond compiling and linking (Qt 6.4.2;
  it includes nothing from cli/src), the image build, and the
  comparison on
  Fedora or Pop!_OS, where the commands read a real package database
  and print far more than in a container. On the Acer, before
  applying 124: `cp build/cli/nexus build/cli/nexus-before`; after
  building 124: `tools/compare-outputs.sh build/cli/nexus-before
  build/cli/nexus` must end "75 identical ... 0 different". On the
  Asus after the update: `nexus doctor`, `nexus`, `nexus history`,
  `nexus security`, `nexus update` read as they did on 0.1.95.

**Patch 123 (0.1.95): update trust -- round-4 audit M5, L9 and L1.**
- **M5, an old signed build is not an update.** Every image signed
  with the Nexus key verifies, however old, so whoever answers the
  machine's registry requests (or a mirror that is behind) could offer
  an outdated build as "the update". `nexus update` now holds the
  registry's build against the one running, before anything is shown,
  announced or downloaded (judgeOffer, update.{hpp,cpp}): refused when
  its nexus.version label is lower than the tool's own version, when
  its Created time is before the running build's, or when it has no
  readable Created at all. Both values are in the image configuration,
  whose digest is in the signed manifest. The running build's time is
  rpm-ostree's timestamp of the booted deployment; BUILD_ID in
  /usr/lib/os-release (identity.sh) is the fallback, and where the two
  disagree by more than a day the earlier one counts (a weaker floor,
  never a refused real update). A refused build is never "available":
  the row is "Not taken" with the reason, the daily notification says
  nothing, `--lines` prints `system refused` (the Shop shows the
  reason and counts no update), and `--apply` never calls rpm-ostree
  for it. Not judged, on purpose: `nexus rollback`, `nexus rebase`,
  `rpm-ostree rollback`, the boot menu and the boot check's own
  rollback -- going back when a person (or a failed start) asks.
- **Found while reading for M5:** rpm-ostree has this protection
  itself. A Bazzite report (universal-blue.discourse.group, "After
  Kernel Panic - System Update Failed", 2 Feb 2025, the tag had been
  reverted): `rpm-ostree upgrade` on an ostree-image-signed origin
  stops with "Upgrade target revision ... is chronologically older than
  current revision ...; use --allow-downgrade to permit". So the audit's
  "it will be accepted" is probably wrong for the install step on
  Fedora, and Nexus never passes --allow-downgrade. NOT confirmed on
  Fedora 44 or the Asus; 123 does not rely on it. What was certainly
  wrong and is fixed: `nexus update` and the notification called the
  old build "New: Nexus x.y.z".
- **L9, what is shown is what is installed.** The preview names the
  build ("build 1a2b3c4d5e6f: --apply installs exactly this one, or
  nothing"). rpm-ostree cannot be told "this digest, and keep following
  the tag": its man page gives `upgrade` no such option, `deploy` takes
  a version or commit, and rebasing to a digest pins the origin, which
  stops updates. So the upgrade still
  follows the tag and the result is checked on rpm-ostree's own status
  afterwards (judgeStaged): the deployment that starts next must be the
  confirmed digest and must not be older than the booted one. Anything
  else is removed with `rpm-ostree cleanup --pending`, read back, and
  the command ends 1; if it cannot be removed the person is told to do
  it before restarting. The record keeps the build ("Nexus 0.1.96;
  system build 1a2b3c4d5e6f") and what happened ("failed: rpm-ostree
  staged another build than the one confirmed (...); it was removed").
  The pending deployment is found by its place in the list (above the
  booted one), not by a "Staged:" line.
- **L1, one answer to "are updates signature-checked?"**
  judgeUpdateSigning (update.hpp) + updateSigningOf (main.cpp): signed:
  prefix AND the policy requires the Nexus key AND the key file exists.
  The summary, `nexus history` and `nexus specs` went by the prefix
  alone, `nexus security` by all three, and `nexus doctor` said "new
  signed images" without looking. Now doctor warns where the audit
  does (not signature-checked -> `sudo nexus rebase signed --apply`;
  policy without the key -> merge-policy), and the rows say "signed"
  only when it is enforced. `nexus security` prints what it did.
- Limits. (1) A machine that was rolled back on purpose is held
  against the older build it now runs, not the newest it ever ran: no
  high-water mark is kept. (2) Within one Created second nothing is
  ordered. (3) A release must never be withdrawn by publishing a lower
  version: machines on the higher one refuse it. Publish the fix as a
  higher version. (4) L9 is check-after, not pin-before: in the race
  (or attack) case a download is wasted, and an unconfirmed build is
  staged for the seconds until it is removed; a restart in exactly
  those seconds would start it (signed, but not the one confirmed).
  (5) If skopeo
  ever changes the names Digest / Created / Labels, updates are
  refused until fixed, not waved through; `sudo rpm-ostree upgrade` is
  the way round. (6) The key holder is still trusted completely: this
  is about old builds, not a stolen key (SECURITY.md).
- Tests: 17 unit tests (UpdateRollbackTest, UpdateStagedTest,
  UpdateSigningTest), three parsers added to the fuzzer, and
  tests/update-trust-check.sh (ctest UpdateTrust; root in a throwaway
  machine like ServerBackup, added to tests.yml's root step): 16 cases
  with a stand-in rpm-ostree and skopeo. On 0.1.94's binary 13 of the
  16 fail (old build shown as "New", notified, upgraded to; a moved tag
  ends "Done"); the same inputs through 0.1.94's compareWithRegistry
  are pinned in AnOlderBuildOnTheRegistryIsNotAnUpdate. 759 tests.
- Not verified here (no Fedora, no registry) -- on the Asus, all
  read-only except the last:
  0. Before anything else, on 0.1.94 and up to date: `nexus update`
     says "System  up to date". That line needs skopeo's Digest of the
     tag and rpm-ostree's Digest of the booted deployment to be the
     same value, and the new check after --apply needs exactly that.
     If they ever differed, every update through nexus would be
     removed again as "another build" (`sudo rpm-ostree upgrade`
     would still work): do not release 0.1.95 in that case.
  1. `rpm-ostree status | grep -c Staged` right after an update is
     staged: 0 means plain status prints no "Staged:" line and the
     "Ready ... waits for a restart" row has never shown (the new
     check does not need the line; the old row does).
  2. The booted timestamp is the image's build time:
     `rpm-ostree status | grep -A3 '^●' | grep Version` and
     `skopeo inspect --no-tags docker://ghcr.io/davidosdas-official/nexus-core@<booted Digest> | grep Created`
     must show the same second.
  3. `grep BUILD_ID /usr/lib/os-release`: the same day as (2), or the
     day before.
  4. `nexus update` on an up-to-date machine, then after the next
     weekly build: "New ... build <12 hex>", and the same 12 characters
     in `rpm-ostree status` after `sudo nexus update --apply`
     ("Staged: build ..., the one shown above").
  5. `nexus` and `nexus specs` say signed; `nexus security` says
     "every update must be signed with the Nexus key"; the Updates row
     of `nexus doctor` is ok, not a warning.
  6. The refusal itself needs an older build at the tag, which only a
     second repository or a test tag can give: not tested on hardware.
- GitHub: tests.yml's root step now also runs UpdateTrust (it makes
  /run/ostree-booted on the runner while it runs). Not run there yet.
- The Shop: no change to its code. It compiles and links here against
  the changed update.hpp (Qt 6.4.2, Ubuntu); not run, no display. By
  its QML a `system refused` line shows the system card with the
  reason under it, offers nothing and counts no update. Look at it
  once on the Asus if the case can be made to happen.

**Patch 122 (0.1.94): round-5 audit (of 0.1.92), all five findings.**
Asus, 14 Nov: `rpm -q --qf '%{NAME}.%{ARCH}' glibc` = glibc.x86_64
only; `rpm-ostree install --dry-run steam` has 195 .i686 lines;
`install --dry-run --idempotent gcc` (already layered) prints the whole
layer ("Installing 137 packages"), no "no change" message.
- R5-M1: packages are compared by name AND architecture (packageKey:
  "glibc" native/noarch, "glibc.i686" other). dnf rows keep their Arch
  column (installKeys); rpm-ostree NEVRAs too; "installed now" is
  `rpm -q --qf '%{NAME}.%{ARCH}'`. Also in the image removal check.
- R5-M2: an rpm-ostree answer (exit 0) with no list in it is refused,
  not read as "adds nothing".
- R5-M3: dnf/apt installs: the installed set before and after is held
  against the confirmed list; anything else added, or removed, is
  printed and the record says "not as confirmed"; the record keeps what
  was really added. Layering (staged) is noted as not compared until
  the next start -- still open there.
- R5-L1: the hardening checker judges frames sized at run time (a
  function with `sub %reg,%rsp` must hold one-page steps); "nothing to
  judge" is no longer "verified" and fails when expected. Self-test:
  a VLA program with/without -fstack-clash-protection; both new cases
  fail on the 0.1.93 checker.
- R5-L2: io_uring system calls are traced and are a finding; a changed
  file the trace does not name is excused only if it does not change
  again when the command is run a second time.
- `nexus server backup|remove|logs <bad name>` says why the name is not
  one (it printed only the usage; the Asus: "my_test", a file path).
- 741 tests.

**Patch 121 (0.1.93): `nexus remove` on the image.**
On the Asus (14 Nov): `rpm-ostree uninstall --dry-run nmap` prints the
layer that would REMAIN ("Installing 134 packages: ... (@commandline)"),
not what goes; a name never layered gets "error: Package/capability
'vlc' is not currently requested", exit 1.
- checkRemovalWithRpmOstree: what goes = installed now (rpm -qa) − the
  image's own packages (rpm -qa --dbpath
  /usr/lib/sysimage/rpm-ostree-base-db) − what would remain. Every name
  that goes is shown; the count typed against ("remove") is this one;
  more than was named is refused under -y; a removal whose remaining
  layer would add packages is refused; a name never layered is refused
  in rpm-ostree's own words, with a line on what can be removed.
  Without the base list nothing is guessed: refused.
- Applied with `rpm-ostree uninstall` (staged: takes effect at the next
  start, the previous state stays in the boot menu).
- Not verified: that /usr/lib/sysimage/rpm-ostree-base-db exists on the
  Nexus image (rpm-ostree keeps it for client-side layering; if it does
  not, `nexus remove` on the image refuses and says so).
- 4 tests. 736 tests.

**Patch 120 (test only):** NoApplyChangesNothing failed on the Acer for
`nexus setup media,development,vpn`: /etc/cups/subscriptions.conf
changed during the command. cupsd rewrites that file on its own; strace
showed no process of nexus's touching it. With strace, a watched file
that changed but that the trace reader never names (as a finding or as
an allowed write, paths resolved) was changed by another program, and
is listed at the end instead of failing. Without strace every change
still fails. Checked as root with a loop touching /etc during the whole
run (passes, every command lists the file), and the self-test still
catches all 12 rule-breakers.

**Patch 119 (0.1.92): the Asus test of 0.1.91.**
`nexus install vlc` on the Asus printed no "Layered" line: the
rpm-ostree check (M3) never ran. isImageBased() asked
`findmnt -no OPTIONS /usr`, which prints nothing on a bootc/composefs
image (/usr is not a mount point of its own), and read that as
"writable". The install path's older block read the same empty answer
as "not writable" and layered anyway, so 0.1.91 would layer without
rpm-ostree's list having been shown.
- isImageBased(): /run/ostree-booted, else statvfs("/usr") read-only,
  with rpm-ostree present. One answer for the whole install command.
  Test: PlanApplyTest.AnOstreeSystemIsImageBasedWithoutAUsrMountPoint.
- `dnf remove --assumeno nmap` on the Asus confirmed dnf 5's table:
  "Removing:" heading, one-space rows, "Transaction Summary:"; the
  removal check read it right ("dnf would remove the same 1").
- `nexus remove` on Fedora no longer warns about
  /var/lib/apt/extended_states.
- `nexus remove --apply` on the image stops before the confirmation and
  names `rpm-ostree uninstall` (dnf cannot remove from the image; it
  used to fail after the person had typed "remove"). Real removal of
  layered packages through rpm-ostree is still to do.

**Patch 118:** test code only. FakeTools took a list of pairs; with one
brace-enclosed pair the Acer's compiler found it ambiguous with the
copy constructor. Stand-ins are now added with tools.add(name, script).

**Patch 117 (0.1.91): what is confirmed is what runs (round-4 audit).**
The Asus, 13 November: `nexus install vlc` said 11 packages (dnf: 12);
`rpm-ostree install --dry-run vlc` listed 193, because it recomputes
the whole layer (gcc, nmap, wireshark... layered earlier, already in
the booted deployment) and takes weak dependencies dnf's check leaves
out. 56 rich dependencies installed. transactions.log was 0644.
- M2: dnf's dry run is read whole (parseDnfTransaction): installs,
  upgrades, reinstalls, downgrades, removals (dependents and unused
  dependencies), and "replacing" rows as replacements, not as a
  package called "replacing". A plan that also removes, replaces or
  downgrades no longer "agrees"; those lines are always shown, need a
  typed "yes", and are refused under -y. 0.1.89's parser called such a
  plan Agrees (shown with the old library).
- M3: on the image, rpm-ostree is asked first, with the options the
  real layering uses (--dry-run --idempotent --allow-inactive). Its
  list, less what the running system already has (rpm -q), is the list
  shown and confirmed; packages it adds beyond dnf's list are listed
  by name; recomputed earlier layers are counted. If rpm-ostree cannot
  be asked or refuses, nothing is layered. The confirmation now lists
  every name (it stopped at 20).
- M1: `nexus remove` asks dnf (`remove --assumeno`) or apt
  (`remove --simulate`) what it would remove, in the preview too. The
  count typed against is the package manager's; extra removals are
  listed by name and refused under -y; a removal the tool will not
  confirm, or one that would also install, is not done. dnf declining
  to answer without root is "could not be asked", not a refusal.
- M4: `nexus setup` asks once for the set, then each item shows its
  full list and asks again (-y given to setup goes to each item).
- L: transactions.log is 0640, group wheel (sudo/admin on Debian)
  when root writes; an older 0644 log is fixed on its next write;
  permissions are only ever narrowed (a 0600 log stays 0600).
- Rules in plan_check (decideInstall, decideRemoval) with 13 new
  tests on dnf 4/5 tables, the Asus rpm-ostree output, apt, and both
  decisions; 1 log test. 731 tests.
- Not verified here: dnf 5's exact wording for removals, downgrades
  and replacements on Fedora 44 (shape known, wording from dnf's
  documentation and memory); `dnf remove --assumeno` as an ordinary
  user on Fedora; the image install flow end to end (needs the Asus).

**Patch 116 (0.1.90): the image build stopped at the stack-clash check.**
On GitHub (Fedora's g++) both nexus and nexus-shop got "PROBLEM: ...
missing: stack clash probes (none found)"; every other protection was
read back fine. The 0.1.88 checker looked for one instruction spelling
(`orq $0x0,(%rsp)`); a program whose compiler probes another way, or
that has no frame over a page, failed although nothing was wrong.
- The checker now reads the property itself from every function: no
  constant step of the stack pointer downwards larger than one page
  (sub $N,%rsp or add $-N,%rsp). A frame taken in one jump fails and
  is named with its size; frames taken a page at a time pass; a
  program with no frame over a page passes and says so. Run-time
  sized frames are counted, not judged.
- Self-test: a program with no large frame, and a hand-written
  function that steps a page at a time with a plain store, must pass;
  the same with a two-page jump must fail. Both new passes fail on the
  0.1.89 checker. Works with mawk and gawk.
- Not known yet: what Fedora's compiler actually emits. The next
  image build prints it in the "verified in the file" line.

**Patch 115 (0.1.89): first run of the patch 114 tests on Pop!_OS.**
717 of 718 passed on the Acer; NoApplyChangesNothing (with strace)
failed on five commands. Reproduced here by installing rpm and kmod.
- `nexus doctor`, `language`, `source firefox` ran `rpm -q...` because
  the rpm program exists. Debian's rpm keeps its database in ~/.rpmdb
  and a plain query creates it: a preview wrote to the user's home.
  Real, on any Debian/Ubuntu with rpm installed. Now rpm is asked only
  where an rpm database file is present (rpmDatabasePresent():
  rpmdb.sqlite / Packages / Packages.db under /usr/lib/sysimage/rpm or
  /var/lib/rpm). Fedora is unaffected. Test:
  RpmDatabaseTest.ADatabaseIsOnlyThereWhenItsFileIs.
- `nexus gaming` (and `gaming split-lock`) run `modinfo ntsync`, which
  only reads; the tracer resolved /usr/sbin/modinfo to /usr/bin/kmod
  and did not know it. Test bug: multi-call programs (kmod, busybox,
  toybox) are now judged by the name they were started as, so modinfo
  reads and modprobe by its own path is still caught.
- One command (on the Acer: probably `source firefox`; not reproduced
  here) opened an unnamed O_TMPFILE file in /tmp. Such a file has no
  name and is gone on close; keeping it needs linkat, which is checked.
  In /tmp, /var/tmp, /dev/shm it is now noted in the test's summary
  (with the program that did it), not a failure; elsewhere still one.
- Findings now say which program did them ("[by modinfo]").
- New test NoApplyTraceRules pins these rules on a hand-written log
  (fails on the 0.1.88 tracer). 719 tests.

**Patch 114 (0.1.88): independent review of patch 113, seven findings,
all confirmed on 0.1.87 and fixed.** Not pushed by the maintainer at the time
(113 applied locally only); 114 applies on top of 113.
- R1 runProgram: waitpid failing with anything but EINTR (ECHILD when
  SIGCHLD is ignored) left `status = 0` and the program was "ok".
  Now exit -1, not ok. Shown on 0.1.87: runProgram({"false"}) ok=1.
- R2 LogLock waited 5 s and then rewrote the log without the lock.
  Now held() is asked: without the lock the log is only added to
  ("Finishes: <marker>" on the outcome; readers drop the started half
  it names). Appends survive a concurrent rewrite both ways (the
  appender re-adds if its file was renamed away; the rewriter copies
  across what reached the old file late, and re-reads if the log grew).
  Folder fsync after create and rename; a torn last record is closed
  off before the next is added. Tests: lock held by another process;
  8 writers, half never waiting for the lock; SIGKILL at random
  moments, 25 rounds over a 300-record log.
- R3 server backup/remove went on whatever `systemctl stop` did: a
  copy from a running server, a unit file removed from under one.
  Now the state after stop must be inactive or failed, else nothing is
  copied or removed and a server that ran is seen running again.
  After Ctrl-C the cleanup finishes and nexus then ends by the signal
  (a shell loop stops). SIGQUIT held too. tests/server-backup-check.sh:
  18 cases with stand-in systemctl/tar, root only, run by GitHub;
  0.1.87 fails 9 of them.
- R4 check-hardening.sh passed a file with no GNU_STACK segment and
  printed protections it had not looked for. Now: GNU_STACK must exist
  and be RW; FORTIFY, libstdc++ assertions, the CET mark and
  stack-clash probes are read from the program (--expect=...), and the
  header says what each proves ("at least one" for the per-function
  ones; CET is a mark, not enforcement). Self-test builds a program
  without each protection and requires a failure.
- R5 no-apply test: with strace it now sees every program started (by
  full path; unclassified programs fail) and every file written
  anywhere, failed attempts included; 75 commands incl. the read-only
  ones; ~110 stand-ins; the binary is searched for built-in tool
  paths. Without strace it runs the reduced check and its last line
  says what was not checked. Self-test: 12 ways of breaking the rule.
- R6 Portage numbers compared as digit strings of any length (0.1.87's
  cap made 10^30 == 10^30+1).
- R7 extra: fd-leak and zombie test over the failure paths; kill test
  for the log; five signal cases for backup.
- Not verified here, for the maintainer: tests.yml on GitHub (now with strace
  and a root step); the image build's hardening check on Fedora's g++
  with all eight protections expected; `ctest` on the Acer with and
  without strace; a real `sudo nexus server backup <name> --apply`
  with Ctrl-C on the Asus.
- Still open: power-loss durability is by design (fsync of file and
  folder), not tested; a nexus killed outright (SIGKILL) mid-backup
  leaves the server stopped and the record at "started"; plain
  records added twice in the rarest double race are not de-duplicated;
  everything listed as open under patch 113.

**Patch 113 (0.1.87): full engineering audit of 0.1.86** (the maintainer's zip =
patch 112 + his pinned fedora-version-check.yml). Baseline before any
change: 685/685 tests; ASan+UBSan build 0 reports; -Wall -Wextra
-Wshadow -Wconversion 17 warnings; cppcheck 0 errors; shellcheck 3
unused-variable notes; a new mutation fuzzer, 1.67 million inputs over
34 parsers, 0 crashes. Found and fixed (each with a test that fails on
0.1.86):
- A1 runCommand/plan_check read only the exit-code bits of a wait
  status: a command killed by a signal (OOM killer, SIGKILL, a crash)
  has 0 there and was reported ok. Bash (Fedora's /bin/sh) execs the
  last command of a line, so this was reachable. exitCodeFromStatus():
  128+signal, never 0.
- A2 transaction log: finishing a record truncated and rewrote the
  whole log in place, unlocked. Two nexus at once (Shop + terminal)
  lost records (25 of 150 survived the new test); a kill or full disk
  between truncate and write lost all history; a line break in a
  field forged records (5 read back from 2 written). Now: owner-only
  lock file <log>.lock (bounded wait), write-beside + fsync + rename,
  every field on one line, appends fsynced.
- A3 `nexus server backup`: Ctrl-C left the server stopped, a
  cut-short archive under a finished backup's name, and the record at
  "started"; "The server is running again." was printed whatever
  systemctl start answered; a server stopped on purpose was started.
  Now HoldSignals over stop..start, <name>.partial until whole,
  started only if it ran before, start result reported (exit 1).
- A4 runProgram wrote all input before reading any output: over 64 KiB
  both ways it waited for ever (3 MiB through cat: 10 s timeout on
  0.1.86). poll loop; SIGPIPE blocked per thread and drained, the
  process-wide handler no longer swapped.
- A5 the shipped nexus and nexus-shop had no hardening flags of their
  own (the image builds with plain g++, not rpmbuild). CMake option
  NEXUS_HARDENING (on): PIE, full RELRO, BIND_NOW, stack protector,
  stack clash, CET, _FORTIFY_SOURCE=3, _GLIBCXX_ASSERTIONS.
  tools/check-hardening.sh in ctest and in the Containerfile's builder
  stage (the image build stops if a program lacks them). NOT yet seen
  on Fedora's g++: the first image build is the test.
- A6 smaller: --domain could spell an option ("--browse");
  comparePortageVersions threw on 20+ digits; update-notified fell
  back to /tmp/.cache/nexus without HOME; seven struct members with
  no initial value; fetchUrl capped at 32 MiB; "0 MiB" for small
  sizes; dead readVariable() removed.
- New tests: tests/no-apply-changes-nothing.sh (46 commands without
  --apply against stand-in tools: no tool asked to change anything,
  no file changed; passes as user and as root in a container -- the
  rule holds), tests/fuzz/parser_fuzz.cpp (ctest quick pass;
  `parser_fuzz 60` for longer), Hardening. New workflow tests.yml:
  every push and pull request, release build + sanitizer build +
  fuzzer, read-only, no secrets. NOT yet run on GitHub.
- Checked and left alone (already right): all workflows pinned, no
  expressions in run blocks, no pull_request_target; no polkit,
  sudoers or setuid files in the image; JSON depth limit 200; XML pull
  parser not recursive; solver iterative; Shop runs programs by full
  path with argument lists.
- Open, with reasons, in the audit report (patch 113's reply): R3
  systemd sandboxing of the root units (cannot be tested without
  systemd; a wrong line in nexus-boot-check means a false rollback);
  firewall-cmd --reload after opening a port drops a person's
  unsaved runtime rules, and ports go to the default zone only;
  core/resolver.cpp and dependency_graph.cpp are used by tests only;
  main.cpp is 11,000 lines; L1, L8, I3, USB disks in dualboot, Rekor.

**Signing in its own job -- the maintainer's one-time setup (0.1.86):**
1. Settings -> Environments -> New environment `release`. Required
   reviewers: DAVIDOSDAS-official. Deployment branches and tags:
   Selected -> `main`. (Leave "prevent self-review" off: you are the
   only reviewer.)
2. In that environment: Add secret COSIGN_PRIVATE_KEY and
   COSIGN_PASSWORD, the same values as now.
3. Settings -> Secrets and variables -> Actions: delete the repository
   secrets COSIGN_PRIVATE_KEY and COSIGN_PASSWORD. Then nothing but the
   sign job can read them.
4. Each run: GitHub emails "waiting for review"; open the run, check
   the build jobs passed and the digests in their summary, Review
   deployments -> release -> Approve.

**Patch 112 (0.1.86):**
- H1: weekly-image.yml is three jobs. tests (contents: read only),
  build (packages: write, no key; pushes <profile>-unsigned with
  `STAGE=1 image/publish.sh`, digest as job output digest_<profile>),
  sign (environment: release, waits for the maintainer's approval; key is an
  environment secret; image/promote.sh signs exactly that digest,
  verifies with cosign.pub, then skopeo copy --preserve-digests moves
  <profile> and <profile>-<version>, digest read back). Machines never
  see an unsigned newest image any more (before, the tag moved before
  signing). Residual, said in image/signing/README.md: a stolen login
  with 2FA can still approve; a tampered build gets signed if approved.
  Real fix later: local signing with a hardware key. The maintainer's one-time
  setup in "Signing in its own job" below. Security-watch builds wait
  for approval too.
- Build retried once (podman build, layers reused; 11 Nov mirror
  error); stage push retried 3x.
- P1: image/firefox/policies.json -> /etc/firefox/policies/ (telemetry,
  studies, attribution locked off; sponsored/promos off, unlocked).
- P2/P4: image/network/30-nexus-privacy.conf ->
  /usr/lib/NetworkManager/conf.d/ (dhcp-send-hostname=false v4/v6, a
  global default only since NM 1.52; ip6-privacy=2).
- P3: Count Me off before the first dnf: sed on /etc/yum.repos.d,
  [*] countme=0 in /usr/share/dnf5/repos.override.d/80-nexus-no-
  countme.repo (an /etc file of the same name overrules it), timer
  masked; build fails if countme=1 is left.
- P5: `nexus update notify off|on|status [--apply]` writes/removes
  ~/.config/nexus/update-notify-off; the user unit has
  ConditionPathExists=!%h/...; refused under sudo (would land in
  /root); the first notification on an account says how to turn it off.
- P6: every curl has --proto =https (and --proto-redir =https with -L).
- R1: flatpak update ids must be [A-Za-z0-9._-]; versions printable(),
  64 chars max. R2: printable() also replaces U+061C, U+200B-200F,
  U+202A-202E, U+2060-2064, U+2066-2069, U+FEFF.
- Tests: tools/check-network-hygiene.py in ctest (curl https, policies
  JSON, NM keys); check-add-ons.sh checks the built image (policies,
  NetworkManager --print-config, countme masked/0). +5 unit tests.
- Open: R3 systemd sandboxing of root units, L1, L8, I3, USB disks in
  dualboot, Rekor, a network-destination allow-list test, key rotation
  after H1 (suggested by the audit; the key never left GitHub as far
  as is known, so rotation is a decision, not an emergency).

**Privacy and security audit round 3 (0.1.85):** H1 the one serious
item left; privacy P1 Firefox telemetry/studies/ad measurement (Fedora
build reports), P2 hostname in every DHCP request (links networks the
per-SSID MAC separates), P3 Count Me on, P4 no IPv6 temporary
addresses, P5 daily update check with no off switch, P6 gamecheck curl
follows redirects to http; R1 flatpak update version unfiltered, R2
bidi/zero-width pass printable(), R3 root units unsandboxed.

**11 Nov, Asus 0.1.85:** N7 boot check verified: display manager
running, logind session 2 Type=wayland, so desktop_up is true.
The maintainer's workflow files (SHA pins, persist-credentials: false) synced
into this tree. GitHub account has two-factor login (the maintainer).

**Patch 111 (0.1.85):**
- N1: parseImageInspect keeps nexus.version only if it is
  ^[0-9][0-9A-Za-z.+~-]{0,31}$ and Created only if timestamp chars;
  everything downstream (notification, terminal, --lines) then says "a
  new version". +1 test (the reviewer's PoC label).
- N2: backups dir 0700, tar under umask 077, archives (old ones too)
  0600; tmpfiles.d nexus-backups.conf sets the dir 0700 at every boot.
  NOT a global umask(077) as suggested: `nexus history` reads
  /var/lib/nexus without sudo, and children (dnf, podman, distrobox,
  flatpak) would inherit it.
- N3: printable() in process.hpp (C0 incl. \n\t, DEL, UTF-8 C1 -> ?),
  applied where outside text is parsed: os-release of other disks,
  ProtonDB/Steam/AreWeAntiCheatYet fields, dnf Summary, Flathub
  name/summary/developer, language summaries; the installer prints the
  other system's name through isprintable(). +1 test.
- N4: dualboot mounts btrfs rescue=nologreplay, f2fs/bcachefs
  norecovery.
- N5: labwc_keyboard_file leaves anything but a plain file alone; each
  runuser under timeout 10. (No unit timeout: first boot waits for
  answers on the console.) PoC FIFO: returns at once.
- N6: installer refuses to shrink when the ext4 holds a hibernated
  /swapfile, /swap.img or /swap/swapfile (SUSPEND/LINHIB signature) or
  cannot be checked, or the disk has a crypto_LUKS partition.
- N7: boot check = display-manager.service active AND (sddm-greeter run
  by the sddm user OR a logind session of Type wayland/x11). The maintainer to
  verify on the Asus before relying on it (a false "no desktop" means a
  rollback).
- N8: check-shell-quoting.py allow-list keyed by (file, name) with
  today's use count; one more use fails (tested by injecting one).
- M6: build-installer.sh BUILDER and SKOPEO by digest. L6: base NOT
  pinned (the build upgrades nothing, a pinned base would freeze
  Fedora's fixes); its digest is a label (nexus.base-digest) and a
  line in the build log.
- Doctor: the boot-check warning turns ok once last-good is newer than
  failures.log.
- Open: H1 (done in 0.1.86), L1, L8, I3, USB disks in
  dualboot, systemd hardening of root units, runProgram caveats (>64 KiB
  input, process-wide SIGPIPE swap) noted.

**Adversarial audit round 2 (0.1.84):** 11 of 20 fixed, 3 partly, 6
open (H1 the one that matters, now worse: the signing step shares the
runner with Tests). New: N1 registry label into notifications (M), N2
world-readable server backups with Caddy keys (M), N3 control chars to
terminals, N4 btrfs log replay, N5 FIFO hangs first boot, N6 swap-file
hibernation, N7 boot check spoofable by name, N8 global allow-list.

**11 Nov, Asus 0.1.84:** kdeconnect removed from public; 8080 removed at
runtime for the M3 phone test (result not reported yet -- the audit then
rightly said runtime differs from saved). Digests read on the Asus:
bootc-image-builder dab86ee6..., skopeo/stable ed369b58..., fedora-
bootc:44 48acc575.... Doctor still warned about the 8 Nov rollback.

**Patch 110 (0.1.84):**
- M4: layerWithRpmOstree(vector) checks isPackageName and quotes each
  (Refused otherwise); language add drops non-package names and quotes
  the dnf line; locale, dev box package lists and flatpak app quoted.
  tools/check-shell-quoting.py runs in ctest (ShellQuoting): fails on a
  value joined into runCommand/system/popen without shellQuote (it
  cannot see commands built in a variable first -- hence the checks at
  the source too). +1 test (PlanApplyTest).
- M1: runProgram(argv, stdin) in process.{hpp,cpp} (posix_spawnp,
  pipes, no shell, SIGPIPE ignored while writing); publicKeyOf passes
  the key on wg's stdin. Test: a /proc/*/cmdline watcher over 200 runs
  with a run-time secret sees it 0 times (the old sh way: 8 of 8 in a
  side check). +2 tests.
- M2: isSafeLoaderPath / isSafeFsUuid; readLoaders skips and grubEntry
  refuses anything else; chainloader path in quotes. +1 test with the
  reviewer's exact name. (USB disks are still scanned -- open.)
- M3: first-boot writes each person's labwc keyboard file with
  `runuser -u <name>`, never root; no chown. Replayed the attack with a
  real user: Permission denied, target stays root:root.
- M5: parseImageRef reads `ostree-unverified-registry:` too;
  transportFor() makes every ghcr.io/davidosdas-official image
  ostree-image-signed:docker://; `nexus rebase signed` (and every
  rebase) switches to it after checking policy.json; the audit's advice
  points there. +1 test.
- L2: SecureBoot/SetupMode/MokListRT read by exact GUID; MokSBStateRT
  (shim validation off) read and reported (audit warn, fix mokutil
  --enable-validation); "A key of your own is enrolled" replaced (shim
  15.3+ copies Fedora's key into MokListRT). +2 tests.
- L3: dualboot mounts ro,nosuid,nodev,noexec(+noload/norecovery);
  readWholeFile caps at 4 MiB; grub.cfg only if a regular file.
- L4: textFormat: Text.PlainText on every Shop Text (76) and Chip;
  screenshots https only. qmllint: no new warnings; Shop starts
  offscreen without QML errors.
- L5: compareFragment with a NUL byte compares bytes (no hang). +1 test.
- L7: installer refuses to shrink if a swsuspend (hibernated) swap is
  on the disk or the ext4 has needs_recovery; peek mount with noload.
- I1 boot-check matches process names (-x), not any command line.
  I2 registry login through env:. I4 ResolutionPlan status defaults to
  Failed. I5 gaming says what the split-lock guard protects.
- Docs: image/signing/README.md no longer claims a key "only the
  maintainer holds"; SECURITY.md lists what changes without --apply.
- Open: H1 + key rotation + Rekor (decisions), M6/L6 digests for
  bootc-image-builder, skopeo, fedora-bootc (the maintainer runs skopeo), I2
  persist-credentials (sed on the maintainer's pinned workflows), L1 freshness
  warning, L8 rootless servers, I3 history source labels, USB disks in
  dualboot, systemd hardening of root units, I7 in SECURITY.md (done
  as part of the list).

**Adversarial audit of 0.1.82 (24-page PDF, 11 Nov):** no critical, no
default path to root; 668 tests under ASan/UBSan, ~976k fuzz runs.
H1 key in GitHub secrets (the maintainer decides: sign locally vs protected
environment; rotate). M1 WireGuard key in sh's argv (PoC 20/20). M2
ESP folder names into GRUB custom.cfg unescaped. M3 first-boot chown
through user symlinks (when the marker was not written). M4 repo
metadata names into `rpm-ostree install` unquoted (PoC ran id as root).
M5 `nexus rebase kde` could not move unverified origins to signed. M6
builder :latest privileged. L1-L8, I1-I7.

**11 Nov: weekly run, minimal failed** at dnf ("Unable to validate
zchunk checksums" = a Fedora mirror mid-sync); KDE fine; re-run.

**Patch 109 (0.1.83):**
- The reviewer's fix, applied as given (checked: its 2 new link tests
  fail on 0.1.82, pass with it): links are created only after the whole
  copy, each checked in the finished root-owned copy step by step --
  refused if any step is a link, leaves the folder, or is not there
  (e.g. a hidden .env). Plus its CI change: installer-iso.yml stops
  (not warns) if nexus-build.txt names another digest.
- Server files left out of websites (isServerSideFile: .php .py .sql
  .db .bak .key .pem ... and ~ backups -- wp-config.php would have
  served the DB password as text), listed when copying. +1 test.
- Reader rights also from PKEXEC_UID (the Shop), not only SUDO_UID.
- README: countme stated as on by default with how to turn it off;
  Leaving Nexus uses $(rpm -E %fedora) and covers Minimal (no Fedora
  LXQt atomic: Kinoite, Silverblue or Sway Atomic).
- Still open: M3 (the maintainer tests: remove 8080 from the firewall, connect
  from the phone), the Caddy link curl test (moot after the fix, but
  confirms the finding), M4 tlog, L4 builder by digest, main.cpp split.

**Third trust audit (0.1.82):** all 4 pinned Action SHAs genuine;
664/664 under sanitizers; old fuzz crashes fixed. **New, my bug:**
copySiteTree checked link targets as text, so `up -> .` plus
`tls.key -> up/up/../../data/caddy/...` left /srv inside the Caddy
container and could serve Caddy's TLS key.

**10 Nov, Asus 0.1.82:** audit 11 ok: zones public (wlo1, pvpnksintrf1)
and trusted (10.88.0.0/16 = podman, now judged right); 8 containers
pinned; kdeconnect leftover named (kdeconnectd not installed);
8080/tcp = conmon (a Nexus website server). rpm-ostree-countme.timer:
enabled (Fedora default). **the maintainer's decisions:** M5 auto-staging NO;
his name stays in public files (DAVIDOSDAS says it anyway) -- do not
scrub HANDOFF.md or rewrite history.

**Patch 108 (0.1.82), from it:**
- **M1** Shop starts /usr/bin/nexus, /usr/bin/pkexec, /usr/bin/flatpak
  (pkexec searched the caller's PATH: a nexus in ~/.local/bin would have
  run as root). Source build: the nexus next to the Shop. Compiled.
- **H1** installer-iso.yml: skopeo reads the tag's digest, cosign
  verifies that digest with image/signing/cosign.pub, pulls exactly it,
  tags it, builds with PULL=no; digest in the run summary.
- **H2** the signing key is written (image/signing/write-key.sh) only
  in the check step (and deleted there) and in the publish step; not on
  disk through tests/build. tools/pin-actions.py (the maintainer runs it: needs
  github.com) pins every `uses:` to a commit SHA; .github/dependabot.yml.
- **M2** website copy: system/site_copy.{hpp,cpp} -- one pass, openat +
  O_NOFOLLOW, links copied as links (only if they stay inside), hidden
  files left out (.well-known kept), and under sudo only what SUDO_UID
  could read (getgrouplist). +5 tests incl. the attacks.
- **H3** .github/workflows/security-watch.yml twice a day: Firefox in
  the published KDE image (label nexus.firefox, added by the weekly
  Build step) vs Fedora's newest; newer -> starts weekly-image.yml.
- **L1** ProtonDB total clamped (+1 test). **L2** audit line
  "Containers: N pinned". **L3** profiles/aliases fallback found from
  /proc/self/exe, never the current folder. **L5** cyber --root says it
  runs as root. **L6** kdeconnect only if kdeconnectd is installed (and
  the audit names a leftover).
- **M4** SECURITY.md: what happens if the signing key is stolen.
- Docs: README "What Nexus contacts", "How this is made" (AI said
  plainly), "Leaving Nexus" (rebase to Kinoite -- TEST IN A VM).
- Open: M3 (rootful podman ports vs firewalld -- test on the Asus),
  M5 (opt-in auto-staging -- the maintainer decides), L4 (builder image by
  digest), L7 (dnf hint wraps sudo), tlog/Rekor, identity in public
  files (the maintainer decides), main.cpp split.

**10 Nov: 0.1.81 pushed.** Second "trust" audit (fresh chat, zip of
0.1.81): 658/658 under ASan/UBSan/LSan, parsers fuzzed 8.5 M runs, no
memory bugs; ShellCheck clean. Findings H1-H3, M1-M5, L1-L7, docs.

**Patch 107 (0.1.81):**
- **ISO on GitHub:** .github/workflows/installer-iso.yml (by hand,
  edition choice): builds with image/build-installer.sh from the signed
  ghcr image, names it nexus-core-<edition>-<version>.iso, sha256 +
  nexus-build.txt in the run summary, actions/attest-build-provenance,
  ISO kept as the run's download 90 days (~3 GB, over the 2 GB release
  asset limit). Upload THAT file to archive.org; anyone checks it with
  `gh attestation verify <iso> --repo DAVIDOSDAS-official/nexus-core`.
  build-installer.sh: podman run -it only with a terminal (CI has none).
  NOT RUN YET -- first run is the test.
- **Containers by digest:** image/pins/images.list (Kali, Minecraft,
  Caddy, fedora-toolbox:<FEDORA> and :latest, archlinux, debian,
  ubuntu); weekly-image.yml "Pin container images" runs
  image/pin-images.py (HEAD requests: not counted by Docker Hub's pull
  limit; an image it cannot resolve stays by tag and is named, never
  fails the run) -> image/pins/pinned-images (gitignored) ->
  Containerfile copies image/pins/ to /usr/share/nexus/pins/ and prints
  "Pins: N ... by digest" or "Pins: none (local build)". pins.{hpp,cpp}:
  pinnedImage(ref) = ref@digest when listed; used in server quadlets,
  server podman pull (now quoted), Kali and dev box create,
  Containers::create. +2 tests. Network part of pin-images.py untested
  here (no registry access): run it on the Acer first.
- Build step: base image pull retried 3x, 60 s apart.
- README: verifying an ISO with gh attestation; containers by digest.

**10 Nov:** weekly run #82 failed on both editions at `podman pull
quay.io/fedora/fedora-bootc:44` (502 / "can't talk to a V1 registry"):
quay.io, not Nexus; re-run. A "trust" audit for a video (Claude, fresh
chat, zip of 0.1.80 = GitHub 6bfd40c, 656/656 tests): nothing hidden or
malicious; for an ordinary person it named: preview by one person, back
up before installing (installer already says so), ISO built on the
laptop so it cannot be proven to match the source, containers by tag.

**Patch 106 (0.1.80):**
- Installer %post writes /etc/hostname = nexus-<6 random hex> (was
  "nexus" on every machine: collisions, one name for all). The audit
  shows a " -- " Name line with a rename command on older installs.
- Server add (minecraft, website): says the firewall now lets the port
  in, who can reach it, and how to close it.
- Audit: /root/.config/containers/policy.json present (as root) = warn,
  it may be read instead of /etc's.
- trustedReach: comment that IPv6 sources are not network-matched yet
  (judged real network: a false warning at worst).
- ROADMAP: the nexus security direction (rules + next four checks).

**Fifth outside review (0.1.79): no new vulnerabilities.** Asked whether
a scope's requirement array is AND or OR: containers-policy.json(5) says
all must be satisfied, so sigstoreSigned + insecureAcceptAnything is
still enforced -- the suggested "insecureAcceptAnything = not enforced"
guard would be a false red; not added. The same page: a policy.json in
the puller's home is read instead of /etc's.
Correction: 8080/tcp on the Asus IS Nexus's -- the website server's
default port (server.hpp), not "not from Nexus" as said for 104.

**Patch 105 (0.1.79):**
- trustedReach judges sources too: podman's/docker's default networks,
  or the network of a container bridge here (from `ip -o -f inet addr
  show`, parseIpAddresses) = Containers (ok: "they can reach every
  port here"); any other range = FAIL, fix --remove-source.
- policyRequiresKey parses policy.json (json.hpp) instead of a text
  scan: every docker scope at or under Nexus's (more exact ones win for
  those images) needs a sigstoreSigned rule with the key.
- "system built today / 1 day ago".
+2 tests. Accepted risk: image/config.toml's nexus/nexus wheel account
is for a local test VM only; CI uploads no qcow2. Never publish one.

**Asus 9 Nov, 0.1.78:** active zones = public (wlo1, pvpnksintrf1) and
trusted (source 10.88.0.0/16 -- podman's network, put there by
netavark). The audit FAILed it as a real network, with a fix for
interfaces. ssh warning worked; the maintainer removed ssh from public.
**Fourth outside review of 0.1.78: pass** (scratch dirs, quoting, mount
options, security module checked; no new injection).

**Patch 104 (0.1.78): third outside review + the Asus.**
- **Guessable /tmp names** (/tmp/nexus-plan-check[-dnf]-<pid>,
  -decompress-, -pacman-) for child stderr, written as root under sudo:
  a pre-planted symlink would be followed (Fedora's protected_symlinks=1
  blocks it; no longer relied on). New `ScratchDirectory` (mkdtemp 0700,
  removed in its destructor; "/dev/null" if none -- the per-file
  remove() calls were dropped so /dev/null is never removed as root).
- **Missed in 102:** values quoted '...' across two source lines --
  `requested` in both plan checks (apt, dnf: under sudo install),
  flatpak remote/app ids, skopeo origin, curl url. All shellQuote now.
- **Firewall audit:** a target-ACCEPT zone judged by what is in it
  (trustedReach): containers/VMs ok, VPN tunnel warn, real interface or
  sources FAIL; names the interfaces. ssh allowed in a zone while sshd
  is not enabled: warn with the remove-service command.
- Peek mounts (installer, boot-entry) ro,nodev,nosuid,noexec; build.log
  removed and ignored.
- Not changed: publish.sh's verify --insecure-ignore-tlog matches
  signing with --tlog-upload=false (keys are what machines check);
  dropping it alone would fail every publish. qcow2 is not published by
  CI (no artifact upload) -- keep it that way.
+3 tests.

**9 Nov: 0.1.77 PASSED on the Acer (ufw on) and the Asus** (harden added
4 settings, all 14 on, harden off removed the file, history right).
The Asus showed: zone public lets in ssh (sshd off) -- a locally changed
public.xml keeps it past 0.1.71's image change (ostree keeps edited
/etc files) -- and 8080/tcp (not from Nexus); zone trusted FAIL without
saying for what (not from Nexus either).

**Second outside review (9 Nov) of 0.1.76:** all six earlier findings
fixed or improved; four new points, all fixed in **patch 103 (0.1.77)**:
- **Installer fails closed.** in_use() raises if lsblk fails or does
  not list the disk itself; the kernel's /sys/block/<disk>/<part> list
  is read too. A disk that cannot be read goes to the installer's own
  screen, never to clearpart.
- **Firewall:** each active zone read with --info-zone, runtime AND
  --permanent; ACCEPT in either = FAIL, wide port range = warn, runtime
  differing from saved = warn (fix: firewall-cmd --reload). Without
  firewalld: ufw status under sudo (Pop/Ubuntu); Listening says
  "firewall not checked" instead of "off" when it could not be read.
- **Website swap:** site -> site.old, site.new -> site, put back if
  that fails; site.old removed only after.
- **Rollback backups** compared byte for byte (sameContents), not size.
- `nexus cyber` says it is not a sandbox (sees home, runs as you; VM for
  untrusted tools). Own home folder still open: distrobox-export inside
  a box with its own $HOME would export to the wrong ~/.local/bin --
  needs the host path passed in; do it with a real test.
+1 test (parseZoneInfo). Still open: argv execution (posix_spawn),
cyber home, pinned digests/SHAs.

**Acer 9 Nov: 0.1.75 security PASSED** (Pop!_OS: disk encrypted, all 14
kernel settings on, Secure Boot off warned). Bug: without firewalld it
said "not checked", then "the firewall is off" on the Listening line.

**Patch 102 (0.1.76): fixes from an outside review (9 Nov).** A source
review of the 0.1.75 snapshot (the maintainer ran it with another AI; findings
checked against the code here, all confirmed) found:
- **Shell quoting.** About 20 commands hand-wrapped values in '...'; a '
  in a value ended the quoting. `shellQuote` and `isPackageName` now in
  system/process.hpp, used at every such site (dnf, rpm, apt, flatpak,
  pacman, tar, podman, distrobox, locale, services' rpm -qf). `nexus
  container` and `nexus source` refuse a name that is not a package
  name (and one starting with -). Container exports: a package's file
  is exported only if `isPlainPath` (letters, digits, / . _ + - @ :);
  `podman exec ... sh -c` quotes its command.
- **WireGuard.** `TunnelSettings::invalid()` checks each field's shape
  (IP[/prefix] lists, host:port or [v6]:port, 44-char key, wg-quick's
  interface-name rule) and any control character; `nexus vpn config`
  refuses; renderTunnel writes nothing if a value has a line break
  (PostUp would run as root).
- **Installer.** A disk with any partition, even one with no filesystem
  lsblk knows, is "in use": never auto-erased (Installation
  Destination screen or install beside it in free space).
- **Rollback.** Each /etc file is saved and size-checked first; any
  failure stops before `rpm-ostree rollback`, listing the files.
- **Website hosting (as root).** A symlink leading outside the folder,
  or a device/pipe, refuses the copy (a link to /etc/shadow would have
  been published); the copy goes to site.new and replaces the site only
  when complete.
- **The audit itself.** Firewall: every active zone's target (ACCEPT =
  FAIL) and ports (a 10000+ port range = warn); Disk: separate /home and
  disk swap; System image: policy.json must require the Nexus key
  (policyRequiresKey), not only the signed: prefix.
- **Docs.** image/README.md and docs/overview.md no longer say the
  kernel is unsigned or Secure Boot must be off; README test count.
+9 tests. **Not done yet (next):** argv execution instead of /bin/sh
for runCommand (quoting closes the holes; argv removes the shell);
`nexus cyber` with its own home folder (distrobox is not a sandbox --
say so in `nexus cyber`); pin GitHub Actions to SHAs and the
bootc-image-builder / base / Caddy / Minecraft images to digests.

**Patch 101 (0.1.75): `nexus security`.** `nexus security` (= `nexus
security audit`) reads only: firewall, network listeners (ss -tulnH,
loopback and DHCP client ports left out), remote login, disk
encryption, Secure Boot, SELinux, signed image ref, days since the
booted build (warn >14, FAIL >30), Nexus's kernel hardening tier (n of
14), accounts with no password (root only, /etc/shadow), and what
starts by itself for the person (~/.config/autostart, user units; the
sudo user's home under sudo). Exit 1 on any FAIL. Honest note: no
virus scan. `sudo nexus security harden --apply` writes only the weak
settings to /etc/sysctl.d/90-nexus-hardening.conf and runs sysctl -p;
`harden off --apply` removes it. History records both. Tier: kptr/dmesg
restrict, unprivileged BPF off, no redirects/source routes, syncookies,
rp_filter (written loose 2 -- VPN-safe; strict 1 also counts as fine),
fs.protected_*. Not ptrace/userns/module lockdown. New
system/security_audit.{hpp,cpp} + 7 tests.
Test: Asus and Acer: `nexus security`, `sudo nexus security`,
`sudo nexus security harden --apply`, Proton VPN still connects,
`sudo nexus security harden off --apply`.

**Acer 9 Nov: 0.1.74 gaming PASSED** -- split-lock --apply set 0, off
put it back to 1. Bug seen: a split-lock-only run printed "[ ok ] NTSync
not on yet" under "Now:"; fixed in 101 (the Now: lines show only what
the run changed; NTSync not on is "note", not "ok").

**Patch 100 (0.1.74): gaming baseline.** `nexus gaming` (also `doctor`,
old `tune`) reports NTSync, split lock, GameMode (honest: responsiveness
under load, not FPS), MangoHud, Gamescope, power profile, memory maps,
and how to measure (mangohud / gamescope -r 60 -F fsr launch options).
New: Intel split-lock penalty -- where /proc/sys/kernel/
split_lock_mitigate exists and is 1, --apply writes
/etc/sysctl.d/90-nexus-split-lock.conf (=0) and sets it now. `nexus
gaming ntsync|split-lock --apply` for one; `nexus gaming off --apply`
removes Nexus's two files (split lock back to 1). History records all.
New system/gaming.{hpp,cpp} + 5 tests. Opt-in, not default.
Test: Acer (Tiger Lake: likely has the knob) and Asus (Gemini Lake:
may not -- then the line says nothing to fix).

**Asus 9 Nov: 0.1.73 PASSED** -- `sudo nexus rollback --apply` went back
(8 Nov), plan view read both builds, a planted /etc/nexus-rollback-test
was listed "(new)"; `nexus rebase` status right; typo hint tollback.

**Patch 99 (0.1.73):**
- `nexus rollback [--apply]`: shows now / go back to (version, build
  time, digest), apps added on top that the older one lacks, and files
  in /etc changed while this version ran (mtime newer than the
  deployment's .origin and different from the other deployment's /etc,
  under /ostree/deploy/<stateroot>/deploy/<id>/etc). --apply (root)
  saves those to /var/lib/nexus/etc-saved/<time>/ first, then
  `rpm-ostree rollback`; history records it. Refuses while an update is
  staged (points to `rpm-ostree cleanup --pending`).
- `nexus rebase`: status (follows which ref, pinned or not);
  `kde|minimal` switch edition; `sha256:<64hex>` pin one build;
  `latest` follow the edition's tag again. `rpm-ostree rebase`, history.
- boot check: the test switch is now logged as "TEST: ..." and doctor
  says "Test rollback ... worked. Nothing was wrong." (no warning).
New system/rollback.{hpp,cpp} + 4 tests. Tested with stand-ins only.
Test on the Asus: `nexus rollback` (read the /etc list), `sudo nexus
rollback --apply`, restart, `rpm-ostree status`; `nexus rebase`.

**Asus 8 Nov: 0.1.72 boot check PASSED with the test switch** -- went
back by itself to the 17:30 build (● on it, 18:41 below), failures.log
written, doctor warned. The boot menu entry "(ostree:0)" is always the
default, so after a rollback it IS the older version.

**Patch 98 (0.1.72): automatic rollback when the desktop does not start.**
Own unit, not greenboot (greenboot-rs is in Fedora 44, but its checks
may run before the display manager -- a check waiting for the login
screen could then fail every update; unverified, so not risked).
nexus-boot-check.service (After=display-manager, WantedBy graphical)
runs /usr/libexec/nexus/boot-check: only for a NEW deployment (ostree
commit differs from /var/lib/nexus/boot-check/last-good); waits up to
150 s for sddm-greeter | plasmashell | lxqt-panel; pass -> remember as
good; fail with a known-good one -> log to failures.log, `bootc
rollback` (rpm-ostree rollback as fallback), reboot. No known-good ->
log only. Skipped without a display manager or with
/etc/nexus/no-boot-check. Test switch (once):
`sudo touch /var/lib/nexus/boot-check/test-fail`, update, restart ->
it should roll back by itself; `nexus doctor` then warns "Boot check".
Tested here with stand-ins only.

**Asus 8 Nov: 0.1.71 PASSED** (image builds again; doctor "Remote login:
Off"; services 42 -> 41).

**Patch 97 (0.1.71):** `--remove-service-from-zone=ssh`. Also: the
research report on other distributions is in
docs/research/distro-features-2026-11.md, summarised in ROADMAP.md as
"To consider". (Patch 96 was committed with the 0.1.69 message by
mistake; harmless.)

**Patch 96's image build FAILED (8 Nov, both editions):**
`firewall-offline-cmd --zone=public --remove-service=ssh` -> "Can't use
lokkit options with other options" (--remove-service is also lokkit's).

**Patch 96 (0.1.70):** desktop images disable sshd.service and remove
ssh from the public zone; doctor "Remote login" line (warn when sshd is
active and the firewall lets ssh in; suggests `sudo systemctl disable
--now sshd`). Existing machines: the zone change arrives only if
/etc/firewalld/zones/public.xml was never changed locally (nexus server
changes it), so doctor is how they find out.

**Asus 8 Nov: 0.1.69 PASSED** -- node v22.23.1, cargo 1.99.1, go 1.26.10,
ruby 4.0.9 from nexus-dev; `nexus dev help rust`; `remove go` (dnf's
"remove failed: /usr/bin/go" lines are golang's alternatives links,
harmless). `java -version` showed 27-ea: that is the host's layered
java-latest-openjdk from the 3 Nov install test, so dev add skipped Java.
SSHole check: sshd is glibc (libc.so.6) with usepam yes -> not affected.
BUT sshd was active with passwordauthentication yes and the public zone
allowed ssh.

**Patch 95 (0.1.69): `nexus dev`** -- languages on request: cpp, python,
js, java, rust, go, ruby (names like c++, py, node, golang, rb work).
`nexus dev add rust,go --apply` creates "nexus-dev" from
registry.fedoraproject.org/fedora-toolbox:<VERSION_ID> if needed, runs
`sudo dnf install` inside (dnf asks), exports the commands to
~/.local/bin with distrobox-export and prints each version. A language
whose main command is already on the system is skipped (C/C++ and
Python come with the development add-on). `remove <langs> --apply`
unexports and dnf-removes; `remove all --apply` deletes the box;
`shell`; `nexus dev help <topic>`: git python js java rust go ruby cpp
containers ports ssh. Refuses sudo. History records add/remove.
New system/dev.{hpp,cpp} + 4 tests. Tested with a stand-in distrobox
only; package names (java-devel, nodejs-npm, clippy, rubygem-bundler...)
are unverified until the Asus runs it.
Test on the Asus: `sudo nexus setup development --apply` (if not
installed), restart, `nexus dev`, `nexus dev add js,java,rust,go,ruby
--apply`, new terminal, `node --version; cargo --version; go version;
java -version; ruby --version`, `nexus dev help rust`, `nexus dev remove
go --apply`.

**0.1.68 PASSED on the Acer** (typo hints: cuber -> cyber, instal -> install).

**Patch 94 (0.1.68):** a mistyped command is named before any flag is
read, with the closest real one (`nexus cuber run nmap --version` had
printed Nexus's version); `nexus cyber run <tool> ...` passes every
later word to the tool (`--version`, `-h`, even `--root`); remove's
text says exported commands go with the box.

**Asus 6 Nov: 0.1.67 PASSED** -- setup cybersecurity (first try failed
only because Proton's advanced kill switch had cut the internet:
"0 of 7 installed", nothing changed), `nexus cyber create small` (apt in
Kali installed kali-tools-top10 incl. burpsuite), export nmap -> `nmap
--version` = Nmap 7.991 from the box, `remove --apply` also removed the
exported nmap (distrobox does it).

**Patch 93 (0.1.67): cybersecurity add-on + `nexus cyber`.**
- Add-on renamed security -> **cybersecurity** (profile file renamed;
  `nexus setup security` still works and becomes cybersecurity; the
  wallpaper maps to the old security picture). Same six native tools
  plus distrobox.
- `nexus cyber`: Kali's tools in a rootless Distrobox container
  "nexus-cyber" (docker.io/kalilinux/kali-rolling), sizes small =
  kali-tools-top10, medium = kali-linux-default, full =
  kali-linux-everything. `create <size> [--root] --apply` (apt inside
  shows the exact download and asks), `shell`, `run <tool> [args]`,
  `export <tool> [--app] --apply` (distrobox-export to ~/.local/bin or
  the menu), `remove --apply`. Refuses sudo (the box is the user's);
  `--root` box for Wi-Fi monitor mode / raw sockets. Legal line shown.
  create/export/remove in the user's history
  (~/.local/state/nexus/transactions.log). New system/cyber.{hpp,cpp}
  + 3 tests. Tested here with a stand-in distrobox only.
- NOT done: BlackArch (`--from blackarch`, planned), development
  add-on toolchains and `nexus dev help` (next).
Test on the Asus: `sudo nexus setup cybersecurity --apply`, restart,
`nexus cyber`, `nexus cyber create small --apply`, `nexus cyber run nmap
--version`, `nexus cyber export nmap --apply` then `nmap --version`,
`nexus cyber remove --apply`.

**Asus 4 Nov: 0.1.66 PASSED** (vpn check complete).

**Asus 4 Nov: 0.1.65 PASSED** -- Proton advanced kill switch "On";
disconnected: "kill switch is blocking". Bug: IPv6 routed into
pvpnksintrf1 (Proton blocking IPv6) showed as LEAK. **Patch 92
(0.1.66):** IPv6 into pvpnksintrf*/ipv6leakintrf* = "Blocked by Proton
VPN", ok. +1 test.

**Patch 91 (0.1.65):** any pvpnksintrf* = Proton's kill switch (no root
needed); disconnected with the kill switch blocking (route into
pvpnksintrf*) is reported as the kill switch working, not "no VPN".
+2 tests. Test: `nexus vpn check` (no sudo) with Proton connected, then
disconnect Proton (kill switch on) and run it again.

**Asus 3 Nov: 0.1.64 vpn check PASSED** with no VPN and with Proton
(proton0: IPv4, IPv6, DNS 10.2.0.1 + 2a07:b944::2:1 all inside). Bug:
Proton's ADVANCED kill switch is `pvpnksintrf1`, only `...0` was known
-> "Off". (nft tables there: netavark, firewalld, nm-wg-proton0.)

**Patch 90 (0.1.64): `nexus vpn check`** (also plain `nexus vpn`; was
`keys`). Read-only, sends nothing. Lines: VPN (which kind, on which
interface: Mullvad, Proton VPN, Tailscale, NordVPN, WireGuard, OpenVPN),
Traffic (`ip route get 1.1.1.1`), IPv6 (`ip -6 route get`: LEAK when it
leaves outside the tunnel), DNS (resolvectl: servers actually used --
"~." links win, else +DefaultRoute links + global -- each checked with
`ip route get`; LEAK when outside), Kill switch (Proton pvpnksintrf0,
Mullvad lockdown-mode, else `nft list ruleset` as root: `oifname !=
"<tun>" ... reject|drop`). Exit 1 on a leak. Not checked: the public
address (needs a server). New system/vpn_check.{hpp,cpp} + 13 tests.
Tested here with stand-in ip/resolvectl only. Test on the Asus: with no
VPN, then with Proton/Mullvad (free tiers) or the Acer's WireGuard,
plain and with sudo.

**Asus 3 Nov: 0.1.63 PASSED** -- typo hint (java-lastest -> java-latest),
install staged with dnf agreeing, `sudo dnf install vlc` showed Fedora's
read-only error then the Nexus hint, doctor all ok with the new Updates
line. Auto `dnf makecache` not exercised (lists were present).

**Patch 89 (0.1.63), not yet on the Asus:**
- `nexus install <typo>`: "No package named X. Did you mean Y?" (new
  system/suggest.{hpp,cpp}, 6 tests; java-lastest-openjdk ->
  java-latest-openjdk). With no package lists read it says so instead
  of guessing.
- install/setup/options/source as root fetch the package lists
  themselves (`dnf makecache -q`) when none are there; without root
  they say "run it with sudo and it fetches them first".
- /etc/profile.d/nexus-dnf-hint.sh: interactive `dnf`/`sudo dnf`
  install/remove/upgrade that FAILS is followed by the Nexus command
  for it. dnf itself runs unchanged; `command sudo dnf` bypasses.
- doctor: Updates suggests `nexus update` (was `sudo bootc upgrade`,
  which bypasses history); the "Unused ?" line is hidden when it has
  nothing to judge. `nexus guide` UPDATING rewritten around `nexus
  update`.
Test on the Asus: `nexus install java-lastest-openjdk`; `sudo dnf
install vlc` (dnf's error, then the hint); `nexus doctor` (Updates line,
no Unused line).

**Asus 1-2 Nov: 0.1.61 + 0.1.62 PASSED.** `grep makestep
/etc/chrony.conf` -> `makestep 1.0 -1`; timedatectl "System clock
synchronized: yes"; doctor all ok incl. the new Clock and Time zone
lines (zone [time zone removed], so no New York nudge -- that path untested
on hardware); `nexus-timezone pick` runs; KDE back on 0.1.62 (no
layered libglvnd-gles needed). The 0.1.62 update came through `nexus
update` (history: "update -> Nexus 0.1.62 [applied]"), not by itself.

**Patch 88 (0.1.62):** libglvnd-gles in every desktop image; the
build fails if libGLESv2.so.2 is missing. Lesson: a weekly rebuild
can break the desktop with no Nexus change -- test the KDE image in
the VM before updating the Asus.

**Asus 1 Nov, 0.1.61 KDE: BLACK SCREEN after update.** Fedora's
weekly updates brought KDE Plasma 6.7.5 -> 6.8.2 (no kernel change).
TTY3 login worked; sddm running; kwin_wayland 6.8.2 dumped core:
"Couldn't open libGLESv2.so.2" (KWin opens it at start, no package
requires it, weak deps are off). Rolled back to 0.1.59 from the boot
menu (0.1.60 was never installed on the Asus: two deployments kept).

**Two bugs found 1 Nov -- fixed in patch 87 (0.1.61), not yet on the Asus:**
1. CLOCK: chrony's `makestep 1.0 3` only steps the clock in its first
   3 checks, so a laptop that wakes with a wrong clock never catches
   up (the Asus sat 3 days behind; Firefox then rejected every HTTPS
   cert). Fix: the image's /etc/chrony.conf says `makestep 1.0 -1`
   (set straight whenever >1 s off; the build fails if the line is
   not there exactly once). `nexus doctor` now reads `chronyc
   tracking`: more than a minute behind network time is FAIL, ahead
   is warn, both with `sudo chronyc makestep`.
2. TIME ZONE: with nothing chosen in the installer, the machine ends
   up America/New_York. Fix: `nexus-timezone check | pick | keep`.
   `pick`: type a city, choose from the matching zones, confirm
   (sudo). Setting or keeping a zone writes /etc/nexus/timezone-chosen.
   Until then: a note at first boot, one notification per person 2 min
   after login (button opens `pick` in a terminal), and a "Time zone"
   warn line in `nexus doctor`. No online lookup (auto stays opt-in).
   Test on the Asus: `timedatectl` -> `System clock synchronized: yes`;
   `grep makestep /etc/chrony.conf`; `nexus doctor`; `nexus-timezone
   pick`. The notification only shows on a machine still on New York.

**Verified Asus (1 Nov):** Minecraft server passed -- `Done (13.0s)`,
rcon `list` answered, `nc` from the Acer reached 25565. Website reached
from the Acer (`curl -I` -> 200 from Caddy); the phone failure was the
phone (Firefox HTTPS-Only / guest Wi-Fi), not Nexus. `nexus server
remove minecraft --apply` removes the unit, keeps the world.

**Patch 86 (0.1.60): `nexus specs`.** The machine in one screen: the
Nexus node-graph logo in colour + a 16-colour and true-colour test
bar, then host, model, Nexus version/edition, base, kernel, uptime,
desktop, resolution, shell, CPU, GPU(s), RAM, disks, battery, and the
Nexus-only lines (Secure Boot, encryption, firewall, NTSync, add-ons,
image signature, build date). All read from /proc, /sys, os-release
and rpm-ostree -- nothing installed, nothing guessed; a failed read
goes to "Could not read:", never shown as a value. `--plain` drops
colour (bug reports), `--json` for scripts. Colour only when stdout is
a terminal. New system/specs.{hpp was already there, cpp new} + 9
specs_test cases. 591 tests pass. Tested here (container: fields with
no data correctly drop out); the full picture shows on the Asus.

**Patch 85 (0.1.59):** baresip (SIP calls, scriptable from Python;
Pop offers it too) + Opus + PipeWire or PulseAudio module in the
desktop image, so people can build calling on it with nothing to add.

**Asus 29 Oct: `nexus server add website <folder> --apply` WORKS** on
the Asus itself (Caddy on 8080, port opened). The phone did not load
it -- most likely the phone was on mobile data or its VPN (to confirm).
Hosting from home for everyone is not done: it needs a domain, port
forwarding and a public IP (CGNAT often), and it shows the home IP.
Planned: `nexus server publish` through a tunnel (see docs/ROADMAP.md).

**Asus 28 Oct: Nexus 0.1.57 (KDE) next to Pop!_OS 24.04 PASSED.**
Pop shrunk by hand in the installer console (the same steps as the
make-room code: resize2fs 114G, sfdisk -N 3 to 117760MiB, resize2fs;
e2fsck -f -n clean), then the installer planned Nexus by itself into
the 114.5 GiB gap (p5-p7, / encrypted 111.9 GiB). `sudo nexus dualboot`
found "Pop!_OS 24.04 LTS ... started by /EFI/systemd/systemd-bootx64.efi
on /dev/nvme0n1p1" -- systemd-boot chainload works; `dualboot 1
--apply` restarted straight into Pop (Secure Boot off: Pop's
systemd-boot is unsigned).
Restarting Pop returns to Nexus; `nexus server` says "Firewall: on";
the disk password is asked at Nexus's start (its / is encrypted).

**Asus 28 Oct, 0.1.57 KDE ISO next to Pop (229.5 GiB ext4, 13.6 GiB
used):** the plan was right ("could keep 115 GiB and free 114.5 GiB")
but "Making room stopped: FileNotFoundError" -- the installer has no
fgconsole/chvt. **Patch 84 (0.1.58):** switches consoles with the
kernel's VT_ACTIVATE/VT_WAITACTIVE ioctls; checks e2fsck, resize2fs,
sfdisk exist before asking. The question screen itself is still
untested (next: a VM with a full ext4 disk).

**Weekly build #53 failed** on patch 82: firewall-offline-cmd exits 16
(ZONE_ALREADY_SET) when the zone is already public. **Patch 83
(0.1.57)** sets zone/services only when not already so, and adds
**making room** to the installer %pre: one internal disk, UEFI, GPT,
under 30 GiB free -> an unencrypted, unmounted ext4 partition that can
give enough (keeps used+20 GiB and at least half) is offered on tty6:
"<PRETTY_NAME from its os-release> uses the whole disk ... Type YES".
Only on mains power (or no battery), only after e2fsck -f -p is clean;
resize2fs below target, sfdisk -N <n> to target, resize2fs to fill;
any failure or no YES in 120 s -> the installer asks as before. Tested
here on a loop disk shaped like Pop's (EFI, full ext4, swap at the end):
300 MB file intact (sha256), e2fsck clean, free space appeared between
the ext4 and swap. Not yet on hardware: Asus left with Pop on the whole
disk (229.5 GiB /, 11 GiB used) as the test case.

**Patch 82 (0.1.56):** firewalld installed and on in every image,
default zone public + dhcpv6-client, mdns, samba-client, kdeconnect (not
FedoraWorkstation, which opens every port >1024); `nexus server` opens
and closes its own ports. Unknown `nexus server` options suggest the
right one ("--accept-elua" -> "Did you mean --accept-eula?").

**Asus 24 Oct (0.1.55):** hosting add-on installed ("already
satisfied" after); `nexus server` status ok; Cockpit `--apply` done
(browser login not yet confirmed); Minecraft and website only
previewed. Found: **no firewall at all** (firewalld not installed).

**Patch 81 (0.1.55): `nexus server`** -- servers as Podman Quadlet
containers (/etc/containers/systemd/nexus-<name>.container ->
nexus-<name>.service, started at boot, Restart=always; data in
/var/lib/nexus/servers/<name>, kept on remove). `nexus server` lists
them (kind, state, ports), the LAN address, firewall and Cockpit state.
`add minecraft` (itzg/minecraft-server, Java; needs --accept-eula,
nothing ticks Mojang's EULA for you; memory 40% of RAM in 256 MB steps,
1024-4096 MB -> 1280M on the Asus; --port, --memory), `add website
<folder>` (Caddy 2, copies the folder to .../site, plain http on 8080
or --domain for HTTPS on 80/443; adding again updates the files),
`logs`, `backup` (stop, tar.gz to /var/lib/nexus/backups, start),
`remove` (data stays, ports closed), `cockpit` (enable cockpit.socket +
firewall service). Ports opened only when firewalld runs. Everything
behind --apply and in history. New add-on **hosting** (podman, cockpit,
cockpit-podman, firewall) offered on both editions. Not yet tested on
hardware. Lanewright is NOT tested on Nexus (the maintainer, 23 Oct: keep it
separate).

**Patch 80 (0.1.54):** after --apply, `nexus gaming` prints NTSync's
new state (the report above it is from before the change).

**Patch 78 (0.1.52):** `nexus setup --apply` that installs anything
removes setup-not-chosen. **Patch 79 (0.1.53):** installed Flatpaks
count as met in the `nexus setup` list and `nexus profile check`
(gaming showed 4/11 missing = Steam, Heroic, Lutris, ProtonUp-Qt;
media 1/2 = VLC); any `nexus setup --apply`, also "already is what you
asked for", writes /etc/nexus/wallpaper and clears the reminder; new
`nexus gaming [--apply]`: reports NTSync, GameMode, MangoHud, Gamescope,
power profile, vm.max_map_count; --apply writes
/etc/modules-load.d/nexus-ntsync.conf and loads ntsync (history).
Asus 23 Oct: all four checks PASSED (kernel 7.2.11-200.fc44, ntsync
module present, /dev/ntsync crw-rw-rw- root, GameMode 1.8.2).

**Patch 77 (0.1.51): first boot asks once.** One minute, then the login
screen; a skip, no answer or no network all count as asked
(/var/lib/nexus/setup-complete) and leave /var/lib/nexus/setup-not-chosen;
desktops get one notification per person a minute after login
(nexus-setup-reminder user timer, "Choose add-ons" button opens
/usr/libexec/nexus/choose-add-ons in Konsole/QTerminal). Only a missing
or broken console is asked again. Tested in the VM (minimal) and on
the Asus.

**Patch 76:** the monthly Fedora check asks Bodhi (state=current) which
releases are out; issue #1 "URGENT: Fedora 44 near EOL" was a false
alarm (quay.io carries development tags 45/46). Run 19 Oct: "Released
Fedora versions: 43 44".

**Repo (patch 75):** new README (download table, disk warning, commands,
how it is built), SECURITY.md (private vulnerability reports enabled),
CONTRIBUTING.md, docs/logo.svg. About box + topics set. Profile README
repo DAVIDOSDAS-official. Leftover HANDOFF.md.orig/.rej removed.

**Released 18–19 Oct:** archive.org/details/nexus-core-preview3 (KDE,
0.1.50, 3.2G, sha256 0a353971bd5206786f0b9539bddc6c83a71bc282331fd8e9af285d462e36bfc1)
and archive.org/details/nexus-core-minimal-preview3 (0.1.49, 2.9G, sha256
3a551a20bb6ec81bba2442ab7ade32685e4862f19fc20a4ecd62f4d9d3dccdc8), both
in Community Software. KDE ISO tested in the VM first (install, boot,
`systemctl --failed` 0, `nexus doctor` all ok). Nexus website v5
(release.js Preview 3, dual-boot callout and limits, Shop / Next to
your Linux / gamecheck panels). GitHub release `preview3` (Latest, on
38f9a3f). Portfolio updated (compact Nexus card, Preview 3 metadata,
footer mail icon removed). Bing Webmaster Tools verified for both sites.

---

## From HANDOFF.md as it stood on 31 December 2026: the head

# Nexus-CORE — status

Updated 31 December 2026. Paste this at the start of a new session; it is
written for someone picking the project up cold.

**Version 0.2.45** (patches 1–178 and 180–183, on the branch var-label-lines, from main c92d4db; 179 is on continuity-plan). **973 automated tests**: 968 passed, 5 skipped here (they need `rpm` or root in a throwaway machine), 0 failed (31 Dec, on Pop!_OS, branch var-label-lines, normal and sanitizer builds). The newest work is the last entries of "Since Preview 3" below; the full project record is NEXUS-CORE-MASTER.md (kept outside the repo).
**Preview 3 released 18 Oct 2026** (KDE 0.1.50, minimal 0.1.49).
Preview 2: 8 Oct (0.1.34). Since Preview 3, see "Since Preview 3" just
below.

## Since Preview 3 (17–23 October)

---

## From HANDOFF.md: queued notes and the Preview 4 plan (October to November 2026)

Done in 89 (was queued): `nexus install` should fetch the package list itself
(not make the user run `dnf makecache`) and give a "did you mean"
hint for a mistyped package (java-lastest -> java-latest-openjdk);
plain `sudo dnf install` should point to `sudo nexus install`.

**Promotion:** 25 s vertical dual-boot video (TikTok/IG/X/LinkedIn).
r/Fedora: standalone project posts are not allowed (rule 4: weekly
Project Showcase thread; screenshots Saturdays only) -- posted there.
**Reddit removes every netlify.app link site-wide**: link GitHub only
on Reddit; an own domain would fix it. Next: r/linux, Universal Blue
forum, r/unixporn on a Saturday, DistroWatch later.

**Preview 4 plan:** 1) first boot once DONE, 2) gaming DONE, 3) server:
Cockpit, `nexus server add minecraft|website|app`, status/logs/backup,
firewall + SSH, honest about port forwarding, 4) VPN: `nexus vpn check`
(route + DNS leak), kill switch, Mullvad/Proton/Tailscale setup. Then
Development (toolchains, `nexus dev help <topic>`, opt-in Kali container
small/medium/full) and **Showcase**: "insane UI for everything, desktop
to terminal, like from another universe" incl. a graphical add-on
picker. Later: NVIDIA (separate image + MOK signing key, needs NVIDIA
hardware to test), Nexus share (on LocalSend's protocol so phones
work), multi-user, Nexus-pet, greenboot, minimal < 600 MB.

**Next test on the Asus:** Pop!_OS next to Nexus. Secure Boot off
(Pop's systemd-boot is unsigned), Pop first via Custom (Advanced) with
30+ GB left empty, no encryption, then Nexus; `nexus dualboot` knows
systemd-bootx64.efi but it is untested.

---

## From HANDOFF.md: the sections after the changes (31 December 2026)

## What it is

Two things built together:

- **`nexus`**, a C++ tool that explains the system instead of hiding it.
  You ask for a capability ("a web browser"), it shows every way to get
  one and what each costs, checks the plan with the real package
  manager, then hands the work over. **Nexus decides and explains;
  dnf, rpm-ostree and flatpak do the work.** Nothing changes without
  `--apply`.
- **Nexus-CORE**, a Fedora 44 bootc image built around it: signed
  images, updates that can be undone from the boot menu, add-ons chosen
  at first boot.

## Released

| Edition | Desktop | Release |
|---|---|---|
| KDE | KDE Plasma | Preview 1 (0.1.16), 27 Sept — archive.org/details/nexus-core-preview1 |
| Minimal | LXQt on labwc (login screen on Miriway) | Preview 1 (0.1.22), 2 Oct — archive.org/details/nexus-core-minimal-preview1 |
| Server, tiling | — | parked |

- Website: https://nexus-core-davidosdas.netlify.app. Version 3 is
  deployed (5 Oct): edition chooser, feedback form, interactive demos
  (simulations, labelled as such), local fonts, security headers.
  Scripts must live in `.js` files: the security headers block scripts
  written inside the HTML.
- Images: `ghcr.io/davidosdas-official/nexus-core:kde` and `:minimal`,
  signed with cosign, built by GitHub Actions weekly and on "Run
  workflow" (both editions each run). Each image carries a
  `nexus.version` label (set by the build command from CMakeLists.txt).

## Preview 2 — released 8 October

| Step | Minimal | KDE |
|---|---|---|
| Image 0.1.34 built | yes | yes |
| ISO built ("Boot menus made quiet: 3 of 3") | yes | yes |
| VM: disk-password keyboard plain `us` for English + Serbian | **yes** (log: "console keymap: us-acentos ... changed to us") | **yes** (password `test'test1` unlocked) |
| VM: installer boots without the long `[ OK ]` list | **yes** (5 Oct) | "3 of 3" at build; not filmed |
| sha256 | 194f80f80fbc1636fc6f9c3e2b6e8bd1417086b6251c6f7acece347f05c8be15 | b852af8b5c7f868c9943f5bea5f00f8cf1f844a065b6b4171c0381946afeb1b3 |
| Upload: archive.org/details/nexus-core-minimal-preview2, …/nexus-core-preview2 | done (2.8 G) | done (3.1 G) |
| Website v4 (release.js, release notes) | deployed | deployed |

ISOs are kept in `~/nexus-isos/` (the build moves and later deletes
`output/`). Names: `nexus-core-minimal-preview2.iso`,
`nexus-core-preview2.iso`.

## Every command

Nothing changes without `--apply` (and `sudo`); everything else only reads.

**Everyday**
- `nexus` — this machine in a few lines
- `nexus guide` (or `help`), `nexus --help`, `nexus --version`
- `nexus doctor` — health: clock, memory, storage, services, packages
- `nexus history` — what changed and when, with system versions
- `nexus update` / `sudo nexus update --apply` — what is new; take it

**Language**
- `nexus language` — language, keyboard and packs side by side
- `nexus language list` — the 101 languages Fedora offers
- `nexus language add <name>` — fonts, spell checker; `--apply`
- `nexus language set <name or locale>` — menus and formats; `--apply`

**Add-ons and installing**
- `nexus setup [add-ons]` — media, school, development, vpn, security, gaming (KDE)
- `nexus install <thing>` — plain-words preview; `--apply`
- `nexus options <thing>` — every way to get it, with costs
- `nexus plan <thing>`, `nexus remove <package>`, `nexus source <package>`,
  `nexus container <package> [--from-distro d]`

**Understanding the system**
- `nexus why <package>` — image, added by you, or needed by something
- `nexus inspect <package>`, `nexus what-provides <capability>`
- `nexus largest [count] [--unused]`, `nexus services [--all]`
- `nexus hardware`, `nexus secureboot`
- `nexus scan`, `nexus gaps [kind]`, `nexus conflicts`

**Games**: `nexus gamecheck <name or Steam id>`, `nexus gamecheck --identifiers` — reports only.

**Dual boot** (0.1.44): `nexus dualboot` — the systems on this disk
(names need `sudo`); `sudo nexus dualboot add --apply` — put them in the
boot menu; `sudo nexus dualboot remove --apply`; `sudo nexus dualboot 1
--apply` — restart into system 1, once. `--disk /dev/sdX` (0.2.0) also
looks at that USB or removable disk; without it they are left out.

**Nexus Shop** (window, desktops only): `nexus-shop`, or "Nexus Shop" in the menu.

**VPN**: `nexus vpn keys`, `nexus vpn config --address A --peer-key K --endpoint H:P`

**Profiles (image building)**: `nexus profile list | show <name> | check <names>`,
`nexus image <profile>`, `nexus solve <capability>`

**Options**: `--apply`, `--yes`, `--explain`, `--commands`,
`--with-available`, `--with-flatpak`, `--from <source>`, `--arch <arch>`
(plus developer options for reading other systems' package data).

## How updates work (decided 4 Oct)

Checked once a day, **installed only when asked**, never a restart by
itself.

- A timer in each person's session (`nexus-update-notify`, 10–15 min
  after login, then daily) compares the image the machine runs with the
  registry's (fingerprints via skopeo; no password) and sends a
  notification once per new version. It stays until closed.
- Weekly rebuilds with the same Nexus version show as
  "Nexus 0.1.34, rebuilt with Fedora's latest updates".
- `sudo nexus update --apply` stages the new system version (in effect
  at the next restart; the old one stays in the boot menu) and updates
  Flatpak apps.
- Fedora's `bootc-fetch-apply-updates.timer` is masked (it restarts by
  itself, and fails silently with added packages); rpm-ostree's
  automatic check is off (it missed new Nexus images).
- The boot menu waits 5 seconds (Fedora: 1), written once to
  `/boot/grub2/custom.cfg`.
- Missed notifications: the bell by the clock keeps the last 10 on
  minimal (LXQt's own feature); KDE has its own bell.

## Dual boot — how it works (tested on the Asus, 12 Oct)

Nexus next to another **Linux** (never Windows). Tested with Linux Mint
22.3 on the Asus, Secure Boot on. **Not released yet: Preview 3.**

**Installing next to another Linux** (0.1.43+ ISO):
1. The other system is already installed, with at least **30 GiB of
   free space in one piece** next to it (UEFI, GPT disk). Mint's
   installer: "Something else", leave the space free.
2. Start the Nexus USB. The installer finds the other system on its
   own and plans Nexus into the free space with **its own** EFI
   partition (600 MB), `/boot` (2 GB) and an encrypted system. The
   other system's partitions are not touched. (`/tmp/nexus-disk.log`
   in the installer says what it decided.)
3. It asks for the disk password straight away. Then keyboard, user,
   **Begin Installation. Do not open Installation Destination** —
   pressing Done there throws Nexus's plan away (0.1.45: the installer
   then stops early with a plain message instead of failing at the end).
4. After installing, the laptop may still start the other system: the
   new Nexus entry lands below it in the BIOS boot list. Fix once in
   the **BIOS Utility (F2 on the Asus) → Boot Priority: drag Fedora
   (the Nexus entry) to the top → F10 save**. (0.1.46: the installer
   fixes the entry and puts Nexus first itself -- to be tested.) From then on **every restart starts
   Nexus**.

**Using it:**
- `sudo nexus dualboot` — lists the systems: "1  Linux Mint 22.3,
  not encrypted, 95.4 GiB, started by /EFI/ubuntu/shimx64.efi".
- `sudo nexus dualboot add --apply` — Mint appears at the bottom of
  Nexus's 5-second boot menu ("Linux Mint 22.3"). Pick it with the
  arrow keys.
- `sudo nexus dualboot 1 --apply` — **one line from Nexus straight
  into Mint**: restarts with Mint already chosen, once; the next
  restart is Nexus again. No arrow keys, no BIOS.
- The BIOS boot list (F2 → Boot menu → ubuntu) still starts Mint too.

**How it works inside:** each entry in `/boot/grub2/custom.cfg`
(between `### BEGIN/END nexus dualboot ###`) hands over to the other
system's own signed loader on its own EFI partition (chainload), so
Secure Boot stays on and nothing of the other system changes. The
Asus ignores the firmware's "start this next" (BootNext), so
`nexus dualboot 1` uses GRUB's next_entry, handled in Nexus's block.

**Known:** Mint on the Asus sometimes starts to a "melting" logo and a
white screen (Intel Gemini Lake graphics, "FIFO underrun" in Mint's
log). Mint's own problem on this laptop: it happened on the maintainer's first
Mint install before Nexus existed; not caused by the handover.

**For the website and a video (Preview 3):**
- "Install Nexus next to your Linux. It finds the other system, takes
  only the free space, and never touches the other system."
- "One command from Nexus into Mint: `sudo nexus dualboot 1 --apply`.
  The next restart is Nexus again."
- Show: `nexus dualboot` listing both systems; the boot menu with
  Linux Mint at the bottom; the one-line switch.
- Say honestly: Linux next to Linux only (no Windows); tested with
  Linux Mint on one laptop; the BIOS step until the installer does it.

## Tested on real hardware

**Asus laptop** (3.6 GB RAM, Secure Boot on), minimal edition: login,
desktop, battery, wallpaper, Alt+Shift us / Serbian Latin, add-ons,
`nexus language set sr_RS.UTF-8@latin` (menus switched, keyboard
untouched), `nexus update` and the daily notification, the 5-second
boot menu, gamecheck (Elden Ring, CS2, Fortnite).

**Asus, dual boot** (12 Oct): 0.1.43 installed next to Linux Mint 22.3;
0.1.44 `nexus dualboot` list/add/1; Mint from the menu, by
`dualboot 1`, and from the BIOS; Secure Boot on.

**VM** (2 GB): installer, first boot, add-ons, labwc session, keyboard,
disk-password keymap fix (0.1.34 ISO, 5 Oct).

## Next

**Fedora 45, Phase A (branch `f45`, 5 Dec, committed locally in two
commits, not pushed; version bumped to 0.2.27 when main was merged in, patch 160).** `f45` was
fast-forwarded to main's 478ae70 (README, Preview 4) first, so it
carries that commit; README.md's "Fedora 44" line is "Fedora 45" on
`f45` only. Items 1-5 of the proposal
below, plus three problems the F45 build found that the research did
not. Nothing was published; no tag anywhere was touched.

*Changed:*
- `image/Containerfile`: `ARG FEDORA_VERSION=45`. Count Me moved into
  `image/countme/nexus-countme-off` (installed as
  /usr/libexec/nexus/countme-off): every folder dnf5 reads
  (/etc/yum.repos.d, /etc/distro.repos.d, /usr/share/dnf5/repos.d),
  file by file, an empty folder skipped; fails if Count Me survives,
  if a file cannot be read, or if there are no .repo files at all.
- `image/check-add-ons.sh`: the same three folders, file by file.
  Found on the way: its old `grep -ls ... /etc/yum.repos.d/*.repo`
  exits 2 on an empty glob even when another file has countme=1, so
  the check passed having read nothing (checked in fedora:45).
- **Not in the proposal: `image/signing/merge-policy.py`.** Fedora 45
  has no /etc/containers/policy.json (containers-common 0.70 ships
  /usr/share/containers/policy.json, default accept-anything); both
  builds stopped there with FileNotFoundError (failed closed). It now
  starts from /etc if present, else /usr/share, and always writes
  /etc/containers/policy.json, which containers/image reads first and
  Nexus's rebase/doctor/update read. Ledger section 13, F45-1.
- **Not in the proposal: rpm epoch rule (`system/src/rpm_version.cpp`).**
  check-add-ons failed the `development` add-on on F45: "nothing
  available provides cmake". F45's cmake-data needs
  `emacs-filesystem >= 31.1` and F45 has `1:30.2`; rpm and dnf say
  yes (epoch 1 beats an unnamed epoch, which is 0), Nexus dropped the
  provided epoch and said no. Measured with rpm 6.1 and dnf5 on F45
  using test packages (provider 2:1.0: `>= 1.1` met, `>= 0.9` met,
  `= 1.0` not, `< 1.1` not). `compareRpmConstraint` now counts the
  provided epoch. This is older than F45: it changes answers on F44
  too, wherever a constraint names no epoch and the provider has one.
  **pacman deliberately unchanged** (`pacman_source.cpp` keeps the old
  rule): pacman's own behaviour was not measured; it is probably the
  same mistake. Open item.
- Lists regenerated: same packages for minimal, kde and showcase, 0
  UNRESOLVED; the only diff is minimal.rpm.list losing a hand-written
  "checked against Fedora 44" comment.
- Docs re-checked and changed: README.md, CLAUDE.md, nexus-status.md
  (Fedora 45), image/README.md (`fedora-bootc:45`, both examples run
  on 45), image/verify-packages.sh (reads the version from the
  Containerfile instead of 42), fedora-version-check.sh (section name).
  Left as they are: comments recording what was checked on 44.
  verify-packages.sh on 45 reports `plasma-workspace-wayland` and
  `nikto` missing: missing on 44 too; its hand-kept list is stale.
- Tests: `CountMeOffBothRepoFolders` (runs the old step: works on an
  F44 layout, fails on F45; shows the old check's silent pass),
  `SigningPolicyMergedOnBothLayouts` (fails on the old script),
  `RpmVersionTest.AMissingEpochInAConstraintIsEpochZero`;
  `ConstraintIsComparedAtItsOwnPrecision` changed for the epoch rule.
- docs/SECURITY-LEDGER.md: section 13 (F45-1..3).

*Verified (5 Dec, Pop!_OS + podman):*
- ctest normal, before the epoch fix: 882, 0 failed, 5 skipped
  (nexus-test-logs/ctest-0.2.25-f45-20261205-114443.log); sanitizer
  build, same code: 882, 0 failed, 5 skipped
  (ctest-san-0.2.25-f45-20261205-115027.log).
- ctest normal, final code: **884, 0 failed, 5 skipped**
  (ctest-0.2.25-f45b-20261205-142039.log). The two rpm-agreement
  tests skipped here (no rpm) passed in a fedora:45 container, with
  all RpmVersionTest (17/17).
- Base stage on fedora-bootc:45: "Count Me: off (5 repository files
  checked)" (f45-build-base-20261205-114437.log).
- Both editions built on F45 (`localhost/nexus-os:f45-kde`,
  `f45-minimal`): "Redistribution: Fedora packages only", splash in
  the initramfs for 7.3.6-300.fc45, "Signing: ghcr.io/davidosdas-official
  requires the Nexus key" from /usr/share/containers/policy.json.
- check-add-ons, final code, images rebuilt one at a time:
  **f45-kde: all 8 add-ons can be installed; f45-minimal: all 7**
  (minimal offers no gaming, by design), exit 0, Firefox/NetworkManager
  privacy ok, "Count Me off (dnf: countme = 0)"
  (f45-check-add-ons-kde-20261205-144354.log,
  f45-check-add-ons-minimal-20261205-145805.log). Before the epoch fix
  development failed on both (cmake).
- Signing on F45 (skopeo in fedora-bootc:45): /etc policy read first;
  merged policy + /etc/containers/registries.d/nexus-core.yaml accepts
  nexus-core:kde-0.2.25, refuses nexus-core-testing:unsigned-test.
- Sanitizer build, final code: **884, 0 failed, 5 skipped**
  (ctest-san-0.2.25-f45-final-20261205-150101.log).
- The signature policy in the F45 image (and in 0.2.24 on F44):
  default reject, `oci-archive`/`oci`/`containers-storage` accept
  anything, only `docker` under ghcr.io/davidosdas-official needs the
  key. The F45 image's skopeo copies an unsigned oci-archive under it.

*Not verified:*
- Anything on a booted F45 machine: install, upgrade from 0.2.25,
  rpm-ostree layering of RPM Fusion add-ons, rpm-ostree/bootc reading
  the merged policy (same library as skopeo, through
  containers-image-proxy), Count Me silent on the network.
- The ISO. pacman's epoch rule.

*Publishing an F45 test build without moving :kde or :minimal (found,
not run):* machines follow `ghcr.io/davidosdas-official/nexus-core`
(the repository variable IMAGE_NAME is `nexus-core`; the
`nexus-core-testing` package is old, 0.1.x). **Do not dispatch
weekly-image.yml on `f45`:** its build job pushes to
`nexus-core:kde-unsigned`/`minimal-unsigned` (the real staging tags),
and its sign job cannot run there anyway (the `release` environment
deploys from `main` only). The way that touches no edition tag:
`STAGE=1 PROFILE=f45-kde ./image/publish.sh` pushes
`localhost/nexus-os:f45-kde` to `nexus-core:f45-kde-unsigned`; then
`image/promote.sh` with `PROFILE=f45-kde` and that digest signs it and
moves only `f45-kde` and `f45-kde-<version>` (it needs the cosign key
on the machine that runs it). A VM on 0.2.25 then takes it with
`sudo nexus rebase sha256:<digest> --apply` and comes back with
`sudo nexus rebase latest --apply`. Machines check signatures for the
whole of ghcr.io/davidosdas-official, so an unsigned test build would
be refused.

**PROPOSAL, not started: move from Fedora 44 to Fedora 45 (researched
5 Dec, no code changed).** Fedora 45 is released (Bodhi: "current",
end of life 8 Dec 2027). Fedora 44 ends 2 Jun 2027, so there is time.
The move is not urgent, but it is not a one-line bump either.

*What was found (all checked on 5 Dec unless marked):*
- `quay.io/fedora/fedora-bootc:45` exists. Index digest
  `sha256:a3f8ccb823b77c6cb2516e0b4c8d10257422d3a622745213ba6b06b19d2dabeb`,
  amd64 manifest `sha256:8917ecef1e1158ecdf2fc94c5eef278afe0fb4efdb572d6cde46cd08bbddd493`,
  version 45.20261205.0, kernel 7.3.6-300.fc45. The tag moves daily,
  so these digests are a snapshot.
- Inside it: rpm 6.1.0, rpm-ostree 2026.3, bootc 1.17.1, dnf5 5.4.9,
  openssl-libs 4.0.3, Python 3.15, Anaconda 45.30 (in the repos).
- **The build breaks on F45, loudly.** Fedora's `.repo` files moved
  from `/etc/yum.repos.d/` (now empty) to `/usr/share/dnf5/repos.d/`,
  and so did RPM Fusion's. The Count Me step in the Containerfile runs
  `sed -i ... /etc/yum.repos.d/*.repo` under `set -eu`; run as is in
  fedora-bootc:45 it says "can't read" and exits 2. `fedora.repo`,
  `fedora-updates.repo` and `fedora-updates-testing.repo` there carry
  `countme=1`. The dnf5 override (`[*] countme=0`) still applies to
  dnf5, and rpm-ostree's binary names all three directories. The timer
  stays masked. image/check-add-ons.sh greps the same old path and
  would pass with nothing to look at.
- **Signatures: enforcing.** rpm's `%_pkgverify_level` is `all` (F44:
  `digest`). In a fedora:45 container a plain `rpm -i` of a RPM Fusion
  package whose key was not imported fails with "does not verify:
  NOKEY", exit 1 (`_pkgverify_level digest` lets it through, exit 0).
  What still works: `dnf install` of the two rpmfusion-*-release RPMs
  by URL (the same lines as the Containerfile), and a following
  `dnf install` from RPM Fusion, which imports its key from
  `/usr/share/pki/rpm-gpg/` and installs. The codecs profile's packages
  (libavcodec-freeworld, gstreamer1-plugins-bad-freeworld/ugly,
  mesa-va-drivers-freeworld, intel-media-driver) all resolve on F45.
  Nexus has no raw `rpm -i`/`-U` and no `--nosignature` anywhere.
  **Not checked:** `rpm-ostree install` (the codecs, Steam and gaming
  add-ons on an installed machine) and `rpm-ostree override remove
  ... --install` under the new default. That needs a booted F45 image.
- **OpenSSL 4.0: no direct effect.** Nothing in system/, cli/, core/,
  gui/ or hardware/ links or calls openssl (no find_package, no
  `"openssl"` argv). `build/cli/nexus` links only libstdc++/libm/libgcc
  /libc. The Shop uses Qt6 Gui/Qml/Quick only. Indirect: Nexus runs
  curl, rpm-ostree, bootc, cryptsetup and ssh, which link
  libssl/libcrypto.so.4 in F45. That is Fedora's own build, so it is
  fine as long as Fedora's packages work. Third-party binaries built
  against OpenSSL 3 need Fedora's `openssl3-libs` compat package (not
  in the bootc image). Not checked: what the Shop's Flatpaks or
  RPM Fusion's Steam bring.
- **Anaconda (installer).** F44 is still at 44.30-2 (f44-updates), so
  the "wait for >= 44.34" item never landed on F44. F45 ships 45.30:
  `inst.pauseatsummary` is there (anaconda_options.txt; the GUI hub
  stops auto-continuing when it is set). So item 2 of the Preview 5
  installer plan becomes possible on F45. `storage.glade`: still
  exactly one `encryptionCheckbox` with no `active` property, and that
  object is byte-identical between 44.30 and 45.30 (fonts and
  scrolling changed elsewhere in the file). So the patch plan in item
  1 still applies unchanged.
  **Not checked:** the ISO itself. The pinned bootc-image-builder
  digest in build-installer.sh has not been tried with an F45 image.

*Files to change (proposal):*
1. `image/Containerfile`: `ARG FEDORA_VERSION=45`. Make the Count Me
   step cover `/etc/yum.repos.d` and `/usr/share/dnf5/repos.d`, with no
   failure on an empty glob, and fail if `countme=1` survives in
   either. Update the comments that say "Fedora 44" where they state
   something checked (lines ~58, 291, 304, 339, 374) only after
   re-checking each on 45.
2. `image/check-add-ons.sh`: the same two directories in the Count Me
   check.
3. `image/generated/*.list`: regenerate with `./image/generate-lists.sh`
   against the F45 base and read the diff (image/README.md, "Moving to
   a new Fedora").
4. `image/build-installer.sh`: the `images/efiboot.img` comment says
   Fedora 44's ISO. Re-check the ISO layout and the builder digest on
   45. Separately, add `inst.pauseatsummary` (Preview 5 item 2).
5. Docs: README.md, CLAUDE.md, nexus-status.md say "Fedora 44".
   image/README.md and image/verify-packages.sh still say
   `fedora-bootc:42`. fedora-version-check.sh points at a section
   called "Fedora bump order"; the README calls it "Moving to a new
   Fedora".
6. No change needed: CI workflows read FEDORA_VERSION from the
   Containerfile (weekly-image.yml), installer-iso.yml has no version,
   image/pins uses `@FEDORA@`, and dev.cpp/`nexus dev` follow
   os-release (dev_test already covers 45). The `fc44` strings in
   tests are sample parser input and stay as they are. No kickstart or
   profile names a Fedora version.
7. CMakeLists.txt version bump, a HANDOFF entry, and a
   SECURITY-LEDGER line for the enforcing signature default.

*Risks:*
- rpm-ostree layering of RPM Fusion add-ons failing on signature or
  key import on installed machines (not tested; the biggest unknown).
- Existing machines: their F44-era `.repo` files in `/etc/yum.repos.d`
  meet F45's files in `/usr/share/dnf5/repos.d`. An unchanged file
  should be dropped by the /etc merge; one the person edited stays and
  may duplicate a repo id. Untested.
- Layered packages (codecs, Steam) must re-resolve against F45 repos
  during the upgrade. If one has no F45 build, the update fails (the
  machine keeps booting F44, but stops updating).
- Machines follow the edition's tag, so publishing an F45 `:kde` image
  moves every machine on its next `nexus update`. Publish to a test tag
  first.
- Package renames between 44 and 45 show only in the generated-list
  diff; the image boots without them.
- The installer: Python 3.15, new Anaconda, and a builder pinned
  before F45.

*Test a fresh install (VM first, then the Asus):* build the F45 image
under a test tag; `./image/check-add-ons.sh`; build the ISO; install
on one empty disk (encrypted by `%pre`) and on two disks (checkbox
path); then `systemctl --failed` (expect 0), `nexus doctor`,
`cat /etc/os-release` (VERSION_ID=45), and `nexus setup codecs` with
and without `--apply`. Then reboot and play an H.264 file. Also
`nexus setup gaming --apply` and start Steam once, and `rpm -Va
--nofiles` for signature trouble.

*Test upgrading a 0.2.25 (F44) install:* on a VM installed from the
Preview 4 ISO, with codecs and gaming layered first: push the F45 build
to the same ghcr repository under a test tag (not `:kde`), then
`sudo nexus rebase sha256:<its digest> --apply` (the only way `nexus
rebase` takes one exact build; it accepts kde, minimal, sha256:,
latest or signed, not a tag), then reboot. Check
`rpm-ostree status` (F45, layered packages kept), `ls /etc/yum.repos.d
/usr/share/dnf5/repos.d`, `dnf5 repolist` (no duplicate ids),
`countme` still 0 (`dnf5 --dump-repo-config '*' | grep countme`),
`systemctl --failed`, `nexus doctor`. Then roll back with `sudo nexus
rollback --apply` and confirm F44 boots, and roll forward again. Finish
with `sudo nexus rebase latest --apply` so the VM follows its edition
again. Only
after the VM: the Asus. **Test needed** on all of it: nothing above has
run on a booted F45 Nexus.

**Preview 5 headline (the maintainer, 30 Nov): the first-boot welcome, then
opt-in tiling.** Both were items 4 and 5 of the Preview 4 task and were
not started; Preview 4 ships without them (the maintainer's decision, 30 Nov).
- **Welcome first.** Before building anything, check whether KDE's
  Plasma Welcome (`plasma-welcome`) lets a distribution add its own
  pages, and how. Use it if it does; otherwise propose a small Nexus
  welcome and ask the maintainer before building it. Pages: the Shop (nothing
  changes without a yes), `nexus help` and `nexus doctor`, updates and
  rollback, the window shortcuts. Shown once per user, "don't show
  again", openable later. No trackers, no network.
- **Tiling second.** First check what Plasma 6's own tiling does (quick
  tiling, the Super+T tile editor) before any KWin script such as
  Polonium (if only on the KDE Store, a supply-chain question: pin by
  hash or package it). Check, don't assume, what Shift+Super+arrows
  already do in KWin. Then `nexus setup tiling`: reads first, changes
  nothing without `--apply`, never on by default, with an undo.

**Preview 5 (the maintainer, 3 Dec): installer encryption, the screen that asks.**
Not for Preview 4: the paths that matter already encrypt by default.
The kickstart's `%pre` encrypts on its own when it plans the disk (one
empty internal disk; free space next to another system). Only when it
leaves the choice to Installation Destination (several disks, too
little room, MBR, no UEFI) does "Encrypt my data" start unticked.
Researched 3 Dec in Anaconda's source at 44.30, the version Fedora 44
ships (and 44.35, unchanged there), and osbuild/images:
- No `anaconda.conf` option sets it, and `autopart --encrypted` in the
  kickstart would tick it but also pre-plan the disks and ask the
  passphrase at start: the screen would no longer ask. So level 1 and
  level 2 are out.
1. **The storage.glade checkbox patch (level 3).** The box's starting
   state comes from `pyanaconda/ui/gui/spokes/storage.glade`
   (`encryptionCheckbox`, no `active` property, so off). Anaconda looks
   in `/usr/share/anaconda/ui/` before its own copy, and our
   product.img is laid over the installer at boot. In
   `image/build-installer.sh`: take `storage.glade` from that same
   ISO's `images/install.img` (unsquashfs; needs `squashfs-tools` on
   the Acer and in installer-iso.yml), add
   `<property name="active">True</property>` to that one object, put
   it in product.img as `usr/share/anaconda/ui/spokes/storage.glade`.
   No copy kept in the repo, so it follows Fedora's Anaconda. **The
   build fails** if the checkbox is not found exactly once or already
   has an `active` property. A ctest test runs the patch step on a
   sample of the 44.30 file and on broken inputs. By the source:
   untick still works (the spoke only ever sets the box on, from a
   request that is already encrypted); Custom and Blivet-GUI are
   unchanged (Custom's own per-partition boxes stay off); the
   passphrase is typed by the person after Done; the text-mode
   installer is not covered. **Test needed** in a VM with two disks:
   ticked on arrival; untick + Done gives no passphrase and no
   encryption; Custom works; Reclaim space next to another system
   encrypts only the new Nexus partitions.
2. **`inst.pauseatsummary` once Anaconda >= 44.34 reaches Fedora 44**
   (44.30 on 3 Dec; check with
   `curl -s https://mdapi.fedoraproject.org/f44-updates/pkg/anaconda`).
   Why: bootc-image-builder passes our kickstart as `inst.ks=`, so
   Anaconda is in kickstart mode and starts the install by itself once
   every screen is complete. Today the only thing that stops it is the
   account screen we deliberately leave unanswered (no `user`, no
   `rootpw`). With this option the installer always waits for "Begin
   Installation". Add it to the boot menus the same way
   build-installer.sh already adds `show_status=error` (all three
   copies), not to the troubleshooting entries.

**After Preview 4 (the maintainer, 30 Nov): rechunk the published images.** Every update downloads ~2 GB even for small changes (seen on the Acer: 91 custom layers, 2.1 GB, for 0.2.23 -> 0.2.24), and 0.2.21's removals (botocore, qemu-user-static, ~300 MB) shrink the installed system but not the download, because Fedora's base layer still carries the files. Rechunking the image (see image/README.md) should fix both. Research the current bootc/rpm-ostree rechunk tooling first, measure update size before and after, then change the publish pipeline.

**After Preview 4 (the maintainer, 1 Dec): Security & privacy, "as high as physics allows".**
DAVIDOSDAS is privacy-first. North star: every Nexus image can be independently rebuilt and verified, its secrets live in hardware, and its core tools are tested and proven. Rules as always: report first, nothing changes without --apply, nothing on by default, every step explained, standard tools wrapped (systemd-cryptenroll, NetworkManager, tor), never home-made crypto.

1. `nexus privacy` (report first, then opt-in fixes). Says in plain words what leaks and offers each fix:
   - IP address: explain return-address vs location; opt-in per-app routing through Tor (no server needed), or the self-hosted WireGuard already planned.
   - Wi-Fi MAC: randomised per network (NetworkManager), opt-in.
   - DNS: encrypted DNS (DNS over TLS), opt-in.
   - Location services and browser geolocation: off unless the person turns them on.
   - Time zone: already nexus-timezone; name the leak.
   Honest limits stated: Tor is slower, some sites block it, the exit relay sees non-HTTPS traffic.

2. `nexus security harden` (plan shown, --apply to do it):
   - LUKS2 unlock with TPM2 + PIN (systemd-cryptenroll), passphrase kept as backup.
   - Or a FIDO2 key (YubiKey etc.).
   - Stronger Argon2id cost on the passphrase keyslot.
   - A recovery key, printed or written down, before anything else changes.
   - Secure Boot + measured boot (TPM PCR binding) where the machine allows; say plainly that dual-booting an unsigned system (e.g. Pop!_OS) means Secure Boot off and weaker protection against boot tampering.
   - Auto-lock and lock-on-suspend checked.
   Honest limits stated: nothing protects an unlocked running machine or a forced unlock.

3. Post-quantum check in `nexus security`: report whether SSH key exchange is post-quantum hybrid (recent OpenSSH: mlkem768x25519 / sntrup761), whether WireGuard tunnels use a preshared key (adds post-quantum resistance), and what the image signing uses; offer switches where they exist.

4. Verifiability: reproducible image builds (anyone can rebuild bit-for-bit and compare digests), published with the steps to check.

5. Research note: honey encryption (Juels & Ristenpart, 2014): every wrong guess decrypts to believable fake data, so an attacker cannot tell when a guess succeeded. Suited to small secrets like a future Nexus password vault, not whole disks. Research only; nothing to build until a vault exists.

Order: 1 and 3 as read-only reports first (cheap, safe), then 2, then 4.

**After Preview 4 (the maintainer, 27 Nov): rpm-ostree overrides for the full
codecs.** The codecs add-on (0.2.20) adds only what layering can add.
Two replacements work, tested in a throwaway container build of the
KDE image (0.2.14) on 27 Nov -- **not yet on a running machine**, where
rpm-ostree stages them as a new deployment through its daemon:

    rpm-ostree override remove noopenh264 --install openh264 --install mozilla-openh264
    rpm-ostree override remove libavcodec-free libavfilter-free libavformat-free \
        libavutil-free libswresample-free libswscale-free --install ffmpeg

The first replaced Fedora's noopenh264 stub with Cisco's openh264 (H.264
for Firefox's video calls); the second replaced the six libav*-free
libraries with RPM Fusion's full ffmpeg. Plain `rpm-ostree install` of
either fails ("noopenh264 from @System conflicts with openh264";
"conflicting requests"). To build as its own item: apply (shown and
asked like any setup item, --apply), show active overrides in `nexus`
(status/doctor), and reset them (`rpm-ostree override reset <name>
...`).

**Later (the maintainer, 25 Nov): make `NoApplyChangesNothing` check only what
Nexus could have changed.** It watches all of /etc, so anything else
installing at the same time fails it while Nexus did nothing wrong (25
Nov: a Proton VPN install through PackageKit created /etc/lighttpd
during the run). Not now.

1. A short Preview 2 video / post (optional).
2. Done (0.1.35–0.1.36, verified on the Asus 8 Oct): `nexus gamecheck
   --identifiers` and a section in every gamecheck: network card, disks,
   machine ID, screen readable; motherboard serials and TPM root-only
   (matches `ls -l`). Reports only. Non-exact Steam matches are labelled.
3. **Nexus Shop** (design: the "Nexus Shop mockups" canvas, 8 Oct).
   - Step 1, 0.1.37 (patch 61), **works on the Asus** (9 Oct; 185 MB
     while open there, used memory 709 → 864 MB: trim in step 2):
     Home (Nexus picks, categories), search across Flathub and Fedora,
     app pages with every source side by side and "Nexus suggests"
     with reasons. Reads only; shows the command to install.
     Qt Quick (QML); motion on KDE only. Measured here: ~110 MB while
     open (43 MB of it shared Qt libraries), lists read in ~1 s.
   - Data: Fedora's list from `appstream-data` (in the image, 14 MB;
     written once per Fedora release), Flathub's downloaded by the
     Shop once a day with `flatpak update --appstream` (no password,
     tested on the Asus; 107 MB on disk with icons). The versions in
     the lists are the developer's latest notes, never shown as what
     would be installed.
   - Real data (8 Oct): Flathub 3,310 apps (2,188 verified), Fedora
     1,098, 458 in both. Steam, GeoGebra and Minecraft Launcher on
     Flathub are packaged by volunteers, not the developer.
   - Step 2, 0.1.39 (patch 63), **works on the Asus** (10 Oct: Kalk
     installed and removed from the Shop, both in `nexus history`;
     "Update everything" asks for the password; brightness 0.1.38
     works). Memory there: 173 MB RSS = 67 MB the Shop's own + 106 MB
     shared files (Qt, Mesa). 0.1.40 (patch 64): a line under greyed
     buttons saying another change is running (Remove looked broken
     while Kalk was installing). Step 2 was: Updates page (system
     + apps, one button: `pkexec nexus update --apply --yes`, password
     once), Installed (Open / Remove), History (same records as
     `nexus history`), Install from Flathub with a "what Nexus will do /
     it will not" dialog first. Installs go through the new
     `nexus app install|remove <id> --apply` (Flatpak, system-wide, no
     password: tested 9 Oct with GNOME Calculator; written in history).
     Fedora packages stay a copyable command (password + restart).
     `nexus update --lines` is what the Shop reads. One malloc arena:
     ~71 MB while open here (was ~110-130). `nexus-shop --updates`
     opens Updates; the notification now says "open Nexus Shop".
   - Step 3, 0.1.41 (patch 65), **works on the Asus** (10 Oct: the
     notification button opened the Shop at Updates, "rebuilt with
     Fedora's latest updates"; Steam shows "Nexus suggests RPM Fusion
     (non-free)", so RPM Fusion's list is in the image). The update
     notification has an "Open Nexus Shop" button (LXQt shows buttons,
     and the user manager knows WAYLAND_DISPLAY: both checked on the
     Asus 10 Oct); the Shop opens through systemd-run so it outlives
     the notify service. Sources page (what each source is, how many
     apps, list date, Refresh lists). RPM Fusion's app lists
     (rpmfusion-*-appstream-data) added to the image, not fatal if
     missing; RPM Fusion offers show beside Fedora and Flathub, with
     "not open source" for non-free. Fedora Flatpaks: no list on the
     Asus (`flatpak update --appstream fedora` made none); not shown.
   - Next for the Shop: the KDE look (motion), picks per add-on.
4. **Brightness keys** (0.1.38, patch 62). Pieces tested on the Asus
   (9 Oct; whole thing works on the Asus 10 Oct): logind SetBrightness with no password, the one-line bar,
   one notification replaced in place, transient ones kept out of the
   bell. **Image not built yet** (no internet for GitHub that day):
   push, Run workflow (or wait for the weekly build), update, log out
   and in, `grep nexus-brightness ~/.config/lxqt/labwc/rc.xml` shows
   two lines, ~11 presses dark to bright. LXQt's
   moved 2% a press (385 of 19200 on the Asus) with nothing on screen.
   `nexus-brightness up|down`: 12 steps (5…100%, closer at the dark
   end, never black) through logind's SetBrightness (no password, no
   package), and a one-line bar as a notification that each press
   replaces (LXQt notifications show text, not progress bars).
   Existing users' labwc keys changed once by a user unit.
   - Decided 9 Oct: GameVox not preinstalled (not on Flathub, beta,
     licence not stated). The Shop shows it if it reaches Flathub.
5. **Dual boot** (chosen 10 Oct: Pop!_OS + Nexus on the Acer one day;
   Windows + Linux is what beginners want).
   - 0.1.42 (patch 66): the installer no longer erases the only
     internal disk when anything is on it (it did, Windows included);
     the Installation Destination screen asks, and is where "install
     next to it" starts. Only an empty disk is taken without asking.
   - Decided 10 Oct: Linux only, never Windows. Tested on the Asus
     (reinstall), never the Acer until finished. First partner: Linux
     Mint (cleaner than Pop!_OS for a first test).
   - VM test dropped (mouse unusable); real hardware instead.
   - Test 1, Asus, 11 Oct: Mint 22.3 ("Something else": 512 MB EFI +
     100 GB ext4, ~150 GB free). Nexus 0.1.42 saw 142.63 GiB free and
     erased nothing, but failed at "Bootloader write config:
     grub2-mkconfig": it reused Mint's EFI partition, so ostree saw
     Mint's GRUB and tried to rebuild the menu with grub2-mkconfig,
     which fails inside the installer ("failed to get canonical path of
     LiveOS_rootfs"). os-prober itself worked (found Mint). Known Fedora
     limitation: fedora-silverblue/issue-tracker#530 (static GRUB +
     bootupd: no dual boot yet; use separate empty boot partitions).
     Leftovers (p3 /boot, p4 LUKS) deleted from Mint; Mint's ESP has
     only BOOT + ubuntu; BIOS list only Ubuntu + USB. Asus left on Mint
     with the free space, ready for test 2.
   - 0.1.43 (patch 67): one disk in use + UEFI + GPT + 30 GiB or more
     free in one piece -> Nexus installs into the free space with its
     OWN EFI partition (600 MB), /boot (2 GB ext4) and encrypted / (xfs,
     LUKS2). Otherwise the installer asks, as before.
   - Test 2, Asus, 12 Oct: PASSED with the 0.1.43 ISO (image f728ccc,
     nexus 0.1.43 aafd96a). Disk log: 142.6 GiB free -> own EFI p3
     600M, /boot p4 2G, / p5 LUKS2 xfs 140G; Mint p1/p2 untouched.
     Nexus boots (disk password, login), Mint boots from the BIOS list,
     restarting goes straight to Nexus (BootOrder 0003 first).
     Found on the way:
     - The disk password is asked as soon as the installer starts,
       before the keyboard screen: a non-US keyboard could set a
       password that does not match at boot. To fix.
     - Opening Installation Destination and pressing Done with
       Automatic selected throws the Nexus plan away: the installer's
       own layout reused Mint's ESP, unencrypted btrfs, and failed with
       the grub2-mkconfig error again. To fix (trap for real users).
     - The new Fedora entry (0003) was added third in the boot order,
       behind a dead Boot0000 Fedora entry left by the failed attempts
       (pointing at Mint's ESP) and Ubuntu: the first restart started
       Mint. Fixed by hand in the BIOS; 0000 to remove with
       efibootmgr -b 0000 -B. The installer/nexus should put Nexus first.
     - The Asus ignores BootNext (efibootmgr --bootnext 0003 started
       Mint; the same entry works from the BIOS list). So
       `nexus dualboot 1` uses Nexus's own GRUB (next entry), not
       BootNext.
     - Time zone skipped in the installer: clock not on local time.
   - Asus facts (12 Oct, Nexus): grub.cfg sources $prefix/custom.cfg
     (41_custom); grub.cfg has NO next_entry handling; custom.cfg holds
     nexus-boot-menu's "set timeout=5"; grub2-editenv, grub2-reboot,
     os-prober, mokutil present; Secure Boot enabled.
   - 0.1.44 (patch 68): `nexus dualboot` written (not yet run on the
     Asus). Its block in /boot/grub2/custom.cfg (between "### BEGIN/END
     nexus dualboot ###") holds chainload entries (search ESP uuid,
     chainloader /EFI/<dir>/shimx64.efi) plus its own next_entry
     handling. To test: chainloading Mint's shim with Secure Boot on.
   - Test on the Asus, 12 Oct, 0.1.44: PASSED. `nexus dualboot` (no
     root: Mint seen from outside; sudo: "Linux Mint 22.3", started by
     /EFI/ubuntu/shimx64.efi on p1), `add --apply` wrote the block,
     Mint appears last in the GRUB menu, chainloading works with Secure
     Boot on, `nexus dualboot 1 --apply` restarted with Mint
     preselected (next_entry handling works), BIOS -> ubuntu also OK.
     One Mint start went white ("melting" logo, then white; i915 "CPU
     pipe A FIFO underrun" in Mint's log): Mint/Gemini Lake, not the
     handover -- the maintainer saw the same on his first Mint install, before
     Nexus existed; 3 later starts (menu, dualboot 1, BIOS) all fine.
   - Found 12 Oct, to fix next:
     - First-boot add-on question: typing is not shown (keys DO arrive:
       log showed "Did you mean: development?"). Likely the disk
       password prompt (plymouth) leaves echo off. Fix: stty sane/echo
       before asking; give the question a time limit (it waits forever).
     - Clock a day behind and on New York time (time zone skipped in
       the installer; "Oct 11 11:38 EDT" on 12 Oct).
     - `nexus dualboot` text: "a ext4" -> "an ext4"; the no-root hint
       wraps badly.
   - 0.1.45 (patch 69, not yet tested):
     - first boot: `stty sane` before asking (typing shows); the
       question waits 15 minutes at most (NEXUS_SETUP_WAIT), then the
       login screen, asking again next start.
     - installer %pre: when it plans the disk (both paths, encrypted),
       adds `keyboard --vckeymap=us --xlayouts=us` so the early disk
       password is typed on US; %post keeps the console on US
       (/etc/nexus/install-passphrase-us marker, from a --nochroot
       %post). Layouts added on the Keyboard screen still apply to the
       desktop.
     - installer %pre-install guard (--erroronfail): stops with a plain
       message if /boot/efi holds another system's EFI/<dir> (the Done
       trap) -- before anything is written.
     - installer %post --nochroot: puts the Nexus EFI entries (matched
       by the EFI partition's PARTUUID) first in BootOrder.
     - dualboot wording: "a partition (ext4)"; shorter no-root hint.
     - Clock: not yet; needs `timedatectl` from the Asus.
   - 0.1.45 tested on the Asus, 12-13 Oct (ISO sha256 41dafe3c…,
     nexus 0.1.45 5053196):
     - Done-trap guard: PASSED -- stopped before installing, nothing
       written to Mint's ESP or the boot list; message in
       /tmp/nexus-esp-check.log (on screen only the generic "unknown
       error" -- to improve).
     - Password window shows "us"; nexus-disk.log "Disk password asked
       at the start, on a US layout"; vconsole KEYMAP=us; disk password
       and login work: PASSED.
     - First-boot typing visible: PASSED.
     - Nexus first: FAILED. packaging.log: bootupctl ran `efibootmgr
       --create --disk /dev/nvme0n1 --part 1 ... --label Fedora` --
       partition 1 is MINT's ESP (Nexus's is 3). bootupd takes the
       first ESP on the disk. That dead entry (Boot0000, file missing)
       went first and the firmware fell through to Mint; the working
       entry (0003, SHIM.EFI + data "BO") is created by shim's fallback
       on the first start from the disk. Same cause as the dead
       Boot0000 of 11 Oct. Fixed by hand in the BIOS.
   - 0.1.46 (patch 70, not yet tested):
     - installer %post --nochroot: removes Fedora entries that point
       at another ESP lacking the file (mounted read-only to check; a
       real Fedora elsewhere is kept), creates "Nexus-CORE" on Nexus's
       own ESP partition if none, puts Nexus's entries first. Log kept
       in /var/log/nexus-install-boot.log. Tested with a fake efibootmgr
       on the Asus's exact list: 0000 removed, Nexus-CORE created first.
     - Shop History: "applied" (green) for packages that are in the
       running system version, like `nexus history` -- it said "staged"
       for all of them (Asus, 13 Oct). Reads `rpm-ostree status --booted
       --json` requested-packages/packages. (OBS was in history; it was
       the oldest entry and had scrolled off the terminal.)
     - nexus-clock.service (all editions, once per machine): network
       time on, hardware clock in UTC (Asus: NTP inactive, RTC local).
   - 0.1.46 on the Asus, 13 Oct: clock PASSED (NTP active, RTC UTC,
     right date); Shop History "applied" PASSED. Time zone left on New
     York on purpose (the maintainer). Clock was stuck around 11 Oct 11:30 before
     (CMOS battery? BIOS time not yet checked), so older history
     entries carry 11 Oct.
   - 0.1.47 (patch 71): a staged `update` record shows "applied" once
     the machine restarted after it and runs that Nexus version or
     newer (updateTookEffect, bootTimestamp from /proc/stat btime);
     CLI and Shop. Flatpak entries keep "installed" (no restart).
     Not done: the Done-trap stop still shows Anaconda's generic
     "unknown error" on screen; the plain message is only in
     /tmp/nexus-esp-check.log (a kickstart script cannot put text on
     the GUI).
   - 0.1.48 (patch 72): `nexus update --apply` no longer captures
     rpm-ostree's and flatpak's output (std::system): progress shows in
     the terminal and in the Shop's job panel. Before: 2+ hours of
     silent "Updating..." on the Asus (14 Oct) for 0.1.46 -> 0.1.47 with
     ~15 layered packages, and a second `sudo nexus update` queued
     silently behind it. Now refuses with a plain message when
     rpm-ostree is already busy.
   - 0.1.48 ISO reinstall on the Asus, 16 Oct: Nexus first FAILED
     again. /var/log/nexus-install-boot.log: "EFI partition:
     /dev/nvme0n1p3" printed on two lines -- findmnt returned the ESP
     twice (mounted twice in the installer), the two-line name broke
     lsblk ("partuuid: ?"), and the whole fix was skipped. Mint's ESP
     has no EFI/fedora, so Boot0000 was dead as before.
   - 0.1.49 (patch 73): installer %post takes the first findmnt line;
     plus nexus-boot-entry.service (once per machine, marker
     /var/lib/nexus/boot-entry-set) doing the same on the running
     system -- fixes the Asus by an ordinary update, and any machine
     installed before. Both tested with fake tools on the Asus's exact
     list (two-line findmnt): 0000 removed, order 0003,0001,0002.
   - Asus, 16 Oct: nexus-boot-entry ran (0.1.49): removed the dead
     Boot0000 on Mint's ESP -- PASSED on real hardware. "Nexus first"
     not exercised (the maintainer had already moved it in the BIOS); to see in
     the Preview 3 install test. Shop update now shows rpm-ostree's
     "[5/55] Fetching..." line in the job panel, and the full output
     when opened -- patch 72 PASSED.
   - Next: Preview 3 (both editions, 0.1.49), with one install next to
     Mint as the release test. In progress 16 Oct: minimal ISO building
     on the Acer (PROFILE=minimal IMAGE=ghcr.io/davidosdas-official/
     nexus-core:minimal ./image/build-installer.sh), then KDE (PROFILE=
     kde IMAGE=...:kde); save as ~/nexus-isos/nexus-core-minimal-
     preview3.iso and nexus-core-preview3.iso. Acer disk: ~31 GB free
     after removing 0.1.42/0.1.43/0.1.45 ISOs, a nameless podman image
     and a flatpak cache (a build with 13 GB free froze the Acer).
     Minimal Preview 3 ISO built 16 Oct 21:12Z: nexus 0.1.49 (aa80e1c),
     image sha256:aeae1d1f90cb9599eac3024d85b66335f60f38f977bf398269792165d014c733,
     iso sha256 3a551a20bb6ec81bba2442ab7ade32685e4862f19fc20a4ecd62f4d9d3dccdc8.
     RELEASE TEST PASSED 16 Oct 23:55 (Asus, minimal Preview 3 ISO,
     next to Mint): first restart went straight to Nexus. Install log:
     dead Boot0000 removed, "Nexus-CORE" entry created on p3, first.
     `sudo nexus dualboot 1 --apply` worked after `add`.
   - 0.1.50 (patch 74): `nexus dualboot <n> --apply` adds the other
     systems to the boot menu itself when they are missing (fresh
     install), then restarts into the chosen one. Not in the Preview 3
     ISOs (0.1.49); arrives as an update.
     Old note follows.
   - Next: one ISO (0.1.47) and one reinstall next to Mint to test the
     boot-entry fix (Nexus first by itself); then Preview 3.
   - `nexus dualboot` design (decided 11 Oct with the maintainer):
     - no arguments: lists this system and the others, numbered, each
       with the name it gives itself (/etc/os-release via os-prober),
       encrypted or not, size; Nexus is not numbered. An encrypted
       other system: "encrypted, can't tell which until unlocked".
       No list of distro names in Nexus.
     - `nexus dualboot 1`: restart into other system 1, once (firmware
       BootNext), asks first, --apply to restart. Test whether the Asus
       honours BootNext.
     - plus boot menu entries for the others in /boot/grub2/custom.cfg.
6. Showcase ("insane UI", Linux showing off) and the minimalism look.
7. Later: trim minimal under 600 MB RAM, security review, server and
   tiling editions, greenboot, NVIDIA (needs NVIDIA hardware).

## Ideas for later (the maintainer, 10 Oct)

- **More people on one computer** (family). Accounts are added by
  someone who knows the admin password (Settings or `nexus user add`),
  never by anyone at the login screen. Kinds: admin / standard / child
  (child = app limits through Fedora's parental controls). The login
  screen already lists every account. With disk encryption, everyone
  types the disk password at start, or someone starts the computer
  for them: say so when adding a person.
- **Nexus-pet**: an optional assistant that can see the screen and
  talk. Asked once after the first login, on/off in settings any time.
  Modes: text only / text + voice / text + voice + listening
  (microphone). Rules: off unless chosen; a visible sign whenever it
  looks or listens; it suggests, never runs anything by itself; says
  plainly whether it runs on this computer or sends to a company.
  On this computer it needs about 8-16 GB RAM (small language model,
  speech: Whisper or Vosk to listen, Piper to speak), so the minimal
  edition on 3.6 GB could only offer it through an online service
  the person chooses. **That is said in bold**, with what is sent.
  - Look (the maintainer, 10 Oct): Grok's concept, a rounded charcoal hexagon
    with two antennae, big eyes, small tail, an "N" on the front, icy
    blue accents; expressions happy, curious, thinking, processing
    (spinner instead of a face), concerned, proud, sleepy. The cube
    version was turned down (eyes split across two faces look dull).
  - Services (the maintainer, 10 Oct): Claude, ChatGPT, Grok. Wanted: sign in
    with the plan they already pay for, its limits apply; otherwise
    their own API key (billed by that company). Checked 10 Oct for
    Claude only: Anthropic's help pages say third-party apps can draw
    on a subscription's limits through the Agent SDK, but the rules
    changed and were paused this year and developer requirements are
    not spelled out. ChatGPT (checked 10 Oct): official "Sign in with
    ChatGPT" (developers.openai.com/siwc) lets open-source apps use an
    eligible Plus/Pro user's plan without an API key (OAuth, the user
    authorises; "Continue with ChatGPT" branding); commercial apps need
    approval. Grok (checked 10 Oct): one third-party tool signs in with
    a SuperGrok/X plan, but no xAI page saying third-party apps may;
    treat as API key only until xAI documents it. Check all three again
    before building; API keys are the path that certainly works.

## Acer housekeeping (10 Oct)

Freed 38 → 75 GB: old Nexus podman images (`podman image prune -a`,
with and without sudo), the build's leftover KDE ISO in output/
(checked against the Preview 2 sha256 first), apt cache, old
installers and ISOs in Downloads. The Preview 2 ISOs stay in
~/nexus-isos as backups.

## Lessons worth keeping

- Test on the real thing: stand-in tests passed for every bug the Asus
  and the VM found.
- In VM instructions, never use key combinations the host uses itself
  (Ctrl+Alt+F3 switched the host, not the VM).
- Paste `sudo` commands one at a time: the password prompt swallows the
  lines pasted after it.
- A clock set in the past makes rpm skip packages signed "after" it;
  doctor checks the clock.
- LXQt picks its compositor from the first `session.conf` with a
  `compositor=` line; labwc takes keyboard layouts from
  `~/.config/lxqt/labwc/environment`.
- `podman untag` without a name removes every name; the next prune
  deletes the image.
- Fedora 44 ISOs keep the UEFI boot menu in an appended partition, not
  in `images/efiboot.img`.
- rpm-ostree's `--check` does not see new container images; compare
  digests with the registry instead.
- The Containerfile has two stages that start the same way (server and
  desktop); check which one an edit lands in.

- Anaconda: opening Installation Destination and pressing Done with
  Automatic selected re-plans the disk itself, discarding the
  kickstart's partitions (12 Oct).
- An ostree system must not share another system's EFI partition: its
  GRUB files make ostree rebuild the menu with grub2-mkconfig, which
  fails in the installer (fedora-silverblue issue 530).
- The Asus ignores BootNext; use GRUB's next_entry instead.
- The disk password prompt can leave the console with typing hidden;
  anything asking on tty1 afterwards must turn echo back on.

## Rules

- The cosign private key never leaves `[key folder]`; it is
  only ever uploaded as a GitHub secret.
- No personal email or location on the website or in recordings.
- Nothing is changed without `--apply`; every change is in history.

---

## nexus-status.md, whole (2 October 2026)

# Nexus-CORE — where things stand (2 October 2026)

Nexus-CORE is a Fedora 45 bootc image plus the Nexus C++ tool (`nexus`).
Current version: **0.1.28** (patches 1–48). 525 tests pass.

## Released

**Preview 1 — KDE edition (27 September 2026)**
- ISO: `nexus-core-preview1.iso` on archive.org
  (https://archive.org/details/nexus-core-preview1), sha256
  `93f0055b1912028d8161a0beff42bca581dc3628a8e4bd9940b2bff1486f123c`
- Website: https://nexus-core-davidosdas.netlify.app
- Updates: signed images, `ghcr.io/davidosdas-official/nexus-core:kde`,
  built weekly by GitHub Actions (plus "Run workflow" by hand after a push).
  A bad update can be undone from the boot menu.

## Editions

| Edition | Desktop | State |
|---|---|---|
| `kde` | KDE Plasma | Released (Preview 1) |
| `minimal` | LXQt: login screen on Miriway, desktop on labwc | **Released 2 Oct** (archive.org/details/nexus-core-minimal-preview1, on the website) |
| `server`, `tiling` | — | Parked, later |

## Add-ons (chosen at first boot, or `nexus setup <names>`)

media, school, development, vpn, security, gaming (KDE only).
`nexus setup media, school` now works with spaces as well as commas.

## Minimal edition — test results

**On the Asus (real hardware, 0.1.21):** login screen, mouse, panel,
battery, wallpaper and keyboard switching (Alt+Shift, us/rs Latin) all work.

**Fresh install in a VM (2 GB RAM, ISO sha256 `f7d997da…`, 0.1.21):**
- Works: installer, first boot, add-ons (`media, school`: 9 of 9),
  login screen, desktop, wallpaper, keyboard file written correctly.
- RAM after login: 621 MB used (target under 600 — close).
- Bug found: a new user's desktop ran on Miriway instead of labwc, so
  keyboard layouts didn't switch. Cause: Fedora's
  `/etc/lxqt/session.conf` says Miriway and LXQt reads it before
  `/etc/xdg/lxqt/session.conf`. Fixed in 0.1.22 (patch 40).

**Fresh install in a VM, 0.1.22 (1 October):** labwc starts by itself,
Alt+Shift switches us/rs Latin (č). Release candidate ISO:
`output/bootiso/install.iso`, sha256
`6fff85984b3c1d92fd2fe8c5bf23502c8e40efe1675feb08decc72c05a41e7dd`.
The Asus, updated to 0.1.22, boots cleanly (no text before the password).

## What was learned this week

- Miriway can't switch keyboard layouts, and a keyboard line in
  `/etc/environment` stopped the login screen from starting.
- labwc takes layouts from `~/.config/lxqt/labwc/environment`
  (`XKB_DEFAULT_LAYOUT/VARIANT/OPTIONS`).
- LXQt picks the compositor from the first `session.conf` with a
  `compositor=` line: your own `~/.config/lxqt`, then `/etc/lxqt`, then
  `/etc/xdg/lxqt`, then `/usr/share/lxqt`.
- A clock set in the past makes rpm skip every package signed "after"
  it ("signature is not alive"), and an update made then saves that
  incomplete package list. Fixed on the Asus by turning automatic time
  on and updating. Doctor now checks the clock.
- The Acer's podman (3.4.4) can't retry broken downloads; the skopeo
  container does (`--retry-times 10`), then `podman pull dir:…`.

## Next steps

1. Minimal released 2 Oct: archive.org item, website with an edition
   chooser (KDE / Minimal), feedback form working (Netlify form
   detection turned on).
9. Patch 49 (build script only): installer boot text hidden
   (`systemd.show_status=auto`) in all three boot menus — the two on the
   disc and the one inside images/efiboot.img (edited in place with
   mtools; replacing that file drops the UEFI boot record). Needs
   `sudo apt install mtools`. To test with the next ISO, plus the
   us-acentos keyboard check.
2. Patch 41 (done): the ISO build falls back to skopeo by itself when
   podman's download breaks off.
3. Patch 42 (0.1.23): gaming add-on (KDE edition) gains Heroic (Epic,
   GOG, Amazon), Lutris and ProtonUp-Qt (Proton-GE), all from Flathub.
   Test: `nexus setup gaming` on a KDE machine, each one opens.
4. Patch 43: weekly build's apt step has timeouts (a dead Ubuntu mirror
   hung it for an hour on 1 Oct).
5. Patch 44 (0.1.24): `nexus` alone shows the machine (edition, image,
   version, rollback, added packages); `doctor` gains Clock, Memory,
   Storage (not the read-only `/`), Services, and drops the
   developer-only "Model" line; `history` shows system versions and
   marks applied changes as applied. Help text corrected.
6. Patch 46 (0.1.26): `install` in plain words — what it is (dnf's
   summary), where from (Fedora / RPM Fusion), new packages, download
   and disk size, which add-on includes it (and whether that add-on uses
   the Flathub version), restart needed, dnf's check in one line
   (`--explain` for the lists), "Proceed? [Y/n]".
7. Patch 47 (0.1.27): `nexus gamecheck <game>` — Steam id (store
   search, or the anti-cheat list), ProtonDB tier, AreWeAntiCheatYet
   status with notes, a verdict, and what the Steam Flatpak can see here
   (files, network, microphone, devices, location). Works in every
   edition; reports only, never touches anti-cheat. **Verified on the
   Asus, 2 Oct** (Elden Ring Gold/EAC supported, CS2 native, Fortnite
   denied). Patch 48 (0.1.28): name for a Steam id, only related
   "Also on Steam" suggestions, Heroic's sandbox for non-Steam games,
   no sandbox section when a game cannot run.
8. Later for gamecheck: `--tighten` (narrow the Steam sandbox).

## Later

- ISO name "Fedora-S-dvd-x86_64-44": used 8× per menu (search,
  inst.stage2, inst.ks) in three menus; renaming risks an installer that
  cannot find itself, for a cosmetic gain. Left as is for now.
- Several disks all pre-ticked: that is Anaconda's own default when the
  kickstart names no disk; a kickstart cannot untick. Solve together
  with dual boot (a real "which disk, what to keep" step).
- Check why the installer set the disk-password keyboard to
  `us-acentos` (dead keys) for English (US) + Serbian (Latin).
- Trim minimal's RAM under 600 MB.
- Security review, server and tiling editions.
- First big update: graphical Nexus app (Qt Quick), the minimalism look
  (clean, alive), and **showcase** — the maintainer, 2 Oct: "insane UI", Linux
  showing off how good its interface can be. The two are different.
- NVIDIA: needs an NVIDIA machine to test on — none available, so it
  waits until there is one.
- **Dual boot** (the maintainer, 2 Oct): a real option for people who accept
  Windows on the same machine; the installer explains the trade-off once
  and does not block it. Doctor's clock check already covers Windows'
  local-time hardware clock.
- greenboot.
- The minimal edition does not offer gaming (decided 27 Sept: Steam
  needs more memory than that edition's machines have).

---

## docs/HANDOFF.md, whole (September 2026)

# Nexus-CORE — where things stand

Paste this at the start of a new session. It is written for someone
picking the project up cold.

**Repo:** `~/Documents/nexus-core` on the Pop!_OS laptop (Acer).
**Test machine:** an Asus laptop, 3.6 GB RAM, no swap, QCA9377 wifi,
Secure Boot enforcing. Nexus-CORE is installed on it.

---

## What it is

A capability-based decision layer for Linux package management.
You ask for a *web browser*, not for `firefox`; Nexus shows every way
to get one with what each costs, verifies the plan against the real
package manager, then hands the work over. **Nexus decides and
explains; apt, dnf and rpm-ostree do the work.**

There is also a distribution built from it: a Fedora bootc image whose
package list is generated from a profile.

**493 tests.** Six sources (apt, dnf, Flatpak, Snap, Nix, Portage),
five metadata formats. `core/` has barely changed in weeks — the model
has held.

---

## The two things blocking a 0.1 release

### 1. Every install ships the same login

`image/config-installer.toml` creates `nexus`/`nexus`. Removing it was
supposed to make Anaconda prompt for a user — **it does not.** The
Users module is enabled and the screen never appears, so the machine
installs with no account at all and cannot be logged into. Verified
by installing it.

So the account is back, and a published ISO would carry a default
credential documented in a public repo.

Needs: working out why Anaconda skips its user screen under
bootc-image-builder (kickstart handling, probably).

**A better idea came up and is not built yet:** `nexus-first-boot`
already runs as root before anyone logs in, and already asks what the
machine should be. It could ask *who you are* at the same time —
create the account, delete `nexus`. One screen: what is this machine
for, and whose is it.

### 2. The rpm path runs out of memory

On the Asus, `nexus install nmap` and `nexus scan --with-available`
are both **killed** (exit 137). 82,000 packages, 2.4 GB available, no
swap. It allocates fast enough that a one-second poll of `/proc`
never gets a reading.

Measured on Debian for comparison:

| | peak RSS |
|---|---|
| `scan` (installed only, ~3,000 components) | 18 MB |
| `scan --with-available` (128,000 components) | 388 MB |
| `install tree` | 541 MB |

So dpkg costs ~2.9 KB per component and works; **rpm costs enough
that 82,000 exceeds 2.4 GB.** Roughly 8× per package. The rpm reader
is the problem, not the solver, not `Component`, not `mergeAvailable`.

Already tried, with no measurable effect: moving instead of copying
the available set, `reserve()` on the merge, `unordered_map` instead
of `map`. Those are committed and worth keeping, but they were not
it.

**Likely cause:** repodata is compressed XML and the reader probably
decompresses and parses the whole document in memory. The fix is
streaming.

**Why it matters:** old machines with little RAM are the best story
this project has, and it does not run on them.

---

## What is done and should not be re-litigated

- **Secure Boot works.** The kernel is Fedora's and carries Fedora's
  signature; images boot with Secure Boot enforcing. Verified on
  hardware. (An earlier claim that it was unsigned was wrong and is
  corrected everywhere.)
- **Wifi works from the image.** It needs *three* things, not one:
  `network-manager`, `network-manager-wifi`, `wifi-supplicant`. All
  three are in `base.profile`. On Fedora the plugin is a virtual
  provide of `NetworkManager`; only rpm splits it out.
- **`base` is composed into every image.** It was not, for weeks —
  `nexus image minimalism` resolved only `minimalism`. Nothing noticed
  because Fedora's base image already provided init, libc and
  coreutils, right up until a profile asked for something it did not.
  **This was the root cause of the entire wifi saga.**
- **`base` is the floor, not a peer.** Exclusivity (`minimal` cannot
  combine) ignores `base`, or `base,minimal` is refused and the image
  comes out with no init.
- **rpm-ostree layering works.** `--apply` on an image-based system
  layers into a new deployment and reports **`staged`**, not
  `applied`, because nothing is in effect until a reboot. Verified:
  `nmap` survived.
- **An empty SELinux module (`extra_varrun`) broke all of that.**
  `semodule` could not read past it — not to rebuild policy, not even
  to list modules — so every new deployment failed to finalize. It is
  removed at first boot, not during the build: **overlayfs refuses to
  delete it in a container** ("Input/output error") and a real
  filesystem does not.
- **Branding:** `NAME`, `PRETTY_NAME`, `VARIANT` say Nexus-CORE.
  `ID`, `VERSION_ID`, `PLATFORM_ID` stay Fedora's — tooling reads
  them, and bootc-image-builder composes a distro name from
  `ID`+`VERSION_ID`. Setting `VERSION_ID=0.1` made it look for
  "fedora-0.1" and the ISO build failed.
- **Transaction records are written before the work**, so an
  interrupted change is visible rather than absent. `history` merges
  the root and user logs — changes are made under sudo and read back
  without it.

---

## The recurring failure, worth knowing

Nearly every bug in the last week has the same shape: **something
reported success about its own narrow view while the wider claim was
false.**

- `history` said "no changes recorded" — true of the file it read,
  false of the machine
- `--apply` reported success into a `usr-overlay` that vanishes at
  reboot
- `generate-lists.sh` said a list was incomplete and wrote it anyway
- the Containerfile checked for a *missing* list and never for a
  *stale* one — it used five-day-old lists silently
- patch scripts reported "already done" by checking for a line that
  existed in the unchanged text

Almost none of these were found by a failing test. They were found by
computing a number, finding it implausible, and comparing against a
native tool — or by putting it on hardware.

---

## Useful commands

```bash
cd ~/Documents/nexus-core
cmake --build build && ctest --test-dir build

./image/generate-lists.sh          # needs localhost/nexus-os:base rebuilt first
podman build --target desktop --build-arg NEXUS_PROFILE=minimalism \
    -t localhost/nexus-os:minimalism -f image/Containerfile .
PROFILE=minimalism ./image/build-installer.sh   # wants ~20 GB free
```

**Writing the ISO** (plug the stick in *first*, check `lsblk`, and
`/dev/sdX` is a placeholder — writing to it literally creates a file):

```bash
sudo umount /dev/sda1
sudo dd if=output/bootiso/install.iso of=/dev/sda bs=4M \
    status=progress oflag=sync
sync
```

Four minutes at ~12 MB/s. Anything faster means it went somewhere
wrong. **Pull the stick before rebooting the build machine.**

---

## Also true

- Nothing is published, so any installed machine can never update.
  `nexus doctor` reports this rather than letting it look healthy.
  `image/publish.sh` exists and has never been run.
- The website exists as a single `index.html` on the Pop laptop.
  Not hosted. Needs the logo (a white node-graph N), a real
  screenshot, and a repo link.
- The repo is not public.
- `showcase.profile` has one requirement that cannot be resolved.
- The Asus currently has a hand-made 4 GB swapfile at `/var/swapfile`
  and `nmap` layered.

## Key documents

`README.md`, `docs/overview.md`, `docs/vision.md`,
`docs/specifications/00-decisions.md` (14 numbered decisions — the
reasoning not recoverable from the code), `image/README.md`.
