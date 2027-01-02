# Deletion audit: what is left after a file is deleted

Nexus-CORE, branch `f45`, image `localhost/nexus-os:f45-kde` built from
872b598 (`nexus 0.2.34`). Written 8 December 2026 by Claude, read-only:
no code or settings were changed for it.

**The question.** When someone deletes a file on Nexus, where can the
file, or traces of it (its name, contents, thumbnail, metadata), still
be found afterwards?

**How it was checked.**
- Commands that only read, run in a throwaway container of the image
  (log: `~/Documents/nexus-test-logs/deletion-audit-image-20261208-092955.log`).
- The repository.
- Results reported from the Asus install of 7 Dec (docs/HISTORY.md patch 167)
  and the Asus `lsblk --discard` of 8 Dec.

**Kinds of evidence.** Each item says which kind it rests on:
- **image:** read from the f45-kde image.
- **repo:** read from this repository.
- **Asus:** reported from the real machine.
- **upstream:** how the software behaves according to its own
  documentation or design; not checked on a Nexus machine here.

Where something still needs a check on real hardware, it says so.

## What LUKS already covers, and what it does not

The Asus was installed encrypted (LUKS2, "Encrypt my data" ticked by
default since 0.2.28). For every item below this means:

- **Covered:** someone who takes the disk, or the machine while it is
  off, reads nothing. Everything below sits on the encrypted disk:
  Trash, caches, the journal, old deployments, the free space where
  deleted blocks used to be. None of it leaks to a person without the
  passphrase.
- **Not covered:**
  - anyone who can use the machine while it is unlocked: running, or
    suspended (the key stays in memory during suspend);
  - malware running as the user or as root;
  - anyone the passphrase is given to;
  - a disk installed without encryption. `nexus doctor` and
    `nexus security` already report that case
    (`cli/src/doctor.cpp`, `cli/src/security.cpp`).

So every leftover below matters mainly against a person or program
that already has access to the unlocked machine: another user of the
laptop, a repair shop given the password, or a compromise. It does not
matter against a lost or stolen machine that was off.

## What cannot be fixed on an SSD, and the one thing that works

- **Overwriting a file does not reach the old data.** The SSD's
  controller writes new data elsewhere (wear levelling), keeps spare
  blocks the system cannot see, and erases old cells when it chooses.
  `shred`, "secure delete" tools and file-level wipes give no
  guarantee on an SSD.
- **btrfs makes it worse.** It is copy-on-write: a changed or deleted
  file's old blocks are left in free space, not overwritten in place.
  Btrfs is the layout of the Asus install (Automatic on the
  Installation Destination screen, docs/HISTORY.md patch 167).
- **TRIM tells the SSD a block is free.** Most SSDs then read it back
  as zeros, but how long the cells actually keep the data is up to the
  drive's firmware. It is not a guarantee either.
- **The only reliable answer is encryption.** Decide at install time,
  then destroy the key, not the data:
  - **To retire or give away the whole disk:** a crypto-erase.
    - `cryptsetup luksErase` removes every key slot, so the data can
      never be decrypted again.
    - Or the drive's own sanitize or format command: NVMe
      `nvme format --ses=2`, or ATA Secure Erase.
  - **For a single file:** nothing short of re-encrypting the whole
    disk.

  Nexus does not offer a crypto-erase today. Proposal 12 below.

## Summary

