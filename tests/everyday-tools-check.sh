#!/usr/bin/env bash
#
# The everyday tools and defaults found missing on the Acer stay in
# the image (0.2.15, 25 Nov 2026).
#
#     tests/everyday-tools-check.sh <source tree>
#     tests/everyday-tools-check.sh --self-test <source tree>
#
# What it pins down:
#   - rsync and parted are installed by the Containerfile and checked
#     with rpm -q (a copy failed with "rsync: command not found";
#     `sudo parted` was "command not found");
#   - /etc/profile.d/nexus-prompt.sh and /etc/xdg/spectaclerc are
#     copied into the image;
#   - Spectacle's defaults: the chooser first (0.2.24), saved, copied, to
#     ~/Pictures/Screenshots;
#   - the KDE edition asks for a disk manager, resolved on Fedora to
#     KDE Partition Manager, and the generated KDE list has it;
#   - the KDE edition for beginners (0.2.19): LibreOffice, Haruna,
#     Elisa, KCalc, printing, scanning, Kamoso, KDE Connect, Plasma
#     System Monitor and the fonts, each required by kde.profile and in
#     the generated list; the edition's list rpm -q'd once installed;
#     KDE Connect's ports never opened, and the build refusing an image
#     where they are;
#   - Amazon's cloud SDK and qemu-user-static removed and checked gone
#     (0.2.21), and refused if they come back;
#   - GTK apps get minimize, maximize and close (0.2.25, the Acer:
#     Firefox had only close): kde-gtk-config in the KDE edition, and
#     the button layout default copied, compiled and read back;
#   - KDE can read the battery (0.2.37): upower in the KDE edition;
#   - KDE's yearly request for a donation is off by default (0.2.40), in
#     kded5rc, the file kded6 really reads; not locked, so a person can
#     turn it on; and the build stops if kded6 changes its file;
#   - the parts KDE only recommends that fix a visible fault (0.2.43), and
#     Power & Battery in the default panel.
#
# --self-test takes each of those out of a copy of the tree and
# requires this check to notice.
set -u

