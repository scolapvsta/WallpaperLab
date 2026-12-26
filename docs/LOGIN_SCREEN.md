# Native login screen (experimental)

Beta 0.32.0-beta.1 includes the native editor previously labeled 2.0–2.5.1, which replaced the SDDM preview experiment. Wallpaper Lab supplies
its own editor, native wallpaper rendering, widgets and login controls. greetd
provides PAM authentication and session startup; Hyprland provides the dedicated
pre-login Wayland compositor. The normal desktop launcher is not required at boot.
[Per-display startup frames](USER_GUIDE.md#what-appears-while-the-wallpaper-loads)
belong to the authenticated desktop session. The greeter never reads that cache.
Publishing the login bundle and enabling desktop restore are separate actions.

Hyprland launches the greeter from its own startup event. This private session
skips XWayland and Hyprland's normal systemd desktop targets. The greeter can
run without a desktop playback detector. A muted login uses dummy SDL audio.
New publications request the saved refresh rate alongside each display mode.
On supported hybrid laptops with only the internal eDP panel connected, the
greeter selects the panel GPU unless a DRM device list was supplied. Connect
external displays before boot for automatic multi-GPU selection.

The greeter runs on a private D-Bus session without service activation. Desktop
portals and file managers can start normally in the user session. On a direct
`start-hyprland` or `Hyprland` launch, Wallpaper Lab uses `systemd-cat` when the
journal socket and tool are available. This keeps the startup banner and logs
off the login terminal. Inspect them with
`journalctl -b -t wallpaper-lab-hyprland`. Other desktop entries, including
UWSM, retain their own startup commands.

Once greetd accepts the session, the renderer hides the login controls and
attempts a final wallpaper frame. It notifies the supervisor over a private
socket while the surfaces are still attached. This lets the compositor start
shutting down without first showing an empty background. The notification
contains one byte and carries no credentials. The renderer waits up to 500 ms
for the supervisor to close the socket.

The private compositor releases the seat and greetd starts
the selected user session. User services such as Caelestia can start with that
session. Display ownership changes may still produce a short blank interval.
Apply the login draft again to update a previously published greeter.

## Display startup

Choose **Apply at next boot** after updating Wallpaper Lab. The separate
greeter starts by requesting the saved modes and checking the published
connectors twice. When all are active, it schedules the second check after
16 ms. For a single primary form, the saved output is listed first and used
as the initial cursor target. These settings cannot control the firmware or
the time a physical panel takes to wake up.

When an output is unavailable, the greeter checks again about every 120 ms.
It can request a wake for an output in power saving (DPMS) and retry an
unavailable connector in its preferred mode, preserving position, scale and
rotation. Only the private compositor changes modes or power settings.

Multi-output panoramas wait up to 1.05 seconds for the initial display check.
Other modes keep the three-second window. If the kernel reported a connected
display but the private compositor still omits it while another display is
active, the supervisor can launch the private compositor once more before
showing the login form. The second check has an 850 ms budget. Compositor
startup itself may take additional time and the retry may briefly blank the
screen. There is no restart during authentication.

If a selected display is missing or asleep, the form can fall back to an
awake display for this login. The saved choice stays unchanged. A panoramic
wallpaper fills the active area and expands across saved outputs as Wayland
announces them, without replacing the renderer. The kernel and compositor
must expose an output for the greeter to draw on it. Port renaming and
physical panel wake order remain outside the greeter's control.

After logging in, inspect `journalctl -b -t login_session.py`. The
`greeter displays` lines record connector states. The `greeter wallpaper
layers` line lists the outputs where Hyprland saw this renderer's login
surfaces at readiness. For an incomplete panorama, up to two follow-up
observations report late layers. The `greeter kernel connectors` line records
kernel state when a display is missing. These diagnostics cannot confirm
physical panel scanout.

## Editor and preview

1. Enable **Settings → Integrations → Login screen**. New installations leave this
   optional feature disabled. Caelestia remains independent.
2. Open the **Login screen** tab and select a compatible local or Steam wallpaper.
   Import images/GIFs/videos with the library import button. Steam projects must
   already be downloaded; compatible Workshop scenes use the native engine.
3. The **Wallpapers** tab combines the library, monitor preview and shared library image inspector.
   Search supports Ctrl+L. The filter panel uses the same source, type, audio,
   resolution groups and AND/OR rules as Library. Display controls include
   single/mirror/panorama and FPS. Single mode exposes output tabs. Each
   output retains its own wallpaper and image edits. Mirror/panorama use the
   shared source. Image controls reuse colour, crop/fit, position, zoom, rotation
   and mirroring without modifying desktop profiles.
   Under **Target display**, choose an aspect ratio, then a size ordered from
   largest to smallest. **Default** inherits the Playback resolution for that
   screen or shared layout. **Automatic** caps at the display size. **Original**
   removes the cap. A fixed size limits the render target without stretching
   the source or resizing the login controls. Video decoding may still use the
   original size. The editor still, live preview and publication use the chosen
   limit. Reapply to update the snapshot after changing desktop defaults.
4. Available wallpapers appear first. **Unsupported wallpapers** follow at the
   end of the filtered/paginated library, with each project's actual reason.
   Web projects require HTML/JavaScript, which the native greeter does not run.
   An audio-visualizer title or capability alone does not reject a scene. Audio
   processing is disabled at login, so reactive elements do not use desktop audio.
5. Open **Login UI editor**. Only **Clock, Date and Login UI** remain. Select a
   widget using the persistent selector above its **Widget / Appearance** tabs.
   Drag widgets with the optional grid and magnetic snapping; configure the grid
   spacing or use left/center/right placement buttons. X/Y sliders show pixels on
   the reference monitor and cover the full legal widget position range. Grid/snap are editor aids
   and do not appear in the real login screen.
6. Each widget has its own font (Automatic inherits the base font), text colour,
   bold/italic/underline, alignment, letter spacing, shadow/3D relief, opacity,
   background, rounded corners and border. The digital clock supports 12/24-hour
   format and optional seconds; retired analog styles migrate automatically.
   Dates support long, short, ISO and weekday formats plus uppercase.
7. Login UI's Widget controls contain the welcome toggle and optional time-based
   greeting with the current username. Custom labels cover welcome, username,
   password, session and sign-in. Empty labels use localized defaults. Appearance
   groups typography, text effects, backgrounds, login fields and the sign-in
   button into collapsible sections. Field/button labels live in their respective
   sections. The button has its own text effect (off by default), weight and size,
   independently of the rest of the widget. Appearance also adds focus border, field opacity/radius/height,
   internal padding, label/button size and password-dot size/animation duration.
   Masked characters appear immediately and bounce in place. Visible characters
   use a short vertical motion. Only the form area is repainted when typing.
   The overlay can update faster during input while reusing scene frames.
   **System actions** controls the row of localized shutdown, restart, sleep
   and hibernate buttons. Each opens a confirmation dialog. Escape cancels it.
   Real PAM challenge text remains authoritative for additional authentication
   prompts; custom password labels only replace the normal password placeholder.
8. Run **Live preview · 60 seconds** to inspect real native rendering and type
   disposable test text into the fields. Password dots/caret animate normally;
   Sign in only simulates the preview interaction. Preview never connects to
   greetd, authenticates, launches a session or saves the entered text. Esc closes
   it (first closing an open session menu). The desktop wallpaper keeps running.

### Choose the login display

At the top of the right panel in **Wallpapers** or **Login UI editor**, open
**Login UI display**. Pick a numbered connector and model or **All displays**.
The clock, date and sign-in form move together. The wallpaper layout, individual
wallpapers and desktop monitor settings stay unchanged. With three or more
displays you can also show the UI on all but one connector. Existing secondary
layouts keep their exclusion rule.

Numbers follow desktop position, starting on the left and sorting equal
horizontal positions from top to bottom. Wallpaper Lab saves the connector.
If you move a cable to another port, check the model in the list and apply
again. A disconnected selection stays in the draft. If the chosen connector
is missing at greeter startup, the first available display shows the form.
Use **Live preview** to check placement and **Apply at next boot** to publish
the draft with administrator approval. This setting does not affect the
firmware logo or the order in which the monitors wake.

**Suggest colors** proposes a restrained set of colors from the edited wallpaper
on the monitor carrying the login UI, including its panoramic crop. The sampler
uses the native still when available, otherwise the visible thumbnail fallback.
It evaluates each widget's background region and saved transparency when choosing
light or dark text. **Undo suggested colors** restores the previous colors.
Suggestions never change opacity, position, size, fonts, effect selection or other
non-color settings, and do not run again when the wallpaper changes. The old
Wallpaper palette and Light mode switches have been removed. Existing saved
colors and opacities are preserved during migration.

The palette is a suggestion from one frame: fully transparent widgets over moving,
busy imagery cannot be guaranteed readable by color changes alone. Button text
meets 4.5:1 contrast against its nominal fill; composited transparency and animation
still require a live preview check.

Visual HSV/RGB pickers are shared with the library. Each RGB channel also accepts
a number from 0 to 255; Enter or leaving the field commits valid input, Escape
cancels it. **Screen eyedropper** uses optional `hyprpicker` on Wayland to sample
any display. Escape cancels sampling; nothing is copied to the clipboard. When
Hyprpicker is unavailable the button is disabled with an explanation.

**Reset widget** and **Reset UI** sit directly below Grid/Snap. Both save a draft
backup under the state backups directory and preserve wallpapers, image profiles,
monitors and FPS. The first resets only the selected widget; the second also resets
base styling and grid settings.

## Custom presets

- **Login UI editor → UI presets** saves widgets, typography, colors and grid aids.
  Loading one preserves wallpapers, image edits, monitors and FPS.
- **Wallpapers → Complete presets** additionally saves the selected wallpaper(s),
  resolution variants, per-output image edits, display mode, UI outputs and FPS.
- Enter a name and select **Save**. Select an existing preset to load it into the
  draft; **Update** replaces the same name, with a backup of the old file. Use a
  different name to keep another variation. Loading also backs up the current draft.
- Files live under `$XDG_CONFIG_HOME/wallpaper-lab/login-presets/ui` and
  `login-presets/complete` (normally `~/.config/wallpaper-lab/login-presets`). The
  folder button opens the corresponding collection. JSON files can be copied for
  backup; open the preset dropdown to discover externally added files.
- Presets contain settings and wallpaper references, not assets, passwords,
  authentication state or feature activation. Complete presets require their
  wallpapers to remain available in the library. A missing wallpaper or invalid
  preset leaves the current draft unchanged. Monitor names are local references.
- Saving/loading presets never changes the published greeter. Inspect the result,
  then use **Apply at next boot** when ready.

**Copy settings from Library**, below the selected wallpaper's preview, imports
that same project's current desktop image adjustments, position, zoom, resolution
variant and supported creator options. This replaces the selected login image's
edits and saves a draft backup; it never writes the Library profile or changes
widgets, display mode, FPS or login audio policy. In single mode the image edits
and internal resolution target the selected output. Source variants and
creator options are shared by uses of the same project. Projects without saved Library edits import their defaults.
Copied creator options are a snapshot, retained in complete presets; subsequent
desktop edits require another explicit copy. UI-only presets preserve this snapshot.

Text labels use bordered input fields with a caret, selection and clipboard support.

The native session selector opens an actual dropdown. Click an entry or use
Up/Down, Home/End and Enter; Escape dismisses the menu without changing the choice.
The real greeter starts only installed, trusted Wayland session entries after
successful authentication.

Starting with 0.25.1-beta.1, the hidden Wayland renderer allocates the
requested surface size before creating the graphics context. The editor checks
the returned dimensions and regenerates legacy captures under a new cache key.
Existing image settings, including manual zoom and offsets, still apply. The
single and mirror editor views follow the compositor's output aspect ratios.
A panorama continues to use the configured display layout.

The editor renders and caches a neutral still frame of the selected project in
its original aspect ratio. Image controls are then applied by the editor shader,
so adjusting a slider does not reload the scene. Cached stills load immediately;
first-time capture runs asynchronously in a bounded hidden renderer. While it
loads, the editor labels the fallback as a Workshop thumbnail. If the renderer
produces only blank frames during startup, the thumbnail remains available and
the editor skips caching the blank output. Such thumbnails
may differ from the full project. The live preview shows actual animation and
output geometry; it uses a process identity guard that survives completion of the
background launch worker.

The monitor map uses the saved desktop panorama calibration, independently of any
unsaved desktop-layout draft. UI widget geometry is local to each output. Password
fields animate each new dot with a fade, short rise and settling pulse, including
rapid typing. Focus, caret and dropdown transitions fade smoothly; animation-only
frames redraw the affected UI region. Fields show a blinking caret and support UTF-8 cursor movement,
Home/End and deletion; the interactive preview keeps its test input only in memory.

Draft preferences are stored in `$XDG_CONFIG_HOME/wallpaper-lab/login-screen.json`.
Saving a draft does not change an already published system login. Migration
removes the retired calendar/media/message widgets and preserves the remaining
layout, translating the old global form styling to Login UI settings. The login
session starts muted by default.

## System prerequisites

The current compositor adapter targets Arch Linux x86_64 and Hyprland with the Lua
configuration API (validated with 0.56.2). Older Hyprland releases and other login
compositors are not supported by this adapter. The editor remains usable separately.

Enable **Login screen** in **Settings → Integrations** to check for the Arch
packages. **Install greetd and greetd-agreety** runs Pacman with fixed package
names after graphical authorization. greetd handles authentication and session
startup. agreety offers text login if both graphical configurations fail.
This step does not enable the service. When the packages are missing the
editor links back to Integrations. Preview remains available independently.

Run `wallpaper-lab --login check` to check the commands and greeter account
without publishing. The same check runs before preparing the publication and
the installer verifies dependencies again. Keep Arch up to date. The manual
equivalent including other system prerequisites is

```sh
sudo pacman -S --needed greetd greetd-agreety hyprland polkit dbus
```

The greeter user, PAM service and greetd systemd unit are supplied by the packages.
A working graphical polkit authentication agent is needed for the app's Apply
button. Do not run the desktop application as root. If GNOME Keyring's PAM module is installed, publication adds missing optional
keyring authentication/session hooks to the distribution's greetd PAM file, after
backing it up. Passwords remain inside the normal PAM exchange; Wallpaper Lab does
not read keyring contents or change keyring passwords. Rollback restores the
original PAM file and refuses to overwrite later external changes. The installed Wayland sessions under `/usr/share/wayland-sessions`
provide the desktop choices; this version does not launch X11 sessions.

### Install the trusted login component

Preview and desktop rendering require no privileged component. Publication and
recovery require a separate administrator installation. Use a reviewed, verified
release **matching the installed runtime**, including any optional dependency
libraries. Never provision from an unverified desktop user's working directory.
Build the allowlist as an ordinary user in an administrator-controlled, private
copy of the final runtime. Review the manifest and helper before installation.
Use the normal system package manager or install the two reviewed files from
that protected directory. The desktop app does not perform this step.

```sh
/usr/bin/python3 -I ./login_deploy.py admin-manifest > runtime.json
admin=/usr/local/lib/wallpaper-lab-login/admin
sudo install -d -o root -g root -m 0755 "$admin"
sudo install -o root -g root -m 0644 login_deploy.py runtime.json "$admin/"
```

All ancestors must belong to root, with no symlinks or group/other write access.
The helper uses isolated Python. Its administrator-owned manifest pins the exact
greeter executable, supervisor, libraries and runtime resources by SHA-256.
Repeat provisioning after updating the runtime. Missing or mismatched components
block publication. Never elevate a helper from a desktop installation, staging
directory or previous greeter bundle. The recovery command uses only the fixed
helper and administrator-owned receipt, including for previous installations.

## Publishing for the next boot

**Apply at next boot** prepares a private staging bundle. Review the file count,
size, affected paths, PAM implications and backup location. Cancel to discard
the staged copy or confirm to request administrator authentication. Only publish
projects and fonts you trust. They will be used before authentication by the same
greeter that displays the password form. Integrity checks do not establish that
a scene or font is safe. Publication copies

- the allowlisted app, engine/runtime dependencies, fonts and licenses;
- the materialized selected project and installed Workshop dependencies;
- the native engine asset tree, chosen widget fonts and validated rendering/UI profiles;
- a static native fallback background and the dedicated compositor supervisor.

Projects containing symlinks or special files are rejected. External scene file
properties must be imported into the selected project before publication. The
bundle must be readable without the desktop user's home, Steam or mounted library.
No Steam account data, credentials or unrelated library content is copied.

The helper checks the reviewed manifest digest and reads regular files through
no-follow directory descriptors. The immutable release goes under
`/usr/local/lib/wallpaper-lab-login/releases`. Its directories are 0750 and data
files 0640, owned by root with the greeter group. Only the renderer gets execute
permission. Backups and the installation receipt are private to root. The
greeter has a separate writable 0700 state directory. Older release trees stay
behind the restricted parent directory after the first new publication.
The helper snapshots `/etc/greetd/config.toml`, the system display-manager alias
and its own previous metadata, then enables greetd **for the next boot**. It does
not restart SDDM/greetd or terminate the current desktop. Subsequent publications
retain the original pre-Wallpaper-Lab backup for feature deactivation. A failed
publication preserves the last successfully installed version.

At boot greetd starts Wallpaper Lab's dedicated Hyprland session through
`start-hyprland`, the compositor's watchdog launcher, as the package's
unprivileged greeter user. Widgets and wallpapers share the native renderer's
OpenGL context. Authentication follows greetd's secret/visible/informational PAM
messages, including multiple prompts. The selected session starts only after
successful authentication and after the greeter compositor exits, as specified by
[the greetd protocol](https://man.archlinux.org/man/greetd-ipc.7.en).

The first login is seeded with the publishing desktop’s username and session
choice (including UWSM when in use). Session hints only select an installed trusted
desktop entry. Successful logins take precedence over these initial hints.
Only the last username and desktop session ID are remembered under
`/var/lib/wallpaper-lab-login`; passwords are neither persisted nor logged. The
last published UI/wallpaper is retained across boots. Changing the desktop
wallpaper does not automatically change the login wallpaper.

## Recovery and removal

If the selected scene fails to initialize, the supervisor tries the static native
background with the same login UI. If the private compositor or native greeter
cannot start, it falls back to the package's terminal agreety on the allocated VT.
The compositor startup deadline is 75 seconds, including a possible 30-second
renderer attempt and native-background fallback. A graphics driver/VT/PAM failure
can still prevent these fallbacks; they are not a replacement for a recovery TTY.

The **Login screen** integration toggle changes editor visibility only. To
restore the original configuration, open the editor, choose **Restore login**,
review the affected files and confirm. If unavailable, provision the trusted
helper as described above and run this command from a recovery TTY.

```sh
sudo /usr/bin/python3 -I /usr/local/lib/wallpaper-lab-login/admin/login_deploy.py rollback
```

The helper obtains the original backup from its receipt, with no user-selected
path. External changes to the alias, active release, greetd configuration or
managed PAM entries block automated rollback and republishing. Compare the
system files with the root-only backup recorded in
`/usr/local/lib/wallpaper-lab-login/installed.json` before manual recovery.

Rollback changes the next-boot configuration; it does not terminate a running
session. Existing system SDDM packages and historical application settings are
not removed. Immutable releases/backups remain available for recovery and may be
removed manually once no longer in use.

Greeter diagnostics are in `$XDG_RUNTIME_DIR/wallpaper-lab-login` for the greeter
user; service diagnostics are available with `journalctl -u greetd -b`. Draft
preview logs and publication staging remain under the desktop user's
`$XDG_STATE_HOME/wallpaper-lab/login-screen`. Review logs before sharing them.

## Current limitations and verification

The [presets and color controls test report](LOGIN_PRESETS_TEST_RESULTS.md),
[customization test report](LOGIN_CUSTOMIZATION_TEST_RESULTS.md),
[refinement test report](LOGIN_REFINEMENT_TEST_RESULTS.md) and
[initial report](NATIVE_LOGIN_TEST_RESULTS.md) distinguish real desktop output
checks, fake greetd IPC tests and actual system-boot validation. A fast, successful
preview alone does not validate PAM login, VT handoff or a cold boot.

- Workshop compatibility is that of the existing native engine. Web wallpapers
  are excluded from the login catalog; local image/GIF wrappers use native mpv.
- Still frames represent one point in the scene's animation, not an interactive
  scene preview. The explicit live preview remains the animation check.
- Independent outputs share the same native engine process and authentication UI;
  their creator properties, placement and image adjustments are selected per output.
- No desktop autostart entry is needed for the login screen. Installing a bundle
  does not enable Wallpaper Lab's separate desktop autostart or shortcuts.
- This is a login greeter, not a secure desktop lock screen. Do not use preview as
  a lock screen. Astronaut layouts provide a compact ASCII on-screen keyboard;
  full accessibility integration and X11 sessions are not implemented.
- A reported crash in Hyprland/Aquamarine's DRM cleanup while closing the greeter
  remains unresolved. Authentication and desktop launch succeeded in the observed
  session; this does not establish reliable behavior across machines or boots.
  See [beta status](STATUS.md#known-issues-and-limits).

## Astronaut presets

The current beta includes ten native, editable [Astronaut UI presets](ASTRONAUT_PRESETS.md).
Loading a UI preset preserves wallpaper and display settings; publish explicitly
with **Apply at next boot** after previewing the selected design.

The Library import/motion update (formerly 2.5.1) fixes enabling Welcome on designs originally shipped with the header
hidden, including existing personal presets: the text slot expands above the
clock/date instead of being clipped to one pixel. Fitted labels respect their
available height. See the [copy and motion checks](LOGIN_COPY_MOTION_TEST_RESULTS.md).
