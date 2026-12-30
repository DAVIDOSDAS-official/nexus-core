Profile: kde
Description: The KDE Plasma desktop, kept simple: one tool per job, nothing duplicated
# The desktop every Nexus-CORE image is built from. It was called
# minimalism until 26 September; that name now belongs to an add-on
# (a look, not a package set), and a machine's edition should say what
# it is: KDE.
Requires: desktop-session,
 display-manager,
 terminal-emulator,
 file-manager,
 text-editor,
 web-browser,
 document-viewer,
 image-viewer,
 archive-manager,
 system-settings,
 screenshot-tool,
 audio-server,
 network-applet,
 volume-applet,
 desktop-portal,
 disk-manager,
 word-processor,
 spreadsheet,
 presentation,
 video-player,
 music-player,
 calculator,
 print-system,
 printer-settings,
 driverless-printing,
 printer-drivers,
 printer-drivers-hp,
 scanner-app,
 scanner-drivers,
 webcam-app,
 phone-link,
 system-monitor,
 font-metric-sans,
 font-metric-serif,
 font-metric-mono,
 font-metric-calibri,
 font-serif,
 battery-status,
 gtk-app-settings,
 power-profiles,
 bluetooth-settings,
 spell-checking,
 image-formats,
 video-thumbnails,
 system-sounds,
 scanner-drivers-hp,
 rar-archives
# From power-profiles on (0.2.43, 30 Dec 2026): parts that KDE packages
# only recommend. An image installs no recommended packages, so each has
# to be asked for by name; this was the fourth time one was missing.
# Every one of these fixes something a person sees or hears: "power
# profiles not available", no Bluetooth at all, spell checking without a
# dictionary, WebP and TIFF pictures that do not open, videos without a
# preview, silent notifications, HP scanners not found, RAR files Ark
# cannot open. The ones left out are in docs/KDE-RECOMMENDED.md.
# battery-status (0.2.37, 30 Dec 2026): KDE reads the battery through
# the UPower service, and the image had powerdevil without upower. The
# minimal edition has required it since 27 September.
# gtk-app-settings (0.2.25, the Acer): Firefox and other GTK apps
# showed only a close button. Without KDE's GTK settings module they
# fall back to GNOME's layout (appmenu:close); kde-gtk-config hands
# them Plasma's buttons, theme and fonts.
# From word-processor on (0.2.19, David, 26 Nov): beginner-friendly like
# Pop!_OS or Linux Mint -- office, video and music, a calculator,
# printing and scanning, the webcam, the phone, a system monitor, and
# fonts that keep Office documents' layout. One tool per job. KDE
# Connect is installed with its firewall ports closed (see the
# Containerfile); Deja Dup and Noto CJK are in the Shop, not the image.
# disk-manager (0.2.15, the Acer, 25 Nov 2026): wiping a USB stick that
# had an ISO on it took five terminal commands (wipefs, sfdisk,
# mkfs.ext4, chown); on Pop!_OS it is two clicks in Disks. KDE's own
# tool is KDE Partition Manager.
# Coherence is a preference, and it has to be stated.
#
# Resolving each requirement on its own picks the cheapest provider
# for each, which is individually right and collectively absurd: a KDE
# session with a GNOME document viewer pulls both toolkits, and the
# profile that asked for nothing duplicated gets two of everything.
#
# On a machine that already has a desktop these are only tie-breakers,
# so a GNOME system still resolves to its own tools. When generating
# an image from nothing, they decide.
Prefers: desktop-session=plasma-desktop,
 display-manager=sddm,
 terminal-emulator=konsole,
 file-manager=dolphin,
 text-editor=kate,
 document-viewer=okular,
 image-viewer=gwenview,
 archive-manager=ark,
 system-settings=systemsettings,
 screenshot-tool=kde-spectacle,
 network-applet=plasma-nm,
 volume-applet=plasma-pa,
 desktop-portal=xdg-desktop-portal-kde,
 audio-server=pipewire,
 disk-manager=kde-partitionmanager,
 word-processor=libreoffice-writer,
 spreadsheet=libreoffice-calc,
 music-player=elisa-player