| # | Where it stays | What stays | Nexus handles it today | Proposal |
|---|---|---|---|---|
| 1 | Trash (`~/.local/share/Trash`) | whole file, its original path, date deleted | no | report its size in `nexus doctor`; no automatic emptying |
| 2 | Thumbnail cache (`~/.cache/thumbnails`) | a small copy of images, videos, PDFs and other documents | no | `nexus privacy` report and `--apply` clean |
| 3 | Baloo file index | names and, if turned on, words from files | **yes, by Fedora's default:** home is not indexed | keep; report if someone turns it on |
| 4 | Recent files (activity database, `recently-used.xbel`, `RecentDocuments`) | full path, name, which app, when | no | setting on by default; report and clean |
| 5 | Clipboard history (Klipper) | copied text and images, across restarts | no | same |
| 6 | Per-app memory (Okular, Kate, Gwenview, Dolphin, Firefox) | names, paths, positions, notes, download list | no | name them in the report; mostly not Nexus's to change |
| 7 | Flatpak app data after uninstall (`~/.var/app/<id>`) | everything the app saved | **partly:** says the data is kept, never deletes it | an opt-in `--delete-data`; orphaned data in doctor |
| 8 | Old ostree deployments' `/etc` | old system settings, including old password hashes and Wi-Fi keys | no | say so after a password change; `rpm-ostree cleanup -r` named, never automatic |
| 9 | systemd journal (`/var/log/journal`) | file names in messages, every `sudo` command line | no | a retention limit (proposal: 4 weeks) |
| 10 | Core dumps (`/var/lib/systemd/coredump`) | the memory of a crashed program, which can hold file contents; kept 2 weeks | no | shorter keep time or off, opt-in; trade-off: bug reports |
| 11 | Shell history (`~/.bash_history`) | commands typed, file names in them | no | document `HISTCONTROL=ignorespace`; no change by default |
| 12 | Free space on the SSD (TRIM through LUKS) | old blocks until the drive erases them; which blocks are free is visible | LUKS covers the contents; TRIM confirmed to reach the SSD on the Asus | a `nexus` crypto-erase guide; keep TRIM on |
| 13 | `/var/tmp` | whatever programs left there, for up to 30 days | upstream setting | none needed |
| 14 | Nexus's own records | package names, `/etc/fstab` backups, server backups | partly | named in the report; server backups have no limit |
| 15 | Containers, toolbox, distrobox | copies of files used inside them | no | name in the report |

## The items

### 1. Trash

- **Evidence (upstream):** KDE's Delete key and "Move to Trash" put
  the file in `~/.local/share/Trash/files/`. Its original path and the
  date go in `~/.local/share/Trash/info/<name>.trashinfo`. Shift+Delete
  skips the Trash.
- **Evidence (image):** there is no `ktrashrc` anywhere in the image,
  so KDE's defaults apply. KDE's defaults have no automatic emptying.
  (The Trash settings page offers a time and a size limit, both off by
  default.)
- **Nexus today:** nothing.
- **Proposal:** `nexus doctor` (report only) gives the Trash's size
  and age, for example "Trash: 2.3 GB, oldest item 5 months", with the
  KDE setting that empties it automatically.
- **Trade-off:** setting automatic emptying for everyone would destroy
  something someone meant to get back. That has to be the person's
  choice, not a default.
- **Note:** emptying the Trash only frees the blocks. On an SSD that is
  the limit described above.

### 2. Thumbnail cache

- **Evidence (image):** KDE's preview makers are installed
  (`kio-extras`, `/usr/lib64/qt6/plugins/kf6/thumbcreator/`: images,
  JPEG, audio, ebook, comic book, DjVu, fonts, folders and others).
  Dolphin shows previews by default.
- **Evidence (upstream):** previews are saved under
  `~/.cache/thumbnails/{normal,large,x-large,xx-large}/` as PNG files.
  Each is named after the MD5 of the file's address and carries that
  address inside it. They are not removed when the file is deleted or
  the Trash is emptied. There is no size or age limit by default.
- **Not confirmed on a Nexus machine:** that deleting a file leaves its
  thumbnail. See "Checks on the Asus" below.
- **Nexus today:** nothing.
- **Proposal:** `nexus privacy` (new, report only) lists the cache's
  size and how many thumbnails point at files that no longer exist.
  `nexus privacy --apply` removes those, or all thumbnails.
