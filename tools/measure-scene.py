#!/usr/bin/env python3
"""Measure what running programs cost: processor, graphics chip, power.

    tools/measure-scene.py --seconds 60 plasmashell kwin_wayland
    tools/measure-scene.py --seconds 15 --pid 1234 cosmic-comp

For the live wallpaper (0.2.38, docs/SHOWCASE.md, "Measuring the
wallpaper"). Reads only, and needs no password. Prints one line of JSON:

  cpu_percent   of ONE core, for each program
  gpu_percent   of the time the chip's drawing part was busy for each
                program (the kernel's own count, /proc/PID/fdinfo)
  gpu_mhz       the chip's average speed: 10% busy at a low speed is
                less work than 10% at a high one
  package_watts the whole processor's power, or null when the counter
                cannot be read (it belongs to root)

null means "could not be read", never zero.
"""

import argparse
import glob
import json
import os
import time

ENERGY = "/sys/class/powercap/intel-rapl:0/energy_uj"
ENERGY_WRAPS_AT = "/sys/class/powercap/intel-rapl:0/max_energy_range_uj"


def read(path):
    try:
        with open(path) as file:
            return file.read()
    except OSError:
        return None


def find(names):
    pids = {}
    for path in glob.glob("/proc/[0-9]*/comm"):
        name = (read(path) or "").strip()
        # The kernel keeps the first 15 letters of a name.
        for wanted in names:
            if name == wanted[:15]:
                pids[int(path.split("/")[2])] = wanted
    return pids


def cpu_seconds(pid):
    stat = read(f"/proc/{pid}/stat")
    if stat is None:
        return None
    fields = stat.rsplit(")", 1)[1].split()
    return (int(fields[11]) + int(fields[12])) / os.sysconf("SC_CLK_TCK")


def gpu_seconds(pid):
    """Busy time of the drawing part; one entry for each open client."""
    clients = {}
    try:
        numbers = os.listdir(f"/proc/{pid}/fdinfo")
    except OSError:
        return None
    for number in numbers:
        text = read(f"/proc/{pid}/fdinfo/{number}") or ""
        if "drm-engine-render:" not in text:
            continue
        fields = dict(line.split(":", 1) for line in text.splitlines()
                      if ":" in line)
        busy = fields["drm-engine-render"].split()
        if len(busy) == 2 and busy[1] == "ns":
            clients[fields.get("drm-client-id", number).strip()] = \
                int(busy[0]) / 1e9
    return sum(clients.values()) if clients else None


def energy():
    text = read(ENERGY)
    return int(text) if text else None


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--seconds", type=float, default=60)
    parser.add_argument("--pid", type=int, action="append", default=[])
    parser.add_argument("name", nargs="*")
    options = parser.parse_args()

    programs = find(options.name)
    programs.update({pid: str(pid) for pid in options.pid})
    missing = set(options.name) - set(programs.values())
    if missing or not programs:
        parser.error("not running: " + ", ".join(sorted(missing) or ["?"]))

    speeds = glob.glob("/sys/class/drm/card*/gt_act_freq_mhz")
    before = {pid: (cpu_seconds(pid), gpu_seconds(pid)) for pid in programs}
    energy_before = energy()
    start = time.monotonic()
    speed = []
    while time.monotonic() - start < options.seconds:
        time.sleep(min(0.25, options.seconds))
        speed += [int(text) for text in map(read, speeds) if text]
    passed = time.monotonic() - start
    energy_after = energy()

    def share(old, new):
        if old is None or new is None:
            return None
        return round((new - old) / passed * 100, 2)

    result = {"seconds": round(passed, 1), "cpu_percent": {},
              "gpu_percent": {}}
    for pid, name in sorted(programs.items()):
        label = name if list(programs.values()).count(name) == 1 \
            else f"{name}:{pid}"
        result["cpu_percent"][label] = share(before[pid][0], cpu_seconds(pid))
        result["gpu_percent"][label] = share(before[pid][1], gpu_seconds(pid))
    result["gpu_mhz"] = round(sum(speed) / len(speed)) if speed else None
    watts = None
    if energy_before is not None and energy_after is not None:
        used = energy_after - energy_before
        if used < 0:
            used += int(read(ENERGY_WRAPS_AT) or 0)
        watts = round(used / 1e6 / passed, 2)
    result["package_watts"] = watts
    print(json.dumps(result))


if __name__ == "__main__":
    main()
