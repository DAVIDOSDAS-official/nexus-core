# Showcase: the plan

Status: **plan, 30 December 2026, matched to the final design.** Built so
far: `upower` (branch `kde-upower`) and the live wallpaper (branch
`live-wallpaper`, 0.2.38). Neither has run on a Nexus laptop yet.

Showcase will be the main one of **six themes**. The wallpaper is
therefore an engine that reads a theme folder; Showcase is the first
folder.

Showcase is a look for the KDE edition, from the disk unlock screen to
the terminal. It is not a new edition and not a new ISO. Its files come
with the KDE image, do nothing until somebody turns Showcase on, and one
command puts the old settings back.

The design is a set of pictures, three web prototypes and the Blender
scripts behind them, kept outside the repository. A web page can do
things a desktop cannot, so every part below has a verdict:

- **Exactly:** KDE can show it as designed.
- **Nearly:** it can be built, with the named difference.
- **Not:** KDE cannot do it, or only by showing something untrue. The
  plan then says what we do instead.

A verdict says what KDE's parts allow. Until its build step is done, no
part is proven to look right.

## How the facts were checked

- **Checked** means seen on 30 December 2026 in one of three places: the
  local KDE image (`localhost/nexus-os:f45-kde`, Nexus 0.2.34, built
  9 December, Fedora 45), Fedora 45's own package lists, or a KDE
  session without a screen run in a throwaway container from that image.
- **Unchecked** means it is expected to work and nobody has seen it work.
- Nothing has been tried in the VM or on a Nexus laptop yet. The only
  measured figures are the wallpaper's, in a test window on Pop!_OS (see
  "Measuring the wallpaper"). The limits are targets.

What the image has now: Plasma and KWin 6.8.4, Qt 6.11.2, SDDM 0.21.0,
Plymouth 26.134.222, Konsole 26.08.3, kernel 7.3.8. Fedora's updates
already offer Qt 6.12.1, so the next image build will have newer parts.

## Decided (30 December 2026)

1. **The fog always moves**, and pauses on battery, behind full-screen or
   maximised windows, and with reduced motion on. Four levels:
   Ultra, Full, Balanced and Still.
2. **`upower` comes first**, as a separate bug fix on its own branch from
   `main`. It is two small packages, 502 KiB together.
3. **Login and disk unlock are turned on separately.** They belong to the
   whole computer and need the administrator password. `on` changes only
   your own desktop; one `off` still turns everything off.

**What decision 1 costs.** While the fog moves, the graphics chip redraws
the whole screen many times a second, also when nobody touches the
computer. So "near-zero when idle" holds only while the fog is paused or
on Still. The first figures are under "Measuring the wallpaper".

## Verdicts at a glance

| Part of the design | Verdict | The difference |
|---|---|---|
| Live wallpaper: fog, rain, beam, sparks, lights, blinking eye | Exactly | The same shader; Balanced and Full cost more than we wanted |
| The picture leaning and the eye looking towards the mouse | Nearly | Only while the mouse is over the desktop, not over a window |
| Dock | Nearly | Drawn for ten fixed apps; other open apps need a place |
| Spark flying from the dock to a window | Not | Left out |
| Top piece with workspaces, clock and battery | Nearly | Needs a place for network, sound and notifications |
| Window frames | Nearly | Not on apps that draw their own title bar; Firefox can be told not to |
| App ring around the eye | Nearly | Only installed apps; needs search and "all apps" |
| Gauges: CPU, GPU, Memory | Exactly | They sit under windows, not above |
| Gauge: FPS | Nearly | Only for games started from our Games window; otherwise battery |
| Music: title, artist, play and pause | Exactly | |
| Music: moving bars | Nearly | One real level, or one more package |
| Mixer: Game, Voice, Music | Nearly | Real sliders per app; the three groups are our guess |
| Shortcut keys: the look | Exactly | |
| Shortcut keys: what they do | Mixed | See the table of keys |
| Three workspaces: Desk, Play, View | Exactly | KDE's own virtual desktops |
| Games window | Nearly | Two of its four switches need more than KDE has |
| Game mode: dark scene, half-closed eye | Exactly | |
| Game mode: "background work paused" | Not | It says only what it really did |
| Windows opening, closing, minimising | Nearly | A slightly different curve |
| Rush towards the eye when changing workspace | Nearly | Wallpaper and windows are not in perfect step |
| Login screen | Nearly | Still picture first |
| Disk unlock screen | Nearly | Still picture, no buttons, no mouse |

## The commands

| Command | What it does |
|---|---|
| `nexus showcase` | Shows what is on and off. Changes nothing. |
| `nexus showcase on` | Lists what would change. Changes nothing. |
| `nexus showcase on --apply` | Turns on the desktop parts, for you only. |
| `nexus showcase on login,unlock --apply` | Also the login and unlock screens, for the whole computer. Asks for the password. |
| `nexus showcase off --apply` | Turns everything off and restores the old settings. Asks for the password only if login or unlock were on. |

It runs as you, not with `sudo`: a root process cannot safely change your
desktop's settings. Only the login and unlock step asks for root.

## How "off" restores the old settings

Before the first change, `on` saves the old state in your home folder.

- **Settings files** (colours, icons, cursor, window frames, sounds,
  Konsole): each setting Showcase changes is saved with its old value, or
  as "was not set". `off` puts back those settings and no others, so a
  keyboard layout changed in between survives.