- **Trade-off:** none for the person's data, since thumbnails are
  remade on demand. Removing all of them makes folders full of photos
  slow to open once.

### 3. Baloo (KDE's file search index)

- **Evidence (image):** Baloo is installed (`kf6-baloo-6.32.0`).
  Fedora's KDE settings (`kde-settings`) put
  `/usr/share/kde-settings/kde-profile/default/xdg/` on
  `XDG_CONFIG_DIRS` (`/etc/xdg/plasma-workspace/env/env.sh`). Its
  `baloofilerc` reads:
  ```
  [General]
  exclude folders[$e]=$HOME
  ```
  So the home folder is not indexed unless the person changes it in
  System Settings > Search > File Search.
- **Nexus today:** handled by Fedora's default. Nexus does not change
  it.
- **If someone turns indexing on:** the index
  (`~/.local/share/baloo/index`) holds file names and paths. With
  "Index file content" on, it also holds words from inside the files.
  Entries for deleted files are removed while Baloo runs, but the
  index file's freed space is not wiped. A deleted file's name and
  words can stay in the index file until that space is reused (that
  is how its database stores data; not checked here).
- **Proposal:** keep the default. `nexus privacy` says whether
  indexing is on and how big the index is. Turning it off and removing
  the index (`balooctl6 disable && balooctl6 purge`) is the person's
  choice.
- **Trade-off:** none to keeping it.

### 4. Recent files

- **Evidence (image):** `kactivitymanagerd-6.8.4` and
  `plasma-activities` are installed. There is no
  `kactivitymanagerd-pluginsrc` in `/etc/xdg` or in the kde-settings
  profile, so KDE's default applies: remember opened documents, without
  limit.
- **Evidence (upstream):** three places record files that were opened:
  - **The activity manager's database,**
    `~/.local/share/kactivitymanagerd/resources/database` (SQLite). It
    feeds "Recent Files" in the launcher, Dolphin's "Recent Files" and
    the KRunner results. For each file: the full path, the app, and
    when.
  - **`~/.local/share/recently-used.xbel`**, used by GTK apps and also
    written by KDE.
  - **`~/.local/share/RecentDocuments/*.desktop`**, the older KDE
    list, still written by some apps.

  None of them drops an entry when the file is deleted; at most it is
  hidden from view.
- **Nexus today:** nothing.
- **Proposal:** `nexus privacy` reports how many recent-file entries
  point at files that no longer exist, and names the setting (System
  Settings > Recent Files: "Keep history", "Do not remember"). With
  `--apply` it clears the three lists.
- **Trade-off:** Recent Files becomes empty once, and the person loses
  their way back to things they did open. Turning remembering off by
  default would make Nexus behave differently from every other KDE
  system, against what people expect. Recommended: no change by
  default; the report and the clean on request.

### 5. Clipboard history

- **Evidence (upstream):** Plasma's clipboard (Klipper, part of
  `plasma-workspace`, installed) keeps a history. By default it is
  saved to `~/.local/share/klipper/history2.lst` and survives restarts,
  pictures included.
- **Evidence (image):** no `klipperrc` anywhere in the image, so the
  defaults apply.
- **Evidence for the copy problem:** a file's contents copied from an
  editor stay there after the file is deleted.
- **Nexus today:** nothing.
- **Proposal:** in the same report: history size, and whether it is
  kept across restarts. `--apply` clears it.
- **Trade-off:** none. A default of "not kept across restarts" is
  reasonable but changes KDE behaviour people rely on. Leave it to the
  person.

### 6. Per-app memory

- **Evidence (image):** these are installed:
  - `okular-26.08.3`
  - `kate-26.08.3`
  - `gwenview-26.08.3`
  - `dolphin-26.08.3`
  - `spectacle-6.8.4`
  - `firefox-161.0` (an RPM, not the Flatpak)
