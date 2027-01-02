# Nexus-CORE: how to work in this repository

Nexus-CORE is a Fedora 45 bootc distribution with a C++20 `nexus` CLI and a
Qt6 Shop. Its public brand is DAVIDOSDAS; keep the maintainer's real identity
and email out of anything public.

The maintainer does not write code. Explain what you changed and why in plain
words, and give commands ready to paste.

## Rules that do not bend

- **Never push, tag, release or publish.** Commit locally only when asked; the
  maintainer pushes. Never force-push or rewrite history.
- **Never run destructive tests against this machine or its disks.** No
  `dd`, partitioning, formatting, `rm -rf` outside the build tree, or
  `sudo` that changes the system. This machine is Pop!_OS, not Nexus.
- **Never fake a test result.** Report each test as one of: Passed, Failed,
  Not run, Blocked by environment, Needs real hardware. "Should work" is
  not a result.
- **Nothing changes a system without `--apply`.** Every new command reads
  first, shows what it would do, and changes nothing until `--apply`. No
  forced-on features, no trackers, no telemetry.
- **Tests that need root** run only in a throwaway container, never on this
  machine, with `NEXUS_TEST_ALLOW_ROOT=1`.

## Building and testing

```bash
cmake -S . -B build && cmake --build build -j"$(nproc)" && (cd build && ctest --output-on-failure)
python3 tools/check-shell-quoting.py
```

Every change keeps `ctest` at 100%. A new behaviour gets a test, named after
what it guarantees. A test that cannot run here (rpm-ostree, flatpak, podman,
a hardware clock) says so, and the change is marked **Test needed** for the
Nexus test laptop.

## Where things are recorded

- `docs/HISTORY.md`: one entry per change, at the top of "Changes" (newest
  first): what changed, why, what was verified and what was not. Search it
  when you need it; never read it whole. Old entries are not edited.
- `HANDOFF.md`: only what is true now, at most 200 lines. Correct it in the
  same commit as the change: the version, "Still open", "Tested on real
  hardware". The test `HandoffIsCurrentAndShort` checks version and length.
- `docs/SECURITY-LEDGER.md`: every security finding, its status (Open,
  Closed in code, Closed, Test needed, Accepted) and its evidence. Close an
  item only with a test or a check on real hardware.
- The version is in `CMakeLists.txt` (`VERSION 0.2.x`). Bump the last number
  for each change set.

## How the code is written

- Run programs with `runProgram(argv, ...)` (an argv list, no shell). Any
  text from outside (package names, app ids, paths) is checked with
  `isPackageName`, `isFlatpakId` or a similar check before it reaches a
  command line.
- Keep pure logic (parsing, comparing, judging) in `system/` with unit tests;
  keep the CLI in `cli/src/` thin.
- Comments say why, with the version and the incident that led to it
  (e.g. `// 0.2.7, outside audit S-1: ...`).
- Write user-facing text plainly: what Nexus will do, what it will not, and
  the exact command to do it.
- Do not rewrite working code or change established architecture without a
  stated reason.

## Commits

End every commit message with:

```
Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
```

(Use the model actually doing the work.)
