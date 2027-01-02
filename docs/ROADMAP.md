# Nexus-CORE: what gets built

Written 28 October 2026; boxes ticked against the code of 0.2.45 on 31 December 2026. What is open now is in [HANDOFF.md](../HANDOFF.md); this file is the longer list of ideas.

Keep a copy outside the repo (e.g. `~/Documents/nexus-notes/ROADMAP.md`) and one in the repo at `docs/ROADMAP.md`.

---

## 1. Rules that never change

- Nothing changes the system without `--apply`. Every change is recorded in `nexus history`.
- Nexus informs and warns, then lets the person decide. It never forces anything on (location, time zone and similar stay opt-in).
- Nexus-CORE stays automated and easy. Manual low-level work belongs to Bleedroot.
- Every profile does only its own job. No bloat: heavy tool sets (Kali and similar) go in opt-in containers.
- Linux next to Linux only. No Windows dual-boot claims and no Windows testing.
- Claude stays credited on commits (`Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`).
- The cosign private key is never pasted, shown or uploaded.
- Never show a time zone, location, IP or personal email in videos, posts or on the website.
- Build an ISO, copy it to `~/nexus-isos/`, and only then build the next one (each build clears `output/`).

---

## 2. Preview 4: done

| What | Version | Tested on the Asus |
|---|---|---|
| Fedora version check uses Bodhi (no false alarm) | 0.1.50 | yes (workflow) |
| First boot asks once; 1-minute reminder once per user | 0.1.51 | yes |
| Hand-typed `nexus setup --apply` disarms the reminder | 0.1.52 | yes |
| Add-on checks count Flatpaks; wallpaper set on any choice | 0.1.53 | yes |
| `nexus gaming [--apply]`: NTSync loaded at every start | 0.1.53–54 | yes |
| `nexus server`: Minecraft, website, logs, backup, remove, cockpit | 0.1.55 | partly (Cockpit apply) |
| Hosting add-on (Podman, Cockpit, firewall) | 0.1.55 | yes |
| firewalld on by default (public zone + KDE Connect, mDNS, Samba client) | 0.1.56 | yes ("Firewall: on") |
| Typo hints for `nexus server` options | 0.1.56 | yes |
| Firewall build step idempotent (weekly build #53 fix) | 0.1.57 | yes (build passed) |
| Installer "make room" next to another Linux (shrinks ext4, asks YES first) | 0.1.57–58 | **no** (0.1.58 fix untested) |
| Nexus next to Pop!_OS 24.04: systemd-boot chainload, `dualboot 1 --apply` | 0.1.57 | yes (Secure Boot off for Pop) |

## 3. Preview 4: still to do

**Tests (Asus):**
- [ ] Cockpit login in the browser (`https://localhost:9090`)
- [x] `sudo nexus server add minecraft --accept-eula --apply`, reached from another computer 1 Nov; not seen: a join from Minecraft on another device
- [ ] `sudo nexus server add website <folder> --apply`, then open it from the phone
- [ ] KDE Connect and printing with the firewall on

**Tests (VM):**
- [ ] Make-room question screen (0.1.58) with a nearly full ext4 disk

**Build:**
- [x] `nexus specs` (see section 4)
- [x] `nexus vpn check`: is a VPN active, DNS leak, kill switch on/off; Mullvad, Proton, Tailscale, own WireGuard
- [x] Development add-on, small/medium/full, with an opt-in Kali toolbox container
- [ ] Showcase edition: "insane UI, like from another universe", desktop to terminal, graphical add-on picker
- [x] The Pop!_OS pass noted (docs/HISTORY.md)

**Website and docs:**
- [ ] Note that Pop!_OS needs Secure Boot off for the dual-boot restart
- [x] Preview 4 release text, archive.org upload, GitHub release

**Promotion:**
- [ ] "Not vibe-coded" video: open about AI help; show tests, signing, real-hardware runs, the firewall found and fixed, the EULA not auto-accepted
- [ ] r/linux, Universal Blue forum, r/unixporn (Saturdays), DistroWatch later
- [ ] Reddit: no netlify.app links (banned site-wide); r/Fedora only in the weekly showcase thread

---

## 4. New ideas (28 Oct 2026), with the honest scope

### `nexus specs`: system info built in (next to build)
Replaces installing fastfetch/neofetch.
- The Nexus logo drawn in the terminal **in colour**, with a colour bar under it (all 16 terminal colours plus a true-colour gradient), so you can see the terminal shows them right.
- Host, model, Nexus version and edition, Fedora base, kernel, uptime, desktop, display and resolution, shell, CPU (model, cores, speed), GPU(s) and driver, RAM used/total, disks used/total, battery, Secure Boot, encryption, firewall, NTSync, installed add-ons, last update and image signature.
- Options: `--plain` (no colours, for scripts and bug reports), `--json`.
- Read straight from `/proc`, `/sys` and `os-release` in C++, so nothing extra is installed. Can be tested here.

### Nexus Guard: security, scoped honestly
"100× better than any Windows antivirus" can't be promised or proven, and making that claim would hurt the project's trust. What Nexus *can* do is something Windows antiviruses can't: check that the whole system is the signed image it should be.
- `nexus guard` (read-only): image signature verified, updates current, firewall on, Secure Boot, disk encrypted, open ports and what is listening, SSH settings, Flatpak apps with risky permissions, files in `/etc` changed from the image.
- `nexus guard scan <folder>`: ClamAV scan (opt-in add-on), e.g. Downloads.
- Optional: scan new files in Downloads automatically; warnings as desktop notifications.
- Graphical app later, in the same "organic" style as the other apps.

### Nexus Music / Media
- Yes: a library and player close to the Shop's look. Plays local music and video (MP4, MKV, FLAC, MP3…), imports folders and phones (with Nexus share), podcasts via RSS, Internet Archive and other free/Creative Commons sources, internet radio, and installs official apps (Spotify, etc.) as Flatpaks.
- No: downloading from Spotify or other DRM platforms. That breaks copy protection, is illegal in the EU and US, and gets the repo taken down.
- Maybe, opt-in: a downloader for non-DRM sites using yt-dlp (already in Fedora's own repos), with a clear note that the site's terms are the user's responsibility. Not built into the default image.

### Nexus AI: no "no limits" mode
A switch that removes the AI's safety limits won't be built. A disclaimer doesn't move responsibility off the project that ships it.
- Instead, **Expert mode**: no beginner explanations, shorter answers, and the AI can carry out system actions (install, configure servers, firewall, repairs) after showing the exact command and getting a yes, recorded in history like any `--apply`.
- Nexus doesn't lock anyone out of their own files. It's GPL and their PC, so what they change themselves is on them. Nexus just doesn't ship, document or automate a way to remove the limits.

### `nexus server publish`: a website everyone can see (29 Oct 2026)
Tested 29 Oct: `nexus server add website` works on the Asus itself. The phone was probably on mobile data or its VPN (not yet confirmed).
- Home hosting with `--domain` needs a domain, router port forwarding (80/443) and a real public IP (often missing: CGNAT). It also shows the home IP to every visitor, which is not acceptable.
- So: publish through a tunnel. The site goes out via a small server or service, the router stays untouched, and the home IP stays hidden. HTTPS is automatic.
- Choose the tunnel (own small VPS with WireGuard + Caddy, or a service), then build `nexus server publish <name> [--apply]` and `nexus server unpublish`.

### Calls on Nexus (baresip) (29 Oct 2026)
- baresip is in Fedora's own repos (`baresip`, `baresip-opus`, `baresip-pulse`, …), small, and scriptable from Python (the way Jarvis uses it).
- Possible: a "calls" add-on (baresip + Opus + audio), `nexus call` to make and answer internet (SIP) calls, and a base for Jarvis and the AI's voice.
- Needs a SIP account or a SIP app on the other side (e.g. Linphone), or another baresip. It doesn't call normal phone numbers without a paid provider.

### Already noted earlier
- Nexus share (built on LocalSend's protocol; app and terminal command)
- NVIDIA edition (separate image, MOK signing key, needs NVIDIA hardware to test)
- Multi-user support, Nexus-pet
- Bleedroot / Nexus-Nightmare (hard-mode edition)
- NEXUS-PACK ("Privacy, protection and control")
- Paid features later (about half a year out); everything free until then

### `nexus security`: direction (9 Nov 2026, from a design review)
Hard rules: no resident daemon, kernel module or listening socket; reads
and exits; changes nothing without --apply; never parses a file's
contents as root (anything that would: unprivileged, sandboxed, limited);
no signature database or update feed of its own; no report left on disk
(except a root-only 0600 baseline, if baselines come); nothing leaves the
machine. Never a false ok: what cannot be read says "not checked".
Next, by value:
1. Flatpak permission audit: filesystem=host/home, device=all,
   session-bus talk, overrides -- the real desktop threat.
2. Persistence inventory: system and user units, autostart, cron/at,
   shell rc files, /etc/ld.so.preload, udev rules, kernel modules;
   later a baseline and "what changed since".
3. `nexus security verify`: ostree fsck + the booted commit's
   signature. Covers /usr only -- /etc and /var (with /var/home) are
   not in it, and that is where persistence lives; say so. Slow
   (minutes): on request, not in the audit.
4. Cheap rootkit sanity: /etc/ld.so.preload present, setuid files
   writable by others, modules not from the kernel package.
Not: a resident scanner; "reset the mutable layer" (/var holds /home).

### From the outside review (9 Nov 2026), still open after 0.1.76
- runCommand with an argument vector (posix_spawn), not /bin/sh.
- `nexus cyber`: its own home folder (says it is not a sandbox since
  0.1.77). Needs distrobox-export to get the host's ~/.local/bin, not
  the box's $HOME.
- Pin Actions to commit SHAs; pin bootc-image-builder and the Fedora
  base to digests; the builder runs privileged. (Caddy, Minecraft, Kali
  and the dev boxes: by digest since 0.1.81. The ISO is built on GitHub
  with an attestation since 0.1.81.)
- (cli/src/main.cpp is one file per command area since 0.1.96;
  cli/src/cli.hpp says what they share.)
- The qcow2 build's nexus:nexus account: never publish a qcow2.

### To consider: lessons from other distributions (research, 8 Nov 2026)
Full report: `docs/research/distro-features-2026-11.md`. Nothing here is
decided; each is a candidate, with the report's own verdict.
- **Probably next:** keyless cosign + SBOM + provenance for the images;
  auto-rollback when a new image fails to boot -- DONE in 0.1.72 as
  Nexus's own boot check (not greenboot), see docs/HISTORY.md, patch 98; `nexus rollback` / `nexus rebase` (DONE in 0.1.73)
  that warn when /etc changes would be lost; one component description
  driving first boot, a settings app and the CLI help (Bazzite Portal
  style); gaming baseline (split lock + doctor DONE in 0.1.74): `kernel.split_lock_mitigate=0` (Intel),
  NTSYNC, MangoHud, gamescope session, a `nexus gaming doctor`;
  a default hardening tier + `nexus security audit` (DONE in 0.1.75) as the honest core
  of "Nexus antivirus" (not a ClamAV wrapper); `nexus specs` modelled on
  Mint 22.3's System Information (USB, GPU, PCI, BIOS pages).
- **Later:** a declarative manifest with generations and `nexus diff`;
  `nexus server` family (Caddy + Quadlet catalogue + LinuxGSM + restic);
  a WireGuard VPS edge (`nexus server expose`) shared with the VPN add-on
  for hosting without exposing the home IP; Kali box with its own
  home folder (now it shares $HOME); "Protect" hardening tier; DNS over
  TLS; Aeon-style install ladder (Flatpak -> box -> layering);
  Warpinator for Nexus share (GPL-3.0, works with Mint and Android);
  Zorin-style .exe helper.
- **Skip:** systemd-sysext add-ons (unsupported on bootc); rebuilding
  Fedora for x86-64-v3; gamemode/ananicy as headline features;
  real-time ClamAV; Paranoid hardening on by default; Umbrel, Cosmos,
  ZimaOS (licences).
- **Checked by the maintainer:** Fedora does not ship the sched_ext schedulers
  (build from source); uupd is Apache-2.0, yafti's licence still
  unconfirmed; Stripe takes 2.9% + $0.30 per card payment, so a $1
  unlock keeps about $0.67 -- a pay-what-you-want $1-3 works better.

---

## 5. Suggested order

1. Server tests on the Asus, then the make-room VM test
2. `nexus specs`
3. `nexus vpn check`
4. Video: "not vibe-coded"
5. Development + Kali container
6. Nexus Guard (CLI first)
7. Showcase edition
8. Preview 4 release
9. Then: Nexus share, Media, AI Expert mode, NVIDIA, multi-user