- **Evidence (upstream):** each keeps its own record, which a delete
  does not reach:
  - **Okular:** `~/.local/share/okular/docdata/` holds one file per
    document opened (its name, the last page, annotations not saved
    into the PDF).
  - **Kate:** recent files in `~/.config/katerc`, and sessions in
    `~/.local/share/kate/` (which can hold the text of unsaved
    documents).
  - **Gwenview:** recent folders in its configuration.
  - **Dolphin:** recent places in `~/.local/share/user-places.xbel`.
  - **Firefox:** the download list keeps the file name and source after
    the file is deleted; its cache and history too.
- **Evidence (repo):** the only Firefox setting Nexus ships is
  `image/firefox/policies.json` → `/etc/firefox/policies/policies.json`.
  It is telemetry and sponsored content only; nothing about history.
- **Nexus today:** nothing.
- **Proposal:** the report names these places. Clearing them belongs
  in each app's own settings (Firefox: Settings > Privacy > "Clear
  history when Firefox closes").
- **Trade-off:** clearing app data from outside an app risks
  corrupting it while it runs. Recommended: name, do not clean.

### 7. Flatpak app data after uninstall

- **Evidence (repo):** `cli/src/app.cpp:127` prints "Your files in
  ~/.var/app/<id> are kept." and runs
  `flatpak uninstall --system --noninteractive <id>`, without
  `--delete-data`. The Shop says the same:
  `gui/shop/qml/Main.qml:65`, "Your own files it saved (in
  ~/.var/app/<id>) are kept."
- **Evidence (upstream):** `flatpak uninstall` leaves
  `~/.var/app/<id>/` (config, data, cache) in place;
  `flatpak uninstall --delete-data` removes it.
- **Nexus today:** partly. It says clearly that the data stays, but
  offers no way to remove it and does not report data left by apps
  removed earlier.
- **Proposal:**
  - `nexus app remove <id> --delete-data --apply` shows the folder and
    its size first, then removes the app and `~/.var/app/<id>`. The
    Shop gets a matching checkbox, off by default.
  - `nexus doctor` (report only) lists `~/.var/app/*` folders whose app
    is no longer installed, with their sizes.
- **Trade-off:** deleting app data is final. Game saves, mail and
  notes live there. Off by default, shown before it is done, and only
  with `--apply`. That is the existing Nexus rule.

### 8. Old ostree deployments' `/etc`

- **Evidence (image):** `/usr/lib/ostree/prepare-root.conf` has
  composefs enabled and a read-only sysroot. Updates go through
  `bootc` and `rpm-ostree`.
- **Evidence (repo):** `nexus rollback` and `nexus update` keep the
  previous deployment as the way back (`cli/src/rollback.cpp`,
  `cli/src/update.cpp`). Nexus never removes it, except for
  `rpm-ostree cleanup --pending`, which removes only an update not yet
  started.
- **Evidence (upstream):** each deployment has its own copy of `/etc`
  under `/ostree/deploy/default/deploy/<checksum>.<n>/etc`, made when
  that deployment was created. A change to `/etc` afterwards reaches
  only the running deployment, not the rollback. What stays there:
  - the old `/etc/shadow`, so a password changed after the last update
    keeps its old hash in the rollback;
  - old Wi-Fi keys in `/etc/NetworkManager/system-connections/`;
  - removed SSH host keys, and anything else deleted from `/etc`.

  Everything there is readable only by root. It goes when that
  deployment is pruned, normally at the second update after the
  change.
