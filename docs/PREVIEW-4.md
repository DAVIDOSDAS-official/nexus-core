# Preview 4: build steps and the Acer test

Prepared 30 November 2026 for version 0.2.23. Nothing in this file has
been built or published yet. Every step that writes to a disk or needs
`sudo` is yours to run.

## Before building

1. **Not in Preview 4:** the first-boot welcome and opt-in tiling (David,
   30 Nov). They head Preview 5 (HANDOFF.md, Next; the notes are in docs/HISTORY.md).
2. **The published images are 0.2.23** (checked 30 Nov: kde
   `sha256:bc1027f8…`, minimal `sha256:a66909b9…`). Check the version labels:

   ```bash
   podman pull ghcr.io/davidosdas-official/nexus-core:kde
   podman pull ghcr.io/davidosdas-official/nexus-core:minimal
   podman image inspect --format '{{index .Labels "nexus.version"}}' ghcr.io/davidosdas-official/nexus-core:kde
   podman image inspect --format '{{index .Labels "nexus.version"}}' ghcr.io/davidosdas-official/nexus-core:minimal
   ```

   Both must print `0.2.23`.
3. **Disk space:** at least 20 GB free for each build (the script checks).
   Today this machine has about 150 GB free.

## Building: two ways

### A. On GitHub (recommended for a release)

Each ISO gets a GitHub build attestation, so anyone can check that the
file came from the repository and not from a laptop. This workflow
(`installer-iso.yml`, 0.1.81) **has never run**, so its first run is also
its test.

It builds from whatever `main` is on GitHub. The version in the ISO's
name comes from CMakeLists.txt there, and the image is the signed one
on ghcr.

**Start it (twice, once per edition):**
1. Open https://github.com/DAVIDOSDAS-official/nexus-core/actions
2. In the left list, click **Installer ISO**.
3. On the right, click **Run workflow**. A small panel opens:
   - "Use workflow from": **Branch: main**
   - "Edition": **kde**
   - Click the green **Run workflow**.
4. Do it again with "Edition": **minimal**. The two run side by side and
   take about 30 to 60 minutes each (the limit is 3 hours).

From the terminal instead:

```bash
gh workflow run installer-iso.yml --repo DAVIDOSDAS-official/nexus-core -f profile=kde
gh workflow run installer-iso.yml --repo DAVIDOSDAS-official/nexus-core -f profile=minimal
gh run list --workflow=installer-iso.yml --repo DAVIDOSDAS-official/nexus-core
```

**When each run finishes (green tick), check on its page:**
- **Verify the signed image** says `Signature checked: ghcr.io/davidosdas-official/nexus-core@sha256:…`.
  For 0.2.23 that is `bc1027f8…` (kde) and `a66909b9…` (minimal), unless a
  newer image was published since.
- The **Summary** shows `nexus-core-kde-0.2.23.iso`, its sha256, and
  `nexus-build.txt` with `nexus version: nexus 0.2.23` and the same digest.
- Under **Artifacts**, one download named `nexus-core-kde-0.2.23.iso` (about
  3 GB). It is a zip with the ISO, its `.sha256` and `nexus-build.txt`.

**Download and check it:**

```bash
mkdir -p ~/nexus-isos && cd ~/nexus-isos
gh run download <run-id> --repo DAVIDOSDAS-official/nexus-core   # run-id from `gh run list`
cd nexus-core-kde-0.2.23.iso
sha256sum -c nexus-core-kde-0.2.23.iso.sha256
gh attestation verify nexus-core-kde-0.2.23.iso --repo DAVIDOSDAS-official/nexus-core
```

`sha256sum -c` must say `OK`, and `gh attestation verify` must say the
verification succeeded. Do the same for the minimal run.

**If a run fails (red cross):** send me the run's link or its id. I will read
the log with `gh run view <run-id> --log-failed`. Then we fall back to
the laptop build below.

### B. On this machine (the way Previews 1 to 3 were built)

The ISO tools are missing since the reinstall. Install them once:

```bash
sudo apt install xorriso cpio isomd5sum mtools
```

Then build the two ISOs one after the other (about 15 to 30 minutes each).
`systemd-inhibit` keeps the laptop from sleeping: one build hung for
hours once when it did.

```bash
cd ~/Documents/nexus-core
mkdir -p ~/nexus-isos ~/Documents/nexus-test-logs

systemd-inhibit --what=sleep:idle --why="Nexus ISO" \
  env PROFILE=minimal IMAGE=ghcr.io/davidosdas-official/nexus-core:minimal \
  ./image/build-installer.sh 2>&1 | tee ~/Documents/nexus-test-logs/iso-minimal-0.2.23-$(date +%Y%m%d-%H%M%S).log
mv output/bootiso/install.iso ~/nexus-isos/nexus-core-minimal-preview4.iso
cp output/nexus-build.txt ~/nexus-isos/nexus-core-minimal-preview4.build.txt

systemd-inhibit --what=sleep:idle --why="Nexus ISO" \
  env PROFILE=kde IMAGE=ghcr.io/davidosdas-official/nexus-core:kde \
  ./image/build-installer.sh 2>&1 | tee ~/Documents/nexus-test-logs/iso-kde-0.2.23-$(date +%Y%m%d-%H%M%S).log
mv output/bootiso/install.iso ~/nexus-isos/nexus-core-preview4.iso
cp output/nexus-build.txt ~/nexus-isos/nexus-core-preview4.build.txt
```

