#!/usr/bin/env bash
#
# "Encrypt my data" is ticked by default in the installer, and the
# patch refuses anything it does not recognise.
#
#     tests/installer-encrypt-default-check.sh <source dir>
#
# 0.2.28, Preview 5 installer plan item 1: build-installer.sh takes
# storage.glade from the ISO's own installer and runs
# image/installer/encrypt-by-default.py on it. What this pins down, on
# a sample of Anaconda 45.30's file (the checkbox object as Fedora 45
# ships it, byte for byte, inside a shortened file):
#   - exactly one line is added, `active` True, on the checkbox itself,
#     indented like its other properties; every other line is kept;
#   - the result parses and the checkbox, not its label, is active;
#   - an `active` property on a child (the label) is not mistaken for
#     the checkbox's own;
#   - it stops, writing nothing, when the checkbox is missing, there
#     twice, already has `active`, or the file is not XML.
set -u
SRC="${1:-}"
SCRIPT="${SRC}/image/installer/encrypt-by-default.py"
if [ ! -f "${SCRIPT}" ]; then
    echo "Use: $0 <source dir>" >&2
    exit 2
fi

WORK="$(mktemp -d)"
trap 'rm -rf "${WORK}"' EXIT

failures=0
fail() { echo "FAILED: $1"; failures=$((failures + 1)); }
pass() { echo "ok: $1"; }

# Shortened storage.glade; the encryptionCheckbox object is Anaconda
# 45.30's (anaconda-gui-45.30-1.fc45), unchanged.
cat > "${WORK}/storage.glade" <<'EOF'
<?xml version="1.0" encoding="UTF-8"?>
<interface>
  <requires lib="gtk+" version="3.24"/>
  <object class="AnacondaSpokeWindow" id="storageWindow">
    <property name="can-focus">False</property>
    <child>
      <object class="GtkBox" id="encryptionBox">
        <property name="visible">True</property>
        <child>
                                              <object class="GtkCheckButton" id="encryptionCheckbox">
                                                <property name="visible">True</property>
                                                <property name="can-focus">True</property>
                                                <property name="receives-default">False</property>
                                                <property name="margin-top">3</property>
                                                <property name="use-underline">True</property>
                                                <property name="xalign">0</property>
                                                <property name="draw-indicator">True</property>
                                                <child>
                                                  <object class="GtkLabel" id="label13">
                                                    <property name="visible">True</property>
                                                    <property name="can-focus">False</property>
                                                    <property name="label" translatable="yes" context="GUI|Storage">_Encrypt my data.</property>
                                                    <property name="use-underline">True</property>
                                                  </object>
                                                </child>
                                              </object>
        </child>
        <child>
          <object class="GtkCheckButton" id="otherCheckbox">
            <property name="visible">True</property>
          </object>
        </child>
      </object>
    </child>
  </object>
</interface>
EOF

# Is the checkbox's own `active` True, and is nothing else active?
checkbox_state() {
    python3 - "$1" <<'PY'
import sys, xml.etree.ElementTree as ET
root = ET.parse(sys.argv[1]).getroot()
box = [o for o in root.iter("object") if o.get("id") == "encryptionCheckbox"][0]
own = [p.text for p in box.findall("property") if p.get("name") == "active"]
others = [o.get("id") for o in root.iter("object")
          if o is not box and any(p.get("name") == "active" for p in o.findall("property"))]
print("own=" + ",".join(own) + " others=" + ",".join(others))
PY
}

# 1. The sample is patched: one line more, in the right place.
if python3 "${SCRIPT}" "${WORK}/storage.glade" "${WORK}/out.glade" > /dev/null; then
    added="$(diff "${WORK}/storage.glade" "${WORK}/out.glade" | grep -c '^>')"
    removed="$(diff "${WORK}/storage.glade" "${WORK}/out.glade" | grep -c '^<')"
    line_after="$(grep -A1 'id="encryptionCheckbox"' "${WORK}/out.glade" | tail -1)"
    if [ "${added}" = 1 ] && [ "${removed}" = 0 ]; then
        pass "exactly one line added, none removed"
    else
        fail "expected 1 line added and 0 removed, got ${added} and ${removed}"
    fi
    if [ "${line_after}" = '                                                <property name="active">True</property>' ]; then
        pass "active True is the checkbox's first property, indented like the others"
    else
        fail "unexpected line after the checkbox: '${line_after}'"
    fi
    state="$(checkbox_state "${WORK}/out.glade")"
    if [ "${state}" = "own=True others=" ]; then
        pass "the checkbox is active, nothing else is"
    else
        fail "after the patch: ${state}"
    fi
else
    fail "the sample was not patched"
fi

# 2. A label inside the checkbox with `active` is not the checkbox's.
sed 's|_Encrypt my data.</property>|&\n<property name="active">False</property>|' \
    "${WORK}/storage.glade" > "${WORK}/child-active.glade"
if python3 "${SCRIPT}" "${WORK}/child-active.glade" "${WORK}/child-out.glade" > /dev/null 2>&1 \
        && [ "$(checkbox_state "${WORK}/child-out.glade")" = "own=True others=label13" ]; then
    pass "a child's active property is not taken for the checkbox's"
else
    fail "a child's active property stopped or confused the patch"
fi

# 3. Inputs it must refuse, writing nothing.
refuses() {
    local name="$1" file="$2"
    rm -f "${WORK}/refused.glade"
    if python3 "${SCRIPT}" "${file}" "${WORK}/refused.glade" > /dev/null 2>&1; then
        fail "${name}: patched anyway"
    elif [ -e "${WORK}/refused.glade" ]; then
        fail "${name}: refused but wrote a file"
    else
        pass "${name}: refused, nothing written"
    fi
}

sed 's|id="encryptionCheckbox"|id="somethingElse"|' \
    "${WORK}/storage.glade" > "${WORK}/missing.glade"
refuses "checkbox missing" "${WORK}/missing.glade"

sed 's|id="otherCheckbox"|id="encryptionCheckbox"|' \
    "${WORK}/storage.glade" > "${WORK}/twice.glade"
refuses "checkbox there twice" "${WORK}/twice.glade"

sed 's|\(id="encryptionCheckbox">\)|\1\n<property name="active">False</property>|' \
    "${WORK}/storage.glade" > "${WORK}/already.glade"
refuses "checkbox already has active" "${WORK}/already.glade"

printf '<interface><object class="GtkCheckButton" id="encryptionCheckbox">\n' \
    > "${WORK}/broken.glade"
refuses "not XML" "${WORK}/broken.glade"

refuses "no such file" "${WORK}/does-not-exist.glade"

if [ "${failures}" -ne 0 ]; then
    echo "${failures} check(s) failed."
    exit 1
fi
echo "All checks passed."
