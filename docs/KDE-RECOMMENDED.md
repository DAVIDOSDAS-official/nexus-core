# What KDE recommends and Nexus-CORE does not ship

Fedora's KDE packages name other packages they *recommend*. A normal
Fedora installs those too; Nexus-CORE's image does not (it keeps the image
small), so a missing one shows up only as something that quietly does not
work. Power profiles were the fourth such gap; the battery (upower) and the
window buttons of GTK programs were two of the others.

This is the whole list for the KDE edition, checked on 30 December 2026
against Fedora 45 (Plasma 6.8.4): every package that one of our KDE
packages recommends and the image does not have. The size is the package
itself; "with" is everything new it would bring. Sizes are installed size.

## Added in 0.2.43, because something visible did not work

| Package | Without it | Size |
|---|---|---|
| tuned-ppd | "Power profiles: not available" (until 0.2.45 also with it: a wrong SELinux label stopped it) | 3 MiB with tuned |
| bluez, bluedevil | no Bluetooth at all: no service, no settings page | 8 MiB |
| kf6-sonnet-hunspell | spell checking finds no dictionary | 65 KiB |
| qt6-qtimageformats | WebP and TIFF pictures do not open | 0.4 MiB, 0.7 with |
| ffmpegthumbs | no previews of videos in the file manager | 120 KiB |
| libcanberra-backend-pulse | notification and volume sounds are silent | 35 KiB |
| libsane-hpaio | HP scanners are not found | 185 KiB |
| unar | Ark cannot open RAR files | 4.7 MiB, 14 with |

Together: 23 packages, 26 MiB. `bluedevil` is the one name here that KDE
does not recommend itself: `bluez` is, and without bluedevil it would have
no settings page.

## Left out, worth a decision

Nothing is broken without these, but some people will miss them.

| Package | Without it | Size |
|---|---|---|
| kate-plugins | Kate edits text, but has no search in files, project list or terminal | 14 MiB |
| firefox-langpacks | Firefox is in English only | 48 MiB |
| qt6-qttranslations | a few buttons in Qt's own dialogs stay English | 16 MiB |
| ibus | no typing in Chinese, Japanese or Korean | 147 MiB |
| orca | no screen reader for blind people | 26 MiB, 93 with |
| speech-dispatcher, -utils | programs cannot read text aloud | 28 MiB, 52 with |
| mesa-vulkan-drivers | no Vulkan; the gaming add-on installs it | 174 MiB |
| samba-client | printers shared by Windows are not listed | 2.5 MiB |
| ipp-usb | some USB printers and scanners without their own driver are not found | 7 MiB |
| switcheroo-control | no "run on the dedicated graphics card" on laptops with two | 138 KiB |
| usbmuxd | an iPhone does not show up in the file manager | 153 KiB |
| pipewire-plugin-libcamera | the webcam of some very new laptops is not seen | 147 KiB, 4 MiB with |
| dolphin-plugins | no Git status and no "mount ISO" in the file manager | 3.2 MiB |
| libheif-ffmpeg | iPhone photos (HEIC) do not open; it may also need the codecs add-on (not tried) | 32 KiB |
| udev-hid-bpf-stable | extra buttons of some drawing tablets do nothing | 367 KiB, 3 MiB with |
| kde-inotify-survey | no warning when too many files are being watched | 573 KiB |

## Left out, skip

| Package | Without it | Size |
|---|---|---|
| PackageKit, PackageKit-glib | nothing: Nexus installs programs its own way | 4.2 MiB |
| plasma-welcome | nothing: Nexus has its own first start | 4.1 MiB |
| localsearch, tinysparql | GNOME's file search; KDE has its own | 6 MiB, 24 with |
| audiocd-kio | copying music from audio CDs in the file manager | 1.8 MiB |
| yt-dlp | YouTube links in the video player | 21 MiB, 31 with |
| ffmpeg-free | the ffmpeg command; Firefox plays video without it | 2.6 MiB |
| libreoffice-help-en | help without internet; it opens online instead | 51 MiB |
| langpacks-en | nothing visible | 2 MiB |
| intel-mediasdk, intel-vpl-gpu-rt | faster video *encoding* on Intel graphics | 36 MiB |
| cups-browsed | printers announced by an old print server; also had serious security holes in 2024 | 404 KiB |
| cups-filters-driverless | a helper command for driverless printing | 45 KiB, 4 MiB with |
| avahi-tools | commands to list devices on the network | 94 KiB |
| braille-printer-app | braille printers | 191 KiB, 24 MiB with |
| sane-backends-drivers-cameras | very old digital cameras as scanners | 486 KiB, 7 MiB with |
| catdoc | searching inside old .doc files | 628 KiB |
| exiv2 | a command for photo details; Gwenview shows them without it | 12 MiB |
| media-player-info | recognising old MP3 players | 181 KiB |
| phonon-qt6-backend-vlc | another sound backend | 375 KiB, 53 MiB with |
| libcanberra-backend-alsa, -gstreamer | other ways to play the same sounds | 46 KiB |
| libcanberra-gtk3 | click sounds in GTK programs | 74 KiB |
| fatresize, hfsplus-tools, hfsutils, jfsutils, ocfs2-tools | resizing FAT, and old Mac or server disks in the partition manager | 4 MiB, 10 with |
| ipset, libcap-ng-python3 | commands other programs may use | 0.4 MiB |
| lsb_release, xdriinfo, xrandr, cpp | small commands for scripts | 43 MiB, nearly all cpp |
| kf6-kidletime-x11, xsettingsd, xwaylandvideobridge | parts for the old X11 desktop or old X11 programs | 0.4 MiB |
| openssh-askpass | no window for an SSH key's password; the terminal asks instead | 20 KiB |

Recommended only by packages of the base system, not by KDE, and so not
judged here: grubby, libproxy-duktape, python3-boto3, qemu-user-static,
systemd-networkd.

## How it was checked

The recommendations of every package the KDE edition adds to the base were
compared with what is installed, in a container of the KDE image (three
weeks old). For the added ones the missing part was looked up in the image
first, and again after installing. Ark was given a real RAR file: it opened
with unar and not without. "Without it" in the other two tables comes from
what each package contains and what recommends it, not from a test of each.