The script asks for your password: it hands the image to root's storage
for the builder.

### Checking a built ISO (either way)

```bash
cd ~/nexus-isos
sha256sum nexus-core-preview4.iso nexus-core-minimal-preview4.iso
cat nexus-core-preview4.build.txt          # must say nexus 0.2.23 and the ghcr image
checkisomd5 nexus-core-preview4.iso        # the checksum written into the ISO
```

What to look for in the build log:
- "Boot menus made quiet: 3 of 3"
- no "The build did not finish"
- `nexus version: 0.2.23` in the summary

Writing it to a USB stick: use KDE Partition Manager or GNOME Disks
("Restore Disk Image"), or `dd`. Run `lsblk` first and check the device
name: writing to the wrong one erases it.

## The Acer test (fresh install, next to Pop!_OS)

Write down each result as Passed, Failed, or Not run, with a photo or the
output if it failed. The Acer has the Intel AX211 Wi-Fi card (8086:51f1).

**Before installing**
- [ ] Back up anything on the Acer you want to keep.
- [ ] Pop!_OS has free, unpartitioned space left for Nexus (30 GB or more).
- [ ] The USB stick boots, and the installer shows Nexus branding, not Fedora's.

**Install and first boot**
- [ ] The installer puts Nexus into the free space, and Pop!_OS is untouched.
- [ ] The first restart goes straight into Nexus, which asks for the disk password.
- [ ] First boot asks about add-ons once (one minute, then the login screen).

**Wi-Fi with no extra step** (0.2.13, the reason for this preview)
- [ ] Wi-Fi networks show up right after login, with no cable or phone.
- [ ] `nmcli radio` shows `WIFI-HW enabled`.
- [ ] `rpm -q iwlwifi-mvm-firmware` prints a version.

**Health**
- [ ] `nexus doctor`: no Problem lines. Write down any warning.
- [ ] `systemctl --failed` shows 0 units.
- [ ] `nexus doctor` names the Wi-Fi card as ok (0.2.14).

**The terminal** (0.2.15, 0.2.22)
- [ ] Konsole shows the new prompt: a blank line, cyan user@host, a blue folder, a green arrow.
- [ ] It is readable on both the light and the dark Konsole scheme.
- [ ] `fastfetch` shows the Nexus N in teal and white and "Nexus-CORE 0.2.23".
- [ ] Opening a terminal does not run fastfetch by itself.
- [ ] `rsync --version` and `sudo parted --version` both work.

**Everyday tools** (0.2.15, 0.2.19, KDE edition)
- [ ] Print Screen saves to ~/Pictures/Screenshots and copies to the clipboard, with no dialog.
- [ ] KDE Partition Manager opens. Wipe a spare USB stick with it.
- [ ] LibreOffice Writer, Haruna, Elisa and KCalc open.
- [ ] If you have a printer, scanner or webcam: print a page, scan one, open Kamoso.

**Add-ons** (0.2.12, 0.2.16, 0.2.18, 0.2.20)
- [ ] `ls /var/cache/libdnf5`: write down what is there before running setup.
- [ ] `nexus setup` with every add-on: no "nothing available provides this".
- [ ] `nexus setup codecs --commands` plans the five packages, with intel-media-driver, as **one `rpm-ostree install`** (a container showed `dnf install`, because it is not an installed system). Nothing should mention ffmpeg or openh264.
- [ ] `sudo nexus setup codecs --apply`, restart, then play an H.264 and an H.265 video in Haruna and in Firefox.
- [ ] `sudo nexus setup school --apply` installs Xournal++ from Flathub and shows its permissions.
- [ ] One setup with several add-ons asks once for the packages, then once per Flatpak. `rpm-ostree status` shows one new deployment.

**Updates and rollback**
- [ ] `nexus update` shows what is new and changes nothing.
- [ ] `sudo nexus update --apply`, then restart: `nexus --version` shows the new version, if there is one.
- [ ] Rollback: at the boot menu, choose the previous entry. Nexus starts in the earlier version. `rpm-ostree status` shows which one is booted.
- [ ] Restart normally: the newest version comes back.

**Dual boot with Pop!_OS**
- [ ] `sudo nexus dualboot` lists Pop!_OS 24.04.
- [ ] `sudo nexus dualboot 1 --apply` restarts into Pop!_OS. Secure Boot must be off, because Pop's boot loader is unsigned.
- [ ] Restarting from Pop!_OS returns to Nexus.

Bring back: the results, `nexus doctor` output, and `rpm-ostree status`.