- **Panel and wallpaper**: these share one KDE file
  (`plasma-org.kde.plasma.desktop-appletsrc`) that cannot be split
  sensibly, so the whole file is saved and restored, with `plasmashellrc`.
  Panel changes made while Showcase was on are set aside, not deleted.
- **Keys, workspaces and effects**: saved one by one, like the settings
  files. `off` leaves keys and desktops you changed yourself alone.
- **New files**: `off` removes the ones Showcase caused.

Checked in the test session:

- Changing the panel's place, its height and the wallpaper type, then
  restoring the saved files, brought all three back after KDE's panel
  program restarted. It worked with that program stopped or running
  during the restore. The plan is to stop it first, because it writes the
  same files itself.
- Applying a KDE global theme creates a new folder,
  `~/.config/kdedefaults`. Copying the old files back leaves it there, so
  `off` has to remove it.
- `kglobalshortcutsrc` (keyboard shortcuts) changed during the test
  although nothing asked for it. Showcase must not restore that file, or
  it would undo somebody's own shortcuts.
- `kwriteconfig6 --delete` exists, for settings that were not set before.

What could break: `on` run twice must not save Showcase's look as the
"old" one; a crash half way must still leave a complete saved state; a
Nexus rollback changes the system but not the home folder, so an older
image can meet a home folder that names a theme it does not have. Each of
these needs a test.

## When moving parts stop

"Paused" means the last picture stays and nothing is redrawn.

| Situation | How it is noticed | State |
|---|---|---|
| On battery | `upower`, asked directly (0.2.38; not through KDE's private battery module) | Passed with a stand-in `upower`; a real battery: test needed |
| Full-screen or maximised window on that screen and desktop | KDE's window list | Passed on one screen; two screens unchecked |
| Reduced motion | KDE's animation speed set to instant | Passed |
| Screen locked | The screen locker's own message | Passed with a stand-in locker; the real one unchecked |

"Passed" is a KDE session without a screen, in a container of the KDE
image (Plasma 6.8.4, Qt 6.11.2), by counting the pictures drawn.

If the wallpaper cannot find out one of these, it stays still. The same
rules cover every other moving part: the turning rings on the dock, the
glow on the frames, the gauges and the music level. One small thing that
turns all day keeps the graphics chip awake as well.

| Level | What moves | How it is drawn (0.2.38) |
|---|---|---|
| Ultra | Everything | 80% of the width and height, at most 2560 points wide, about 60 times a second |
| Full | Everything | The same size, about 30 times a second (0.2.39; it was 60) |
| Balanced | Everything, softer | 55%, at most 1440 points wide, 20 times a second |
| Still | Nothing | One picture, drawn again only when something changes |

The prototype drew Balanced 30 times a second. The wallpaper starts on
Balanced, the default.

**Ultra is never suggested on graphics built into the processor**, by the
settings page, `nexus showcase` or anything built later. It can be chosen,
and then the settings page says that it uses more power.

---

## The desktop

### 1. Live wallpaper

- **Verdict: exactly**, except how it follows the mouse (**nearly**).
- **Built (0.2.38):** the engine is `gui/scene/`, a small Qt library, and
  a Plasma wallpaper called "Nexus live scene" that uses it. It is one
  more choice in KDE's wallpaper settings and does nothing until picked.
  It draws a theme's picture and depth picture through the design's own
  shader: fog, rain, the turning beam, sparks, passing lights, the
  breathing glow and the blinking eye.
- **Left for later steps:** game mode, and the closer view on each
  workspace.
- **Checked:** it draws in a real Plasma session in a container. The depth
  picture is a PNG, because the image's Qt cannot read WebP.
- **Unchecked:** the full image build (its install step was tried), two
  screens, and a Nexus laptop.
- **The mouse:** in the prototype the scene leans and the eye looks
  towards the mouse. On Wayland a wallpaper is told where the mouse is
  only while it is over the bare desktop. Over a window, the slow drift
  goes on and the eye stops following.
  Until 0.2.45 it never followed in real Plasma: the icon layer covers
  the desktop and takes the hover. The engine now reads the mouse from
  the desktop's window (`gui/scene/pointer_watch.cpp`) and takes nothing
  from it. Checked in Plasma 6.8.4 in a virtual machine: the eye looks
  left and right with the mouse; selecting and dragging an icon and both
  right-click menus work. Unchecked on a laptop and on two screens.
- **Needs:** the engine; the theme's two pictures (435 KB together, in
  `image/themes/showcase/`); `upower`.
- **Could break:**
  - Too much GPU use, most of all on 4K or two screens.
  - The compiled shader must be rebuilt if Qt changes its format.
  - The pictures are 1920 by 1080, so a 4K screen looks soft.
  - On a 16:10 screen the picture is cropped, and the eye, the app ring
    and the glow must all use the same crop.
  - A plugin that cannot load leaves an empty background. Without a
    graphics chip, or if the shader fails, the plain picture shows.
  - `apply-wallpaper` at login must leave Showcase's wallpaper alone.

#### The theme folder

One folder for each theme in `/usr/share/nexus/themes/`. The file
`default` beside them holds the name of the theme used when another one is
broken; that is the only place that says "showcase". The engine never
names a theme, and a test checks that.

**A theme is data only:** `theme.json`, two pictures, and `LICENSE.txt`
for people to read. No shader, script
or QML is ever read from the folder. `theme.json` for Showcase:

```json
{
  "format": 1,
  "name": "Showcase",
  "author": "DAVIDOSDAS",
  "licence": "CC-BY-SA-4.0",
  "scene": "scene.jpg",
  "depth": "depth.png",
  "eye": { "x": 0.5983, "y": 0.4296, "radius": 0.0885 },
  "colours": {
    "glow": "#ff540d", "beam": "#ff8033", "sparks": "#ff6b1a",
    "fog": "#787d81", "fog-near-eye": "#f2752e", "rain": "#8c99a3",
    "drones": ["#ff4714", "#ebe6d1"]
  },
  "amounts": {
    "fog": 1, "rain": 1, "drones": 6, "sparks": 12,
    "beam": 1, "flicker": 1, "ripple": 1
  }
}
```

| Field | Allowed |
|---|---|
| Folder name | a-z, 0-9 and `-`, up to 32 characters |
| `format` | 1 |
| `name` | Letters, digits, spaces and `-`, up to 40 |
| `author`, `licence` | The same, and `.`. Both are required. For the licence, its short SPDX name |
| `scene`, `depth` | A plain `.jpg` or `.png` name in the same folder, up to 24 MiB. No links, no other folders |
| Scene size | 1280x720 to 7680x4320, width 1.3 to 3.6 times the height |
| Depth size | 320x180 to 7680x4320, the same shape as the scene. Black is near, white is far |
| `eye` | `x` and `y` from 0 to 1, from the top left; `radius` 0.02 to 0.25 of the height |
| Every colour | `#rrggbb`; `drones` has two |
| `fog`, `rain`, `beam`, `ripple` | 0 to 2; 0 turns it off |
| `flicker` | 0 to 1 |
| `drones` / `sparks` | Whole numbers, 0 to 12 / 0 to 24 |

Every field must be there, and an unknown one is refused, so a typing
mistake is noticed. A theme that breaks a rule, or whose picture is
damaged, is not used: the default theme shows instead and the reason is in
Plasma's log. If the default is broken too, the background is plain dark.

Interface parts, colours and sounds come later as new fields, with a new
`format` number.

### 2. Dock

- **Verdict: nearly.** The look, the glow, the growing icons, the turning
  ring and the name labels: exactly. The spark that flies from the dock
  to a window: **not**.
- **How:** a KDE panel at the bottom with one applet of our own, which
  draws `ui_dock.png` and puts the apps in its sockets. KDE's window list
  gives it which apps are open, and lets it start, raise and minimise
  them. The middle button opens the app ring.
- **The difference:** the picture has ten sockets, five on each side.
  - An open app that is not one of the ten has no place in the design.
    KDE users need to see it. Plan: the dock is drawn from pieces (end,
    socket, middle), so it can grow by a socket. The Blender script draws
    all ten at once and needs a small change for that.
  - The rings turn all the time under every open app. They follow the
    stop rules, and stand still when paused.
  - At 1080 wide it fills three quarters of a 1440 screen. Smaller
    screens need a smaller version.
- **The spark:** the dock cannot know where KDE will place a window, and
  KDE's simple effects cannot draw a spark. It would take a compiled KWin
  plugin, rebuilt for every Plasma version. Not worth it.
- **Needs:** the applet and the picture. No new package.
- **Could break:** it replaces somebody's own panel, so saving has to work
  first. The middle button sticks out above the bar, and clicks beside it
  must reach the window behind. Two screens need care.
- **Checked:** the window list has the calls named above; the panel can
  be moved and resized by script and restored.

### 3. Top piece: workspaces, clock, battery

- **Verdict: nearly.** The three workspace buttons, the clock, the date
  and the battery level: exactly.
- **The difference:** the design has no place for network, sound,
  Bluetooth, updates, the keyboard layout and notifications. Without them
  nobody can join a Wi-Fi network. Plan: KDE's own system tray goes in
  the right wing of the piece.
- It hangs 96 pixels into the screen. A maximised window would lose that
  height or be covered, so the piece slides away when a window is
  maximised and returns when the mouse touches the top edge.
- **Needs:** a second panel with one applet of our own, and `ui_hub.png`.
- **Could break:** the slanted corners are see-through but may still
  catch clicks (unchecked).

### 4. Window frames and buttons

- **Verdict: nearly.** For KDE apps the corners, the edges, the lamp and
  the three round buttons can be drawn from `ui_frame.png`.
- **How:** a frame theme for Aurorae, KDE's engine for drawn frames. The
  prototype repeats the edge pieces without cutting one in half, and Qt
  has the same way of repeating (`Round`), so the edges can match.
- **The difference:**
  - **Not** on Firefox, Steam and other apps that draw their own title
    bar. Many have no setting for it.
  - **Firefox: yes, if told to** (checked in a KDE session, with KDE's own
    frame). With its setting `browser.tabs.inTitlebar` at 0, KDE draws the
    frame and the tabs sit under it, one row lower. Showcase would have to
    write that into each Firefox profile while it is on, remember the old
    value, and put it back on `off`. Whether a running Firefox follows at
    once, and Firefox from Flatpak, are unchecked.
  - A frame cannot draw over the window's contents. The design's lower
    corners do, so the bottom edge becomes 34 pixels high instead of
    about 20.
  - The fine lines over the contents ("scan lines") are left out. They
    make text harder to read.
  - The title bar is 52 pixels high; Breeze's is much lower. On a small
    laptop screen that costs a line or two in every window.
  - The two corners need 260 pixels of width, so small dialogs get a
    plain frame.
- **First version:** Breeze's frames with Showcase colours. The drawn
  frame comes after it, as its own step.