- **Evidence (repo, Nexus's own):** 0.2.32's
  `sudo nexus doctor --apply` leaves `/etc/fstab.before-nexus-<time>`
  in `/etc`. It carries over into every later deployment until someone
  deletes it. It holds disk UUIDs only, no secrets.
- **Nexus today:** nothing.
- **Proposal:**
  - **No automatic change.** The rollback is the safety net Nexus is
    built around.
  - `nexus security` says: "a password change reaches the rollback
    entry only at the next update; to remove the old one now:
    `sudo rpm-ostree cleanup -r`".
- **Trade-off:** `cleanup -r` removes the way back until the next
  update. Report it; never do it by default.

### 9. The systemd journal

- **Evidence (image):**
  `/usr/lib/systemd/journald.conf.d/10-centos-bootc-persistent.conf`
  sets `Storage=persistent`, so the journal is kept on disk in
  `/var/log/journal`. `MaxRetentionSec` and `SystemMaxUse` are not set
  anywhere (`/usr/lib/systemd/journald.conf`: commented out). So it is
  kept with no time limit, up to the default size: 10% of the
  filesystem, at most 4 GB.
- **Evidence (upstream):**
  - `sudo` logs every command it runs, with its full command line, so
    `sudo rm /home/a/secret.pdf` is in the journal with the file name.
  - Programs, KIO and the kernel log file names in their errors.
  - Nothing removes them when the file goes.
- **Evidence (repo):** Nexus reads the journal for this start only
  (`cli/src/doctor.cpp:823`, `journalctl -k -b`) and for a server's
  unit (`cli/src/server.cpp:502`). Nothing in Nexus needs old
  journals.
- **Nexus today:** nothing.
- **Proposal:** a drop-in,
  `/usr/lib/systemd/journald.conf.d/60-nexus-retention.conf`, with
  `MaxRetentionSec=4week`. A month of history is enough to debug
  "since the last update", and file names stop staying for years.
- **Trade-off:** a problem older than four weeks cannot be traced in
  the logs. This changes every machine on update. It is a default the
  person can override in `/etc/systemd/journald.conf.d/`, so it fits
  the "no forced-on features" rule only if it is said in the release
  notes and in `nexus security`.

### 10. Core dumps

- **Evidence (image):** `/usr/lib/sysctl.d/50-coredump.conf` pipes
  every crash to systemd-coredump.
  `/usr/lib/systemd/coredump.conf` is all defaults: `Storage=external`,
  so dumps are saved to `/var/lib/systemd/coredump/`. Dumps of set-uid
  programs are included (`fs.suid_dumpable=2`).
- **Evidence (upstream):** a dump is the crashed program's memory:
  - an editor's dump holds the document it had open;
  - a viewer's dump holds the picture or PDF.

  They are removed after two weeks (image:
  `/usr/lib/tmpfiles.d/systemd.conf`,
  `d /var/lib/systemd/coredump 0755 root root 2w`) and when they pass
  the size limit.
- **Nexus today:** nothing. No crash reporter is installed (`abrt` is
  not in the image).
- **Proposal:** none by default; `Storage=none`, or a shorter keep
  time, as an opt-in in `nexus security`. Dumps are already removed
  after two weeks, and they are the only way a crash can be reported
  usefully.
- **Trade-off:** with dumps off, a crash leaves only a stack trace in
  the journal, and some bugs cannot be fixed from that.

### 11. Shell history

- **Evidence (image):** `/etc/profile`: `HISTSIZE=1000`, and
  `HISTCONTROL=ignoredups`, or `ignoreboth` when the person already
  set `ignorespace`. `/etc/skel/.bashrc` is Fedora's. Nexus adds its
  prompt (`image/prompt/nexus-prompt.sh`), not history settings.
  History is written to `~/.bash_history` when a shell exits.
- **What stays:** every command typed, with any file names in it,
  until it scrolls out of the last 1000.
- **Nexus today:** nothing.
- **Proposal:** none in the image. Document, in the "nexus privacy"
  report or the user guide, that a command started with a space is
  not saved (`ignorespace` is part of `ignoreboth`), and that
  `history -c && history -w` clears it.
- **Trade-off:** setting `HISTCONTROL=ignoreboth` for everyone is
  harmless. Turning history off would remove something people use
  every day.

### 12. TRIM through LUKS (crypttab `discard`)

- **Evidence (image):**
  - `fstrim.timer` is enabled (Fedora's preset,
    `enable fstrim.timer`); it trims mounted filesystems once a week.
  - The image has no `/etc/crypttab`. Anaconda writes it at install
    time, so whether it says `discard` is decided by the installer, not
    the image.
  - The kickstart (`image/config-installer.toml`) sets no crypttab
    options.
- **Evidence (Asus, 7 Dec):** `/sysroot` is mounted with
  `ssd,discard=async`. Btrfs turns that on by itself only when the
  device below it accepts discards.
- **Evidence (Asus, 8 Dec): TRIM reaches the SSD, confirmed.**
  `lsblk --discard` shows the LUKS device (`luks-9bdd29cb…`) with
  DISC-GRAN 512B and DISC-MAX 2T, the same as the partition under it
  (`nvme0n1p3`). A device-mapper layer that dropped discards would
  show 0 there. So TRIM passes through the encryption to the drive.
- **Not read:** `/etc/crypttab` itself (it needs sudo), so whether
  the pass-through comes from a crypttab `discard` option or from the
  LUKS2 header's `allow-discards` flag is not known. That changes
  nothing about the result.
- **What TRIM through LUKS reveals:** not contents. Someone with the
  disk but not the passphrase can see which blocks are unused, and so
  roughly how full the disk is, that the filesystem is btrfs, and in
  theory patterns of use. That is the known, documented cost
  (`cryptsetup` FAQ). Without TRIM, deleted data stays on the flash
  longer and the SSD slows down and wears faster.
- **Nexus today:** follows Fedora's defaults. LUKS covers the
  contents.
- **Proposal:**
  - **Keep TRIM on.** For a laptop the speed and wear cost of turning
    it off is real, and the leak is metadata only.
  - **Say it** in `nexus security`, as one line: "TRIM passes through
    the encryption: the free space is visible, not what was in it".
  - **Add a documented crypto-erase** for giving a disk away:
    `nexus` explains `cryptsetup luksErase` and the drive's sanitize
    command, as a guide or a report, never as an automatic action.

### 13. `/var/tmp` and `/tmp`

- **Evidence (image):** `/usr/lib/tmpfiles.d/tmp.conf`:
  `q /tmp 1777 root root 10d` and `q /var/tmp 1777 root root 30d`.
  `tmp.mount` is static, so `/tmp` is a RAM disk on Fedora and is gone
  at every restart.
- **What stays:** files programs put in `/var/tmp`, for up to 30 days.
- **Nexus today:** upstream defaults. Fine. No proposal.

### 14. Nexus's own records

- **Evidence (repo):**
  - **The history log:** `/var/lib/nexus/transactions.log` (root) and
    `~/.local/state/nexus/transactions.log` keep what was installed
    and removed, by name, for ever
    (`system/include/nexus/system/transaction_log.hpp`).
  - **fstab backups:** `doctor --apply` keeps
    `/etc/fstab.before-nexus-*` (see 8).
  - **Server backups:** `nexus server backup` writes
    `/var/lib/nexus/backups/<name>-<time>.tar.gz` (root only, 0700:
    `/usr/lib/tmpfiles.d/nexus-backups.conf` in the image;
    `cli/src/server.cpp:701`).
    No count or age limit: a deleted website file stays in every
    earlier backup.
  - **Server data:** `nexus server remove` keeps the data
    (`cli/src/server.cpp:142`, "the data stays").
- **Nexus today:** each of these is stated where it happens. None of
  them is ever removed by Nexus.
- **Proposal:**
  - `nexus server backup --keep N`, with no default limit (a backup
    that removes old backups by itself is a surprise). Name the folder
    and its size in `nexus server`.
  - Package names in the history log are not file contents; keep
    them.

### 15. Containers, toolbox, distrobox

- **Evidence (repo):** `nexus cyber` makes containers. The isolated
  one has its own `~/.local/share/nexus-cyber-isolated/work`
  (`docs/SECURITY-LEDGER.md` item 15). Toolbox and distrobox share the
  home folder.
- **What stays:** files copied into a container's own storage
  (`~/.local/share/containers/`) or into the isolated work folder stay
  after the original is deleted on the host, until the container is
  removed.
- **Nexus today:** nothing beyond what `nexus cyber` prints.
- **Proposal:** name `~/.local/share/nexus-cyber-isolated/work` and the
  container storage size in the report. No automatic cleaning.

### Looked for and not present

- **File-name databases** (`plocate`, `mlocate`): not installed, so
  there is no system-wide list of file names (`updatedb`).
- **Automatic snapshots** (`snapper`, `timeshift`) and backup tools
  (`deja-dup`, `kup`): not installed, so there are no hidden copies of
  deleted files. Btrfs subvolumes exist (`root`, `home`), but nothing
  snapshots them.
- **Swap on disk:** none. Swap is compressed in RAM
  (`zram-generator-defaults`, `/usr/lib/systemd/zram-generator.conf`:
  `zram-size = min(ram, 8192)`), gone at power-off. `nexus doctor`
  already warns when a disk swap is unencrypted
  (`cli/src/doctor.cpp:1009`).
- **Hibernation:** not set up, so no memory image is written to disk.
- **Crash reporter** (`abrt`): not installed.

## Checks on the Asus (read-only)

To turn the inferences above into results. Item 12's main question is
answered (8 Dec, `lsblk --discard`: TRIM reaches the SSD); the first two
lines below only say where the setting comes from.

```
# 12. Where the TRIM pass-through is set (crypttab or the LUKS2 header)
sudo cat /etc/crypttab
sudo cryptsetup luksDump "$(sudo blkid -t TYPE=crypto_LUKS -o device | head -1)" | grep -i flags

# 2. Does a deleted picture's thumbnail stay?
#    (open ~/Pictures in Dolphin with previews on first, then delete one
#    picture and empty the Trash; replace the file name)
f="$HOME/Pictures/example.png"
python3 -c 'import hashlib,sys,urllib.parse; print(hashlib.md5(("file://"+urllib.parse.quote(sys.argv[1])).encode()).hexdigest())' "$f"
ls ~/.cache/thumbnails/*/ | grep <the hash printed above>

# 4. Recent files of deleted files
ls -la ~/.local/share/kactivitymanagerd/resources/ ~/.local/share/RecentDocuments/ 2>/dev/null; ls -la ~/.local/share/recently-used.xbel

# 9. How far back the journal goes, and its size
journalctl --list-boots | head -3; journalctl --disk-usage

# 10. Core dumps kept now
ls -la /var/lib/systemd/coredump

# 8. Deployments kept, and their /etc
rpm-ostree status
```

## Recommended order, if any of this is done

1. **The guide and the `nexus security` lines.** These are documentation
   only and change nothing on the machine:
   - TRIM (12): one line saying TRIM passes through the encryption
     (confirmed on the Asus), and
     what that does and does not reveal;
   - the old password in the rollback entry (8);
   - a crypto-erase guide for giving a disk away (12).
2. **Flatpak data (7).** Orphaned app data in `nexus doctor`, and an
   opt-in `--delete-data`. This is the biggest amount of leftover data,
   and what people expect "uninstall" to remove.
3. **`nexus privacy` (2, 4, 5, plus naming 1, 3, 6, 15).** A report,
   with `--apply` cleaning the thumbnails, recent files and clipboard
   history.
4. **Journal retention (9).** A default change, so it needs a
   release-notes line.
5. **Server backup retention (14).** `--keep N`, opt-in.

Nothing here can make a deleted file unrecoverable on an SSD except the
encryption that is already on by default. Everything above is about
traces visible while the machine is unlocked.
