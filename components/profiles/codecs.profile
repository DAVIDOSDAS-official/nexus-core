Profile: codecs
Description: Video and music formats Fedora cannot include (H.264, H.265, AAC and more), downloaded from RPM Fusion by this machine
# 0.2.20 (David, 27 Nov). Downloaded on the machine, never put in the
# image: RPM Fusion's builds are meant to be fetched by the user's own
# machine, not redistributed inside someone else's image (see the
# Containerfile's "Only Fedora's own packages go into the image").
#
# Only packages that ADD to the image. Two were left out on purpose,
# both reproduced in a container build of the KDE image (27 Nov):
#   - ffmpeg (RPM Fusion's full build): `rpm-ostree install ffmpeg`
#     fails, "conflicting requests" -- it replaces six of the image's
#     own libraries (libavcodec-free ...), which layering cannot do.
#     libavcodec-freeworld adds the same codecs beside them instead.
#   - mozilla-openh264 / openh264 (Cisco): `rpm-ostree install
#     mozilla-openh264` fails, "package noopenh264 from @System
#     conflicts with openh264". H.264 playback is covered by
#     libavcodec-freeworld; openh264 only adds H.264 for video calls
#     in Firefox.
# Both do work through `rpm-ostree override remove ... --install ...`
# (tested in a container build, 27 Nov); that path is for after
# Preview 4, with a way to see and reset the override (HANDOFF.md, Next).
# The hardware decoder follows the graphics card.
Requires: video-codecs,
 gstreamer-codecs-bad,
 gstreamer-codecs-ugly,
 gstreamer-codecs-libav,
 hardware-video-decode
# libavcodec-freeworld by name: RPM Fusion's ffmpeg-libs also provides
# "libavcodec-freeworld", and it is the one that conflicts with the
# image (checked with dnf repoquery, 27 Nov).
Prefers: video-codecs=libavcodec-freeworld
Prefers-When: gpu-vendor-intel -> intel-media-driver,
 gpu-vendor-amd -> mesa-va-drivers-freeworld,
 gpu-vendor-nvidia -> mesa-va-drivers-freeworld