- **Checked:** Aurorae is in the image, with no themes. One frame built
  from parts in the way we need (`plastik`) is there as an example.
- **Unchecked:** sharpness at 125% and 150%, the cost, and whether the
  newer of the two Aurorae engines in Plasma 6.8 accepts such a frame.

### 5. App ring around the eye

- **Verdict: nearly.** Two rings of round buttons flying out around the
  eye: exactly, also the turning and the delay from one to the next.
- **How:** a full-screen window opened by the dock's middle button and the
  Super key, using KDE's own list of apps.
- **The difference:**
  - The design shows 18 chosen apps. Several are not in the image, such
    as Steam, OBS Studio, Discord, Blender and Godot. The ring shows only
    what is installed, never an icon that opens nothing.
  - Computers have more than 18 apps. The ring needs an "all apps" button
    and search by typing. Neither is in the design.
  - Windows fading back behind the ring is a separate KWin effect and may
    start a moment apart.
  - The jolt in the wallpaper needs a small link between the ring and the
    wallpaper plugin (unchecked).
- **Could break:** a launcher of our own is a program to maintain, with
  keyboard and screen reader use to build. An earlier version of this
  plan advised against one for that reason; the design needs it. KDE's
  search (`Alt+Space`) stays as it is, so there is always a second way to
  open an app.
- **Checked:** KDE's launcher parts for app lists, search and a
  full-screen window are in the image. They are private to KDE and can
  change with Plasma.

### 6. Gauges

- **Verdict: CPU, GPU and Memory exactly. FPS: nearly.**
- **How:** a desktop widget reading KDE's own sensors. In the prototype
  the numbers are random; these are real.
- **FPS:** KDE has no such sensor (checked). A game started from our Games
  window can report it, read from the source of both programs, not tried:
  - **MangoHud** (0.8.3) can write a log file, one line for each reading
    with the frame rate first, as often as we ask, and can be hidden while
    it does. This is the one to use. The file grows while you play, so it
    belongs in memory and must be cleared.
  - **gamescope** can write `fps=...` to a pipe, but only once every 300
    pictures: every 5 seconds at 60 FPS. That counts what gamescope draws,
    which need not be the game's own number.
  - Both come with the optional gaming add-on. Steam games in Flatpak need
    their own MangoHud. A game started elsewhere has no number.
  - KWin can show how often the *screen* is drawn. That is a different
    number and is never shown as FPS.
  - With no number to show, the fourth gauge shows **battery**, or disk
    space on a computer without one.
- **Difference:** in the design the gauges float above windows. A desktop
  widget is under them.
- **Needs:** `ui_gauge.png`. New values every two seconds, not
  continuously.
- **Checked:** the sensors are in the image, with KDE's helper for Intel
  graphics and the permission it needs.
- **Unchecked:** that it reports GPU use on Iris Xe. If it does not, the
  gauge says "no reading", not 0%.

### 7. Music

- **Verdict: title, artist, play and pause exactly. The bars nearly.**
- **How:** a widget that talks to whichever player is running, through
  the standard way KDE already uses.
- **The bars:** in the prototype they are a calculated wave and have
  nothing to do with the music. KDE can give one real loudness value, not
  separate bars for low and high notes. Plan: one real level, drawn as a
  row of lamps. Real bars would need the package `cava` (about 207 KB, in
  Fedora 45), and working out sound all the time costs power.

### 8. Mixer

- **Verdict: nearly.** The sliders are real: KDE lets a widget set the
  loudness of each app that is playing.
- **The difference:** apps rarely say whether their sound is a game, a
  voice or music, so KDE has no such groups. We would sort apps by name
  from a list of our own, and a missing app would land in the wrong
  group. Plan: first a slider per playing app, with its real name. The
  three groups come later, with a way to move an app between them.
- **Could break:** an app shows up only while it is making sound.

### 9. Shortcut keys

- **Verdict: the look exactly; what the keys do is mixed.**
- **How:** a desktop widget with ten buttons drawn on `ui_key.png`. A key
  is lit only when KDE says the thing is on.
- **Checked** in a KDE session in a container that had just been set up,
  by reading the keys KDE registered itself, plus the keys that apps in
  the image ask for. The session had no screen lock, so `Meta+L` was not
  seen; the design does not use it.

| Key in the design | KDE's default for it | Clash | Plan |
|---|---|---|---|
| Meta+G, Game mode | Overview's grid of all desktops | **Yes** | `Meta+Shift+G` |
| Meta+T, Tile | KDE's tile editor | **Yes** | Leave the key with KDE; our button opens the same editor |
| Meta+D, Quiet | Show the desktop | **Yes** | `Meta+Shift+D` |
| Meta+R, Record | Spectacle: record a region | Same purpose | Keep KDE's |
| Meta+V, Clipboard | Clipboard list at the mouse | Same purpose | Keep KDE's |
| Meta+S, Screenshot | Free (`Meta+Shift+S` opens Spectacle) | No | Use it |
| Meta+F, FPS | Free | No | Use it, only with MangoHud |
| Meta+M, Mute microphone | Free (`Meta+Volume Mute` does it) | No | Use it |
| Meta+N, Night light | Free; KDE has the action without a key | No | Use it |
| Meta+H, Doctor | Free | No | Use it |
| Meta+Shift+T, next theme (our choice) | Free | No | Use it |
| Super key alone, app ring (our choice) | KDE's launcher | **Yes** | The ring takes it; `off` gives it back |

