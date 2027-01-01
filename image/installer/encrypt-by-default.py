#!/usr/bin/env python3
"""Tick "Encrypt my data" by default in Anaconda's storage screen.

    encrypt-by-default.py <storage.glade from the ISO> <patched copy>

0.2.28, Preview 5 installer plan item 1 (docs/HISTORY.md, "Preview 5 (the maintainer,
3 Dec)"): when the kickstart leaves the disk choice to Installation
Destination (several disks, too little room, MBR, no UEFI), "Encrypt
my data" started unticked. No anaconda.conf option sets it, and
`autopart --encrypted` would plan the disks itself, so the screen
would no longer ask. The box's starting state is the `active` property
of the one `encryptionCheckbox` object in storage.glade, which has
none (off). Anaconda 45.30 ships the file as
/usr/share/anaconda/ui/spokes/storage.glade and reads UI files from
/usr/share/anaconda/ui/ first (UIObject._findUIFile), so the patched
copy goes into the ISO's product.img at that path, laid over the
installer at boot. Re-checked against 45.30 on 6 Dec 2026: one
checkbox, no `active` property, byte for byte the object 44.30 had.

The file is taken from the ISO being built, never kept in the
repository, so it follows Fedora's Anaconda. Only one line is added;
the rest of the file stays byte for byte as Fedora wrote it. Anything
unexpected stops the build rather than guessing: the checkbox missing
or there twice, already given an `active` property, or a file that
does not parse before or after.
"""

import re
import sys
import xml.etree.ElementTree as ET

CHECKBOX = "encryptionCheckbox"
OPENING = re.compile(
    r'^([ \t]*)<object class="GtkCheckButton" id="' + CHECKBOX + r'">[ \t]*\r?\n',
    re.MULTILINE,
)


def fail(message):
    print(f"encrypt-by-default: {message}", file=sys.stderr)
    sys.exit(1)


def checkbox_objects(root):
    return [o for o in root.iter("object") if o.get("id") == CHECKBOX]


def own_property(obj, name):
    """The checkbox's own property, not one of its children's."""
    for prop in obj.findall("property"):
        if prop.get("name") == name:
            return prop
    return None


def patch(text):
    try:
        root = ET.fromstring(text)
    except ET.ParseError as error:
        fail(f"not a readable glade file ({error}); nothing patched")

    found = checkbox_objects(root)
    if len(found) != 1:
        fail(f"expected exactly one {CHECKBOX}, found {len(found)}; "
             "Anaconda changed its storage screen, check the patch by hand")
    if own_property(found[0], "active") is not None:
        fail(f"{CHECKBOX} already has an 'active' property; "
             "Anaconda changed its default, check the patch by hand")

    openings = OPENING.findall(text)
    if len(openings) != 1:
        fail(f"the {CHECKBOX} line is not in the form expected "
             f"(found {len(openings)}); nothing patched")

    # Indented one step deeper than the object, like its other
    # properties (Glade writes two spaces per level).
    def add_active(match):
        indent = match.group(1)
        return (match.group(0)
                + indent + '  <property name="active">True</property>\n')

    patched = OPENING.sub(add_active, text, count=1)

    try:
        after = checkbox_objects(ET.fromstring(patched))
    except ET.ParseError as error:
        fail(f"the patched file does not parse ({error})")
    active = own_property(after[0], "active") if len(after) == 1 else None
    if active is None or active.text != "True":
        fail(f"the patched {CHECKBOX} is not active; nothing written")
    return patched


def main():
    if len(sys.argv) != 3:
        print(__doc__.split("\n\n")[1], file=sys.stderr)
        sys.exit(2)
    source, target = sys.argv[1], sys.argv[2]
    try:
        with open(source, encoding="utf-8", newline="") as handle:
            text = handle.read()
    except OSError as error:
        fail(f"cannot read {source}: {error}")
    patched = patch(text)
    with open(target, "w", encoding="utf-8", newline="") as handle:
        handle.write(patched)
    print(f"Encrypt my data: ticked by default ({target})")


if __name__ == "__main__":
    main()