check() {
    local root="$1" problems=0
    local cf="${root}/image/Containerfile"

    # Each instruction on one line, comments out.
    local text
    text="$(sed -e 's/[[:space:]]#.*$//' -e '/^[[:space:]]*#/d' "${cf}" |
        awk '/\\[[:space:]]*$/ { sub(/\\[[:space:]]*$/, " "); line = line $0; next }
             { print line $0; line = "" }')"

    for name in rsync parted; do
        printf '%s\n' "${text}" | grep -E "^RUN .*dnf install .*[[:space:]]${name}[[:space:]].*rpm -q[^&]*[[:space:]]${name}([[:space:]]|$)" > /dev/null ||
            { echo "MISSING: ${name} is not installed and checked with rpm -q"; problems=$((problems + 1)); }
    done

    printf '%s\n' "${text}" | grep -qx 'COPY image/prompt/nexus-prompt.sh /etc/profile.d/nexus-prompt.sh' ||
        { echo "MISSING: the prompt is not copied to /etc/profile.d"; problems=$((problems + 1)); }
    printf '%s\n' "${text}" | grep -qx 'COPY image/spectacle/spectaclerc /etc/xdg/spectaclerc' ||
        { echo "MISSING: Spectacle's defaults are not copied to /etc/xdg"; problems=$((problems + 1)); }

    local rc="${root}/image/spectacle/spectaclerc"
    for line in 'launchAction=TakeRectangularScreenshot' 'autoSaveImage=true' \
                'clipboardGroup=PostScreenshotCopyImage' \
                'imageSaveLocation[$e]=file://$HOME/Pictures/Screenshots'; do
        grep -qxF "${line}" "${rc}" 2>/dev/null ||
            { echo "MISSING: spectaclerc lacks ${line}"; problems=$((problems + 1)); }
    done

    local kde="${root}/components/profiles/kde.profile"
    sed -n '/^Requires:/,/^[A-Z#]/p' "${kde}" | grep -qE '(^|[ ,])disk-manager,?$' ||
        { echo "MISSING: the KDE profile does not require disk-manager"; problems=$((problems + 1)); }
    grep -qE '^ disk-manager=kde-partitionmanager,?$' "${kde}" ||
        { echo "MISSING: the KDE profile does not prefer kde-partitionmanager"; problems=$((problems + 1)); }
    grep -A1 -x 'Capability: disk-manager' "${root}/components/aliases/rpm.aliases" |
        grep -q '^Resolves-To: kde-partitionmanager' ||
        { echo "MISSING: on Fedora disk-manager does not resolve to kde-partitionmanager first"; problems=$((problems + 1)); }
    grep -qE '^kde-partitionmanager[[:space:]]+# disk-manager$' "${root}/image/generated/kde.rpm.list" ||
        { echo "MISSING: the generated KDE list has no kde-partitionmanager"; problems=$((problems + 1)); }

    # 0.2.19: the KDE edition for beginners. Each package in the
    # generated list under its capability, the capability required by
    # kde.profile, and the edition's list checked with rpm -q after it
    # is installed.
    local pair capability package
    for pair in word-processor=libreoffice-writer spreadsheet=libreoffice-calc \
                presentation=libreoffice-impress video-player=haruna \
                music-player=elisa-player calculator=kcalc print-system=cups \
                printer-settings=plasma-print-manager driverless-printing=cups-filters \
                printer-drivers=gutenprint-cups printer-drivers-hp=hplip \
                scanner-app=skanlite scanner-drivers=sane-backends-drivers-scanners \
                webcam-app=kamoso phone-link=kde-connect system-monitor=plasma-systemmonitor \
                font-metric-sans=liberation-sans-fonts font-metric-serif=liberation-serif-fonts \
                font-metric-mono=liberation-mono-fonts font-metric-calibri=google-carlito-fonts \
                font-serif=google-noto-serif-fonts; do
        capability="${pair%%=*}"; package="${pair#*=}"
        sed -n '/^Requires:/,/^[A-Z#]/p' "${kde}" | grep -qE "(^|[ ,])${capability},?\$" ||
            { echo "MISSING: the KDE profile does not require ${capability}"; problems=$((problems + 1)); }
        grep -qE "^${package}[[:space:]]+# ${capability}\$" "${root}/image/generated/kde.rpm.list" ||
            { echo "MISSING: the generated KDE list has no ${package} (${capability})"; problems=$((problems + 1)); }
    done
    printf '%s\n' "${text}" | grep -E '^RUN .*list="/usr/share/nexus/lists/\$\{NEXUS_PROFILE\}\.rpm\.list".*dnf install .*\$packages; .*rpm -q \$packages' > /dev/null ||
        { echo "MISSING: the edition's list is not checked with rpm -q after it is installed"; problems=$((problems + 1)); }

    # 0.2.21 (David): Amazon's cloud SDK and qemu-user-static removed
    # from both editions, checked gone, and refused if they come back.
    printf '%s\n' "${text}" | grep -E '^RUN .*dnf remove -y python3-botocore python3-boto3 python3-s3transfer \$\{qemu\}.*Still installed after removal' > /dev/null ||
        { echo "MISSING: python3-botocore, boto3, s3transfer and qemu-user-static are not removed and checked"; problems=$((problems + 1)); }
    printf '%s\n' "${text}" | grep -E "^RUN .*qemu-user-static\)'; then .*Came back after the os stage removed them" > /dev/null ||
        { echo "MISSING: the desktop stage does not refuse botocore or qemu-user-static coming back"; problems=$((problems + 1)); }

    # 0.2.23: every add-on the setup reminder names is offered by both
    # editions (minimal leaves out gaming, on purpose). 0.2.20 named
    # codecs there and the image did not have it.
    local offeredKde offeredMinimal addon
    offeredMinimal="$(printf '%s\n' "${text}" | sed -n 's/.*minimal) offered="\([^"]*\)".*/\1/p')"
    offeredKde="$(printf '%s\n' "${text}" | sed -n 's/.* \*) *offered="\([^"]*\)".*/\1/p')"
    for addon in $(sed -n 's/.*Add-ons (\([^)]*\)) were not chosen.*/\1/p' "${root}/image/first-boot/nexus-setup-reminder" |
                   tr 'A-Z,' 'a-z ' ); do
        [[ " ${offeredKde} " == *" ${addon} "* ]] ||
            { echo "MISSING: the KDE edition does not offer ${addon}, which the reminder names"; problems=$((problems + 1)); }
        [ "${addon}" = gaming ] && continue
        [[ " ${offeredMinimal} " == *" ${addon} "* ]] ||
            { echo "MISSING: the minimal edition does not offer ${addon}, which the reminder names"; problems=$((problems + 1)); }
    done
    printf '%s\n' "${text}" | grep -qE '^COPY .*components/profiles/codecs\.profile .*/usr/share/nexus/profile-pool/' ||
        { echo "MISSING: codecs.profile is not copied into the image"; problems=$((problems + 1)); }

    # KDE Connect's ports stay closed (0.2.19, David): nothing in the
    # Containerfile adds the kdeconnect service, and the build refuses
    # an image where it is open.
    if printf '%s\n' "${text}" | grep -q -- '--add-service=kdeconnect'; then
        echo "OPENED: the Containerfile opens KDE Connect's ports"; problems=$((problems + 1))
    fi
    printf '%s\n' "${text}" | grep -E '^RUN .*--query-service=kdeconnect.*exit 1' > /dev/null ||
        { echo "MISSING: the build does not refuse an image with KDE Connect's ports open"; problems=$((problems + 1)); }

    # 0.2.37: powerdevil was in the image without upower, the service
    # KDE reads the battery through.
    sed -n '/^Requires:/,/^[A-Z#]/p' "${kde}" | grep -qE '(^|[ ,])battery-status,?$' ||
        { echo "MISSING: the KDE profile does not require battery-status"; problems=$((problems + 1)); }
    grep -A1 -x 'Capability: battery-status' "${root}/components/aliases/rpm.aliases" |
        grep -q '^Resolves-To: upower' ||
        { echo "MISSING: on Fedora battery-status does not resolve to upower"; problems=$((problems + 1)); }
    grep -qE '^upower[[:space:]]+# battery-status$' "${root}/image/generated/kde.rpm.list" ||
        { echo "MISSING: the generated KDE list has no upower"; problems=$((problems + 1)); }

    # 0.2.43: parts KDE packages only recommend, so nothing brings them in.
    local pair capability package
    for pair in power-profiles=tuned-ppd bluetooth-settings=bluedevil \
                spell-checking=kf6-sonnet-hunspell image-formats=qt6-qtimageformats \
                video-thumbnails=ffmpegthumbs system-sounds=libcanberra-backend-pulse \
                scanner-drivers-hp=libsane-hpaio rar-archives=unar; do
        capability="${pair%%=*}"; package="${pair#*=}"
        sed -n '/^Requires:/,/^[A-Z#]/p' "${kde}" | grep -qE "(^|[ ,])${capability},?$" ||
            { echo "MISSING: the KDE profile does not require ${capability}"; problems=$((problems + 1)); }
        grep -A1 -x "Capability: ${capability}" "${root}/components/aliases/rpm.aliases" |
            grep -qx "Resolves-To: ${package}" ||
            { echo "MISSING: on Fedora ${capability} does not resolve to ${package}"; problems=$((problems + 1)); }
        grep -qE "^${package}[[:space:]]+# ${capability}$" "${root}/image/generated/kde.rpm.list" ||
            { echo "MISSING: the generated KDE list has no ${package}"; problems=$((problems + 1)); }
    done
    # 0.2.45: tuned-ppd could not write its log on an updated machine.
    printf '%s\n' "${text}" | grep -qF "'d /var/log/tuned 0755 root root -\nZ /var/log/tuned - - - -\n'" ||
        { echo "MISSING: the image does not label tuned's log folder at boot"; problems=$((problems + 1)); }
    # 0.2.45, weekly build 141: the same for Bluetooth's and upower's folders.
    # 0700 is the package's own mode: the pairing keys are in there.
    local folder mode
    for pair in bluez=bluetooth=0700 upower=upower=0755; do
        IFS='=' read -r package folder mode <<< "${pair}"
        printf '%s\n' "${text}" | tr -s ' ' | grep -qxF "RUN if rpm -q --quiet ${package}; then printf 'd /var/lib/${folder} ${mode} root root -\nZ /var/lib/${folder} - - - -\n' > /usr/lib/tmpfiles.d/nexus-${folder}.conf; fi" ||
            { echo "MISSING: the image does not make and label /var/lib/${folder} (${mode}, root) at boot"; problems=$((problems + 1)); }
    done
    grep -qxF '        run: bash image/check-var-labels.sh "localhost/nexus-os:${PROFILE}"' \
        "${root}/.github/workflows/weekly-image.yml" ||
        { echo "MISSING: the weekly build does not check the labels in /var"; problems=$((problems + 1)); }
    printf '%s\n' "${text}" | grep -qx 'COPY image/plasma/battery-in-panel.sh /usr/libexec/nexus/battery-in-panel' &&
        printf '%s\n' "${text}" | grep -qE '^RUN panel=/usr/share/plasma/layout-templates/org\.kde\.plasma\.desktop\.defaultPanel/contents/layout\.js;.*bash /usr/libexec/nexus/battery-in-panel "\$\{panel\}"' ||
        { echo "MISSING: the build does not put Power & Battery in the default panel"; problems=$((problems + 1)); }

    # 0.2.25, the Acer: Firefox showed only a close button.
    sed -n '/^Requires:/,/^[A-Z#]/p' "${kde}" | grep -qE '(^|[ ,])gtk-app-settings,?$' ||
        { echo "MISSING: the KDE profile does not require gtk-app-settings"; problems=$((problems + 1)); }
    grep -A1 -x 'Capability: gtk-app-settings' "${root}/components/aliases/rpm.aliases" |
        grep -q '^Resolves-To: kde-gtk-config' ||
        { echo "MISSING: on Fedora gtk-app-settings does not resolve to kde-gtk-config"; problems=$((problems + 1)); }
    grep -qE '^kde-gtk-config[[:space:]]+# gtk-app-settings$' "${root}/image/generated/kde.rpm.list" ||
        { echo "MISSING: the generated KDE list has no kde-gtk-config"; problems=$((problems + 1)); }
    grep -qx "button-layout=':minimize,maximize,close'" "${root}/image/gtk/90_nexus-window-buttons.gschema.override" 2>/dev/null ||
        { echo "MISSING: the GTK button layout default lacks minimize and maximize"; problems=$((problems + 1)); }
    printf '%s\n' "${text}" | grep -qE '^COPY image/gtk/90_nexus-window-buttons\.gschema\.override +/usr/share/glib-2\.0/schemas/' ||
        { echo "MISSING: the GTK button layout default is not copied"; problems=$((problems + 1)); }
    printf '%s\n' "${text}" | grep -E "^RUN .*glib-compile-schemas --strict .*gsettings get org\.gnome\.desktop\.wm\.preferences button-layout.*minimize,maximize,close.*exit 1" > /dev/null ||
        { echo "MISSING: the build does not read the GTK button layout back"; problems=$((problems + 1)); }

    local services="${root}/image/background-services/kded5rc"
    [ "$(grep -vE '^(#|$)' "${services}" 2>/dev/null)" = "$(printf '[Module-donationmessage]\nautoload=false')" ] ||
        { echo "MISSING: KDE's donation notification is not simply off, and changeable, in kded5rc"; problems=$((problems + 1)); }
    printf '%s\n' "${text}" | grep -qx 'COPY image/background-services/kded5rc /etc/xdg/kded5rc' ||
        { echo "MISSING: kded5rc is not copied to /etc/xdg"; problems=$((problems + 1)); }
    printf '%s\n' "${text}" | grep -E '^RUN .*/usr/bin/kded6 .*grep -aqF kded5rc.*exit 1' > /dev/null ||
        { echo "MISSING: the build does not check that kded6 reads kded5rc"; problems=$((problems + 1)); }

    return "${problems}"
}

if [ "${1:-}" = "--self-test" ]; then
    ROOT="${2:-}"
    [ -d "${ROOT}" ] || { echo "Use: $0 --self-test <source tree>" >&2; exit 2; }
    check "${ROOT}" > /dev/null || { echo "FAILED: the real tree does not pass"; exit 1; }
    WORK="$(mktemp -d)"
    trap 'rm -rf "${WORK}"' EXIT
    failures=0
    # name | file | sed expression that breaks it | what must be said
    while IFS='|' read -r name file expr expect; do
        rm -rf "${WORK}/t"; mkdir -p "${WORK}/t/image/prompt" "${WORK}/t/image/spectacle" \
            "${WORK}/t/image/generated" "${WORK}/t/components/profiles" "${WORK}/t/components/aliases" \
            "${WORK}/t/image/first-boot" "${WORK}/t/image/gtk" \
            "${WORK}/t/image/background-services" "${WORK}/t/.github/workflows"
        for f in image/Containerfile image/spectacle/spectaclerc components/profiles/kde.profile \
                 image/first-boot/nexus-setup-reminder image/background-services/kded5rc \
                 components/aliases/rpm.aliases image/generated/kde.rpm.list \
                 .github/workflows/weekly-image.yml \
                 image/gtk/90_nexus-window-buttons.gschema.override; do
            cp "${ROOT}/${f}" "${WORK}/t/${f}"
        done
        sed -i "${expr}" "${WORK}/t/${file}"
        if ! check "${WORK}/t" | grep -q "${expect}"; then
            echo "FAILED: ${name} was not caught"
            failures=$((failures + 1))
        fi
    done <<'BREAKS'
rsync left out|image/Containerfile|s/^        rsync \\$//|rsync is not installed
parted not checked|image/Containerfile|s/rpm -q rsync parted/rpm -q rsync/|parted is not installed
prompt not copied|image/Containerfile|/nexus-prompt.sh \/etc\/profile.d/d|prompt is not copied
spectaclerc not copied|image/Containerfile|/spectaclerc \/etc\/xdg\/spectaclerc/d|Spectacle's defaults are not copied
no clipboard copy|image/spectacle/spectaclerc|s/PostScreenshotCopyImage/PostScreenshotDoNothing/|clipboardGroup
whole screen at once|image/spectacle/spectaclerc|s/TakeRectangularScreenshot/TakeFullscreenScreenshot/|launchAction=TakeRectangularScreenshot
no disk manager|components/profiles/kde.profile|s/^ disk-manager,$//|does not require disk-manager
not in the list|image/generated/kde.rpm.list|/kde-partitionmanager/d|generated KDE list
no LibreOffice Writer|image/generated/kde.rpm.list|/^libreoffice-writer /d|no libreoffice-writer
no Haruna|image/generated/kde.rpm.list|/^haruna /d|no haruna
no printing|components/profiles/kde.profile|s/^ print-system,$//|does not require print-system
no Liberation Sans|image/generated/kde.rpm.list|/^liberation-sans-fonts /d|no liberation-sans-fonts
no Noto Serif|image/generated/kde.rpm.list|/^google-noto-serif-fonts /d|no google-noto-serif-fonts
list not checked|image/Containerfile|s/rpm -q \$packages$/true/|not checked with rpm -q
KDE Connect opened|image/Containerfile|s/echo "Firewall: KDE Connect installed, its ports closed"/firewall-offline-cmd --zone=public --add-service=kdeconnect/|opens KDE Connect
no refusal|image/Containerfile|s/--query-service=kdeconnect > \/dev\/null 2>\&1; then/--query-service=other > \/dev\/null 2>\&1; then/|does not refuse
botocore kept|image/Containerfile|s/dnf remove -y python3-botocore python3-boto3 python3-s3transfer \${qemu};/true;/|are not removed and checked
comeback unguarded|image/Containerfile|s/Came back after the os stage removed them/Came back/|does not refuse botocore
codecs not offered on KDE|image/Containerfile|s/\*)       offered="base codecs /*)       offered="base /|KDE edition does not offer codecs
codecs not copied|image/Containerfile|/components\/profiles\/codecs.profile/d|codecs.profile is not copied
no GTK settings|components/profiles/kde.profile|s/^ gtk-app-settings,$//|does not require gtk-app-settings
no kde-gtk-config|image/generated/kde.rpm.list|/^kde-gtk-config /d|no kde-gtk-config
no battery|components/profiles/kde.profile|s/^ battery-status,$//|does not require battery-status
no upower|image/generated/kde.rpm.list|/^upower /d|no upower
battery resolves elsewhere|components/aliases/rpm.aliases|s/^Resolves-To: upower$/Resolves-To: acpi/|does not resolve to upower
close only|image/gtk/90_nexus-window-buttons.gschema.override|s/:minimize,maximize,close/appmenu:close/|lacks minimize and maximize
layout not copied|image/Containerfile|/^COPY image\/gtk\/90_nexus-window-buttons/d|is not copied
layout not read back|image/Containerfile|s/exit 1; }; \\$/true; }; \\/|does not read the GTK button layout back
donation on|image/background-services/kded5rc|s/autoload=false/autoload=true/|donation notification is not simply off
donation locked off|image/background-services/kded5rc|s/^autoload=/autoload[$i]=/|donation notification is not simply off
kded6rc instead|image/Containerfile|s/ \/etc\/xdg\/kded5rc$/ \/etc\/xdg\/kded6rc/|kded5rc is not copied
kded6 not checked|image/Containerfile|s/grep -aqF kded5rc/true/|does not check that kded6 reads kded5rc
no power profiles|components/profiles/kde.profile|s/^ power-profiles,$//|does not require power-profiles
no bluetooth|image/generated/kde.rpm.list|/^bluedevil /d|no bluedevil
rar resolves elsewhere|components/aliases/rpm.aliases|s/^Resolves-To: unar$/Resolves-To: unrar/|does not resolve to unar
panel step gone|image/Containerfile|s/bash \/usr\/libexec\/nexus\/battery-in-panel/true/|does not put Power
tuned not labelled|image/Containerfile|s/nZ \/var\/log\/tuned/n/|does not label tuned's log folder
bluetooth not labelled|image/Containerfile|s/nZ \/var\/lib\/bluetooth/n/|does not make and label /var/lib/bluetooth
pairing keys readable|image/Containerfile|s/bluetooth 0700/bluetooth 0755/|does not make and label /var/lib/bluetooth
bluetooth without bluez|image/Containerfile|s/rpm -q --quiet bluez/true/|does not make and label /var/lib/bluetooth
upower not labelled|image/Containerfile|s/nZ \/var\/lib\/upower/n/|does not make and label /var/lib/upower
labels not checked|.github/workflows/weekly-image.yml|/check-var-labels/d|does not check the labels in /var
BREAKS
    [ "${failures}" -eq 0 ] && echo "All 42 planted removals were caught."
    exit "${failures}"
fi

ROOT="${1:-}"
[ -d "${ROOT}" ] || { echo "Use: $0 <source tree>" >&2; exit 2; }
if check "${ROOT}"; then
    echo "rsync, parted, the prompt, Spectacle's defaults and the disk manager are in; the KDE edition's beginner set too, KDE Connect closed; GTK apps get minimize and maximize; KDE can read the battery; KDE's donation notification is off by default; the recommended parts that KDE needs are in."
    exit 0
fi
exit 1