So there are three real clashes among the ten keys, and a fourth with the
Super key. `Meta+Shift+G`, `Meta+Shift+D` and `Meta+Shift+T` were free in that session.
`Meta+1` to `Meta+9` start the apps in KDE's task bar; when our dock
replaces it, the dock has to answer them.

What the buttons do, where it is not simply yes:

| Button | Verdict | Why |
|---|---|---|
| Record, Screenshot | Nearly | They open Spectacle, which asks what to record or save |
| FPS | Nearly | Only in games started with MangoHud |
| Tile | Nearly | KDE lets you draw tiles and drop windows in. It does not arrange all windows by itself |
| Clipboard | Nearly | It opens the list. The design's on and off switch is left out |
| Mute, Night light, Quiet | Exactly | KDE has all three |
| Doctor | Nearly | It opens a terminal with `nexus doctor`. "All good" is shown only if Doctor says so |

- **Could break:** `off` must put back only the keys Showcase changed.
  The file holding them (`kglobalshortcutsrc`) also changes by itself, so
  it is never restored as a whole.

### 10. Workspaces, and the Play workspace

- **Verdict: exactly** for the three workspaces: KDE's virtual desktops,
  named Desk, Play and View. The closer view of the building on each one
  is part of the shader.
- **The Games window: nearly.** It is a small program of our own that
  lists installed games. "Vasternum" and its text are sample content. Its
  four switches:

| Switch | Verdict | Why |
|---|---|---|
| Performance profile | Nearly | `tuned-ppd` is in the image since 0.2.43 and starts since 0.2.45; the game window's own switch is not built |
| FPS counter | Nearly | MangoHud shows it inside the game. It comes with the optional gaming add-on; games in Steam's Flatpak need their own copy (unchecked) |
| Limit to 60 FPS | Nearly | Also through MangoHud, for games started from this window |
| Pause updates | Not needed | Nexus never installs updates by itself. The switch would pretend to do something. Instead, the update *message* waits until the game closes |

- A switch that cannot work on this computer is not shown.
- **Could break:** somebody who already has several desktops keeps theirs;
  `off` must put back the number and the names.

### 11. Game mode

- **Verdict: the scene exactly.** Dark, warm colours and the half-closed
  eye are part of the shader.
- **The windows step back: nearly**, with a KWin effect.
- **"Background work paused": not.** KDE has nothing that does this.
  Game mode really does three things: notifications are silenced, the
  wallpaper stops as soon as the game covers the screen, and widgets stop
  updating. The message says those, and only the ones that worked.
- **Could break:** if the game crashes, notifications must not stay
  silent. Game mode ends by itself when you log out.

### 12. Window and workspace animations

- **How:** small KWin effects written as scripts, like KDE's own
  `squash`, so nothing has to be compiled for each Plasma version.

| Animation | Verdict | The difference |
|---|---|---|
| A window shrinks into its dock socket and comes back | Nearly | Moving, shrinking and fading are standard. The little overshoot uses KDE's nearest curve |
| Blur, flash and closing to a line while it shrinks | Nearly | KWin lets a script use its own shader; ours is not written yet |
| Rush towards the eye on changing workspace | Nearly | Exact in the wallpaper. Windows are moved by KWin, another program, so the two can be some thousandths of a second apart |
| Windows blurring away on changing workspace | Nearly | Replaces KDE's `slide`, which `off` puts back |
| Dock and top piece sliding in at login, keys popping up one by one | Exactly | Drawn by our own applets |
| Short messages dropping from the top piece | Nearly | KDE's own on-screen message, in KDE's place |
| Spark from the dock | Not | See Dock |

- All follow KDE's animation speed, and with reduced motion there are
  none.
- No rush is shown while a maximised window hides the wallpaper.
- **Could break:** blur is costly on Iris Xe; an effect that fails must
  leave the window visible. KWin's scripts can change between Plasma
  versions.

---

## Before the desktop

### 13. Disk unlock screen

- **Verdict: nearly.** The dark picture of the building, the line "Unlock
  this computer" and a password plate can be shown; whether they can
  sit exactly where the design has them is unchecked. Moving fog:
  **not**, because Plymouth shows pictures and text and runs no shader.
  The Restart and Shut down buttons: **not**, it has nothing to click.
- **How:** a Nexus theme for Plymouth, the program that draws this
  screen: the design's still picture, and the password box. It uses the
  `two-step` plugin the current screen (`bgrt`) already uses. The theme
  is built into the start-up image (initramfs) next to `bgrt`. Turning it
  on changes `Theme=` in `/etc/plymouth/plymouthd.conf` and hands that
  file to the start-up image with
  `rpm-ostree initramfs-etc --track=/etc/plymouth/plymouthd.conf`.
- **Needs:** theme files, and one more option in the image's `dracut`
  step. No new package. The `script` plugin, for freer animation, is a
  separate package (`plymouth-plugin-script`) and is not needed.
- **Could break:** this is the riskiest part. A mistake here can leave
  somebody unable to type their disk password. On and off each need a
  restart. Every later update has to add the file again on that machine.
- **Checked:** the plugin is in the start-up image; only the chosen theme
  is copied in, so a second one must be added on purpose; `dracut
  --include` and `rpm-ostree initramfs-etc` exist.
- **Unchecked:** that the changed file wins at start-up, how it behaves
  with Nexus updates and rollback, and the space it takes on `/boot`.
- **Safety:** the previous system stays in the boot menu. Esc shows the
  plain start-up text today; that the password can be typed there is
  unchecked and is part of the VM test.

### 14. Login

- **Verdict: nearly.** The clock, the date, the name, the password plate
  and the Sleep, Restart and Shut down buttons: exactly. The login
  program is built with Qt too, so it should be able to run the shader
  (unchecked), but the first version is still.
- **Missing in the design:** choosing another person, choosing the
  session, and the keyboard layout. A password typed in the wrong layout
  looks like a wrong password, so all three are added.
- **How:** a Showcase theme for SDDM in `/usr/share/sddm/themes`, based
  on KDE's Breeze theme with the design's still picture. Turning it on adds
  `/etc/sddm.conf.d/20-nexus-showcase.conf`, which should win over
  `10-nexus.conf` (`Current=breeze`). Turning it off deletes that one
  file. The lock screen is each person's own setting
  (`kscreenlockerrc`) and gets the same still picture.
- **Needs:** theme files. No new package.
- **Could break:** a faulty theme can block the graphical login. Everybody
  on the computer sees it. The copy of Breeze can fall behind when
  Plasma changes. Fedora 45 also offers KDE's newer login program,
  `plasma-login-manager` 6.8.4; if Nexus moves to it, this theme has to
  be redone.
- **Checked:** the themes and settings files in use; the login program
  has a test mode (`sddm-greeter-qt6 --test-mode --theme`).
- **Unchecked:** which settings file wins, and what SDDM shows when a
  theme is broken.
- **No moving fog here**: nobody is logged in, so there are no personal
  motion settings to respect.

---

## The smaller parts

The design does not show these, except the terminal.

### 15. Icons

- **How:** a small icon theme that changes a few icons (launcher,
  folders, terminal, Shop) and takes all others from Breeze Dark.
- **Needs:** our own drawings, or changed Breeze icons under Breeze's
  licence (LGPL and CC-BY-SA). No new package. Papirus is in Fedora 45
  but takes about 108 MB installed, too much for this.
- **Could break:** a mixed look where our icons sit beside Breeze's; old
  icons shown until the icon cache refreshes; Flatpak apps may not see
  the theme.
- **Checked:** Breeze and Breeze Dark are in the image.
- **Unchecked:** Flatpak apps.

### 16. Cursor

- **How:** first version: the Breeze cursor already in the image, at a
  chosen size. Later: a recoloured copy.
- **Needs:** nothing at first. A recoloured copy is up to 16 MB, as large
  as Breeze's, and keeps Breeze's licence.
- **Could break:** the cursor can differ between KDE apps, older (X11)
  apps, Flatpaks and the login screen.
- **Checked:** Breeze's cursors also come as scalable drawings;
  `plasma-apply-cursortheme` can set theme and size.
- **Unchecked:** older apps and Flatpaks.

### 17. Sounds

- **How:** keep KDE's Ocean sounds. Add one short, quiet login sound,
  chosen separately because sound at login can embarrass somebody.
- **Needs:** one sound we make ourselves or an openly licensed one. No
  new package; Ocean is already there (CC-BY-SA 4.0, checked).
- **Could break:** the sound can be cut off or late when audio starts
  slowly.
- **Checked:** KDE has a login sound entry, and it is off by default.
- **Unchecked:** the exact setting to turn it on for one person.

### 18. Konsole

- **How:** a "Nexus Showcase" profile and colour scheme: dark, high
  contrast, the Hack font, slightly see-through without blur. Turning it
  on makes it the default profile. Your own profiles stay.
- **Needs:** two files. No new package.
- **Could break:** see-through backgrounds can make text hard to read, so
  the contrast is checked against the brightest fog. Windows already open
  keep the old look.
- **Checked:** Konsole finds a profile placed in a system data folder;
  Hack, Adwaita Mono and Noto Sans Mono are in the image.
- **Unchecked:** the look over moving fog.

### 19. Prompt

- **How:** a second colour style in the existing `nexus-prompt.sh`, used
  only when your Showcase setting is on. The same two lines and `❯`.
- **Needs:** a change to that file. No new package. Starship was not
  found in Fedora 45's packages.
- **Could break:** too many colours in a plain text console; a slow
  prompt if it starts programs, so it starts none. A prompt you set
  yourself still wins.
- **Checked:** the current rules and their test (`tests/prompt-check.sh`).
- **Unchecked:** nothing beyond the new colours.

### 20. `nexus specs`

- **How:** Showcase colours for the logo and headings, and simple bars
  for memory and disk. The facts stay the same.
- **Needs:** code in `cli/src/specs.cpp`.
- **Could break:** `--plain`, `--json` and output sent to a file must not
  change by a single character. The logo must stay equal to fastfetch's
  (the `SpecsLogo` test).
- **Checked:** colour is already used only in a terminal.
- **Unchecked:** narrow windows.

### 21. Doctor

- **How:** the same words, with colour on the marks (`ok`, `warn`,
  `FAIL`, `?`). Doctor also gets one Showcase line: on or off, whether
  its files are there, and whether the saved settings can be read.
- **Needs:** code in `cli/src/doctor.cpp`. The judging goes in `system/`
  with unit tests.
- **Could break:** people paste Doctor's output into reports, so it must
  read the same without colour. Colour never replaces the word.
- **Checked:** Doctor has no colour today, and a test looks for colour
  codes in its output when that is not a terminal.
- **Unchecked:** nothing beyond the new colours.

---

## Files, packages and licences

- **New packages in the image:** none beyond `upower`.
- **Fonts:** the prototypes ask Google for Overpass. It is openly licensed
  and in Fedora 45 (`overpass-fonts` and `overpass-mono-fonts`, 2.8 MB
  together), but not in the image. The pictures in the design were drawn
  with another font, because Overpass was not loaded. Plan: Adwaita Sans,
  already in the image and close to what the pictures show, and Hack in
  the terminal. Nothing is fetched from the internet.
- **Pictures:** the Blender scripts build everything from shapes and
  calculated textures and load no outside pictures (checked in the
  scripts). That the scripts give exactly these pictures is unchecked.
- **The small line icons** inside the prototypes carry no note about
  where they come from. Until that is known they are not used, and Breeze
  icons take their place.
- **App logos:** the ring and dock use each app's own installed icon.
- **Our own drawings and sounds** need an open licence written beside
  them. `image/artwork/` cannot hold them: it falls under `TRADEMARKS.md`,
  which is not an open licence. They go in the theme's own folder in
  `image/themes/`. Showcase's pictures and interface parts are CC BY-SA
  4.0, by DAVIDOSDAS.
- **The building is the Nexus mark.** `TRADEMARKS.md` covers the
  node-graph N "in any colour or size", so the pictures stay a trademark.
  That is the one exception to "openly licensed", and it should be said
  in that folder.

## Leftovers of the old idea

Showcase was once planned as its own edition, and parts of that are still
in the repository: `components/profiles/showcase.profile`,
`image/generated/showcase.rpm.list`, the default list in
`image/generate-lists.sh`, and lines in `image/README.md`,
`docs/ROADMAP.md` and `docs/overview.md`. Step 3 removes them, so nobody
builds an edition by mistake.

---

## Build order

Each step is one change with its own test. From step 4 on, every VM test
ends the same way: `nexus showcase off --apply`, log out and in, and the
desktop is as it was. Take a VM snapshot before steps 18 and 19.

| Step | What gets built | Test in the VM |
|---|---|---|
| 1 | `upower` in the KDE image. **Built on the branch `kde-upower`; test needed** | `upower -d` answers; the image builds with nothing unexpected added |
| 2 | **Only the live wallpaper**, with its levels and stop rules. **Built on the branch `live-wallpaper`; test needed.** Chosen by hand in KDE's wallpaper settings | It draws; it pauses for a maximised and a full-screen window and with animations off; battery is imitated with a stand-in service |
| | **Stop here and measure on Intel Iris Xe** (below) | Not possible in the VM |
| 3 | Remove the leftovers of the edition | The KDE image builds, starts and looks the same; `nexus setup` does not list Showcase |
| 4 | `nexus showcase`, `on` and `off`, for the colour scheme and the wallpaper | Without `--apply` nothing changes; `off` restores both; `on` twice still restores the first look |
| 5 | Dock | Starts, raises and minimises apps; an eleventh app has a place; the old panel comes back exactly, also with two virtual screens |
| 6 | Top piece with the system tray | Wi-Fi, sound and notifications can be reached; it gives way to a maximised window |
| 7 | App ring | Mouse, Super key, arrow keys and typing; only installed apps |
| 8 | Window frames, Breeze version, then the drawn one | Buttons work in Dolphin and Firefox, at 100% and 150%; small dialogs stay usable |
| 9 | Gauges | The numbers match System Monitor |
| 10 | Music and mixer | Pause works; a slider changes only its own app |
| 11 | Shortcut keys | Each does what it says; `off` gives back KDE's keys and leaves your own changes |
| 12 | Three workspaces and the Games window | Earlier desktops and names come back |
| 13 | Game mode | Notifications return afterwards, also after a crash |
| 14 | Animations | None with reduced motion; no window ever stays hidden |
| 15 | Icons and cursor | None are blank; the same cursor size in Dolphin and Firefox |
| 16 | Konsole, prompt and login sound | New windows use the profile; a prompt set in `~/.bashrc` still wins; the sound is off unless chosen |
| 17 | `nexus specs` and Doctor | Output sent to a file is identical before and after; Doctor's Showcase line tells the truth |
| 18 | Login and lock screen | Wrong and right password; a second user; another keyboard layout; `off` brings Breeze back |
| 19 | Disk unlock screen | An encrypted VM: wrong and right password, Esc, an update, a rollback, then `off` |
| 20 | Everything together | `on`, update, restart, rollback, `off`; then compare the settings with the first snapshot |

Login and disk unlock come last on purpose: they are the two that can keep
somebody out of their computer, and by then saving and restoring is well
tested.

## Measuring the wallpaper

After step 2, on a laptop with Intel Iris Xe running Nexus. The VM cannot
show this. Same screen, same brightness, nothing else open, 60 seconds
for each row, three times, and the screen size and refresh rate written
down.

| Run | What it tells |
|---|---|
| KDE's ordinary picture | The starting point |
| Still | Should equal the starting point |
| Balanced | The cost while moving |
| Full | The cost while moving |
| Full, with a maximised window | Pausing works; should equal the same window over the ordinary picture |

- **CPU:** the share of one core used by `plasmashell` and `kwin_wayland`.
- **GPU:** the kernel's own count for each program.
- Both, and power, are read by `tools/measure-scene.py`. Only power needs
  the administrator password.
- **Power:** the processor's own energy counter, plugged in, because the
  fog pauses on battery.
- **Smoothness:** move a window around and count dropped frames.
- **Once more on battery:** unplug, and see that it stops.

Proposed limits, above the starting point:

| | CPU, of one core | GPU | Power |
|---|---|---|---|
| Still or paused | 0.5% | nothing measurable | nothing measurable |
| Balanced | 3% | 10% | 1 W |
| Full | 6% | 25% | 2.5 W |

These numbers are our proposal, not a known standard. If Balanced is over
its limit, the shader is made lighter and measured again before step 3.

### In KDE on the Acer, 31 December 2026

Nexus 0.2.44, plugged in, Firefox minimised. Power of the whole processor
package over 60 seconds, **one run each**, measured by the maintainer:

| | Power | |
|---|---|---|
| Balanced | 3.24 W | |
| Full | 4.81 W | 1.57 W more than Balanced |
| Ultra | 8.18 W | 4.94 W more than Balanced; the fan was audibly faster |

- The ordinary picture was not measured, so the limits above, which count
  from it, are still open.
- On the Asus (Celeron N4020) Full is smooth to the eye.
- Pausing on battery works on both laptops.
- The list of levels now says next to Ultra that it uses more power and
  that the fan may speed up (0.2.45).

### Test-window result, 30 December 2026 (not a KDE result)

**The first tables were measured before 0.2.39: "Full" there is what is
now called Ultra** (60 pictures a second). The new Full, at 30, is in "The
new Full" below.

The Acer (Swift SFG16-71, i7-1355U, Iris Xe, 3200x2000 at 120 Hz), plugged
in, on Pop!_OS with COSMIC. The engine ran in a 960x600 window
(`gui/scene/test/TestWindow.qml`) but drew as many points as it would for
the full 3200x2000 screen. Three rounds of 7 seconds each, lowest to
highest. CPU is a share of one core; GPU is the share of time the chip was
busy drawing.

| | CPU: ours | CPU: COSMIC | GPU: ours | GPU: COSMIC | Pictures a second |
|---|---|---|---|---|---|
| Ordinary picture | 0% | 3.3–4.1% | 0% | 0.1% | 0 |
| Still | 0–0.1% | 3.3–3.9% | 0% | 0.1% | 0 |
| Balanced | 7.6–8.0% | 18–22% | 15% | 5% | 20 |
| Ultra (then Full) | 21% | 39–42% | 48–52% | 8% | 62–63 |

- **Still meets its limit.** Balanced and
  Ultra are **over** (Ultra against Full's limit), for CPU
  and GPU.
- The GPU ran far below its top speed (1300 MHz), so "15% busy" is less
  work than it sounds. That is why power matters most.
- **Power**, the whole processor with its graphics chip, not the screen;
  same window, 14 seconds a run, in changing order:

  | | Runs | Lowest to highest | Average | Above the ordinary picture |
  |---|---|---|---|---|
  | Ordinary picture | 4 | 4.9–5.4 W | 5.1 W | |
  | Still | 4 | 4.5–5.2 W | 4.9 W | nothing measurable |
  | Balanced | 5 | 5.3–5.6 W | 5.5 W | about 0.4 W |
  | Ultra (then Full) | 3 | 8.7–9.3 W | 9.0 W | about 3.9 W |

  Balanced **meets** its 1 W limit. Ultra is over the 2.5 W set for Full. Two
  runs of the same still picture differ by up to 0.7 W, so 0.4 W is a
  rough figure.
- Already made lighter: before that, Balanced kept the chip busy for 34% of
  the time at this size, now 15%.
- The runs are shorter than the 60 seconds asked for above, and COSMIC's
  share says nothing certain about KDE's. The real answer comes from Nexus.

#### The new Full (0.2.39), measured the same day, 10:42 to 10:55

Same laptop, same window, plugged in, 14 seconds a run, the levels in
changing order. Power, CPU and GPU come from the same run.

| | Runs | Power, lowest to highest | Average | CPU: ours | GPU: ours | GPU: COSMIC |
|---|---|---|---|---|---|---|
| Ordinary picture | 6 | 3.1–6.3 W | 4.5 W | 0–0.1% | 0–0.1% | 0–10% |
| Balanced | 4 | 4.5–4.9 W | 4.7 W | 8% | 13–15% | 4–5% |
| **Full** | 5 | 5.5–6.4 W | 6.0 W | 12% | 26–40% | 6–7% |
| Ultra | 4 | 7.7–8.4 W | 8.0 W | 22–23% | 46–50% | 8% |

- **Full draws about 2 W less than Ultra**, and half its CPU.
- **Full's CPU and GPU are over their limits** (12% against 6%, about 36%
  on average against 25%).
- **Full's power limit is not settled.** It is 1.4 W above the average
  ordinary picture (within 2.5 W), but 2.9 W above the two quietest ones
  (3.1 W). The ordinary picture itself moved by 3 W, because other things
  on the screen were changing.
- **Left out: 13 of 32 runs.** The rule: COSMIC's own GPU use under 10%,
  and our window really drawn. It was chosen after the first runs disagreed.
  One Full run was hardly drawn (GPU 2.5%). Two were ordinary pictures at
  6.9 and 8.4 W. In the other ten COSMIC used 29–41% of the GPU, and the
  power was higher: Balanced 6.2–8.2 W, Full 8.9–12.0 W, Ultra 14.1–15.8 W.
- **Unknown:** what kept COSMIC that busy. If it was something ordinary,
  such as a window over ours, a moving wallpaper costs much more in daily
  use than the table says. Look for this in the KDE measurement.

Step 2 is not done until the numbers from Nexus are written down here.
