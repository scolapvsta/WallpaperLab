# Wallpaper Studio user guide

This guide describes **0.34.0-beta.7**, an open beta. See
[beta status and known issues](STATUS.md) for verified scope and current limits.

For installation, updates, rollback and removal, see the [installation guide](BETA.md).
The current release targets Arch Linux x86_64 with Hyprland. Project compatibility
depends on the features used by each wallpaper.

[Import local files](#local-media-and-library-folders) · [Library and displays](#library-and-displays) ·
[Workshop](#workshop) · [Shortcuts](#carousel-and-shortcuts) · [Appearance](#appearance-and-languages) ·
[Playback permissions](#playback-permissions) · [Login screen](#optional-native-login-screen)

## Session start and resource settings

In **Settings → General**, turn on **Restore wallpaper at sign-in** after
applying a wallpaper. At the next Hyprland sign-in a short-lived controller
loads the saved selection for connected displays and exits. The desktop
renderer stays active without an open library, tray app or polling service.
For separate wallpapers the controller starts one renderer per assigned output.
Missing or disconnected outputs keep their saved assignments. Repeated starts
skip running wallpapers. Turning the option off leaves the current session alone.

The installed launcher and project files must be available at sign-in.
The app creates `$XDG_CONFIG_HOME/autostart/wallpaper-studio.desktop` and a user
systemd drop-in at `systemd/user/hyprland-session.target.d/50-wallpaper-studio.conf`
under the same config directory. This requests the same generated service on
plain Hyprland, even when general XDG autostart is inactive. Other XDG apps
and personal Hyprland scripts are left alone. Upgrades repair an existing managed
opt-in. The exact legacy Wallpaper Studio background entry that runs the installed
launcher with `--restore` is backed up and migrated to `--session-start`.
This works through the switch, the installer or `wallpaper-studio --autostart repair`.
Repair leaves a missing or disabled registration alone. Edited files, extra
arguments and symlinks are preserved. For a conflict, review the path in
`$XDG_STATE_HOME/wallpaper-studio/diagnostics.log` before moving a custom file
or disabling its startup command. Backups are under
`$XDG_STATE_HOME/wallpaper-studio/backups/autostart-*`.
If a startup script already starts the renderer, keep just one method enabled.
The equivalent commands are `wallpaper-studio --autostart status`, `--autostart on`
and `--autostart off`. Manual `--restore` still works independently.

### What appears while the wallpaper loads

With restore enabled, Wallpaper Studio can show the last rendered desktop wallpaper
on each named Wayland output. This starts after authentication. It uses the
desktop profile independently of the login wallpaper and Caelestia palette.

- **Single** restores the project saved for each connected output. Renderers
  start concurrently and each temporary background closes at its own handoff.
- **Mirror** uses each display's rendered crop. **Span** uses the actual
  panoramic slices, including saved display calibration. Both use a shared
  renderer and release the temporary backgrounds when that renderer is ready.
- The cache contains wallpaper pixels only. The first launch, a damaged file,
  an incompatible geometry or profile, or missing Wayland output names or
  viewporter support can skip a frame. The animated renderer still starts.
  External awww playback has its own startup behavior.

A successful native apply, enabling restore on an active wallpaper, or a cache
miss at sign-in can populate `$XDG_STATE_HOME/wallpaper-studio/startup-frames/`.
Each private file contains a JPEG and its matching key, including connector,
project, output geometry and profile. Pictures retain their aspect ratio up to
2560×1440 or its portrait equivalent. JPEG data is capped at 4 MiB per output
and the directory at 32 MiB by evicting older entries. Disabling restore clears
the files. No screen recording or permanent helper is required.

The sample is a still from an earlier playback session. Content changes inside
a project can require reapplying it. Display changes invalidate affected samples.
Only displays detected at startup are requested. For a connector absent during
sign-in, reapply the layout after connecting it. Previously requested connectors
use the native renderer's [reconnection support](#monitor-reconnection-and-fullscreen-pause).

| Setting | Default | Effect |
| --- | --- | --- |
| General → Lightweight interface | Off | Uses a solid background, removes transparency and decorative overlays, replaces live inspector readback with a thumbnail and reduces motion. Targets 45 FPS during input, 12 at rest and 6 when unfocused. Window antialiasing changes on reopen. |
| Playback → GPU power saving | Off | Caps the integrated renderer at 30 FPS while respecting lower limits. Disables multisampling, bloom, particles, parallax, mouse input, audio analysis and desktop transitions. Uses Automatic resolution unless you explicitly choose another limit. |
| Playback → Internal resolution | Original normally, Automatic with GPU power saving | Sets the maximum render dimensions for the selected output or shared layout. |
| Playback → Scale | 100% | Scales each dimension of the main scene and layer targets, web viewport or video output. At 75% they have about 56% of the original pixels, at 50% about 25%. Monitor resolution stays unchanged. |

**Choosing a resolution**. In Settings → Playback, select the target monitor
in single-monitor mode. **Automatic** uses the current display dimensions at
launch. **Original** removes the limit. The aspect ratio initially follows the display.
Select a ratio to filter the 31 presets by format. Within the selected ratio,
the largest pixel count comes first. Changing ratio with a fixed limit picks
the closest pixel count at or below it, or the smallest available if all exceed it. Portrait monitors get
rotated options. Panoramic and mirrored groups have separate shared choices.

To override the setting for one wallpaper, open its **Target display** section
and choose **Internal resolution**. Choose **Default** there to use the
monitor preference again. Some Workshop wallpapers also have an author-provided
resolution variant, which selects different source assets independently.

The selected size is a ceiling. A 3840×2160 scene limited to 1280×720 uses
1280×720 at 100% scale. A 1024×768 ceiling on that same 16:9 scene produces
1024×576 to preserve its proportions. Smaller originals are never enlarged
internally. The monitor mode, output size and wallpaper files stay unchanged.

The same preferences can be set from a terminal. Reapply the wallpaper after
changing a setting from the command line.

```sh
wallpaper-studio --render-resolution 1280x720
wallpaper-studio --render-resolution 1024x768 PROJECT_ID
wallpaper-studio --render-resolution default PROJECT_ID
wallpaper-studio --render-resolution auto
```

**Playback → Frames per second** now offers 5 and 10 FPS for slow-moving wallpapers.
The saved frame rate and explicit limits are unchanged when power saving
is toggled. Reapply the wallpaper to use the new values.

On Hyprland, GPU power saving freezes the last frame when windows cover at
least 85% of each output used by the renderer. Switching to a less covered
workspace resumes playback. Overlapping windows count once. This estimate
uses window rectangles, so transparent windows can trigger it too. The live
inspector can temporarily resume the wallpaper to request frames. Select
**Keep playing** under fullscreen behavior to opt out of pausing, or choose
the active-only policy to count only the focused window.

For example, on a 1920×1080 display a 5120×1440 scene uses a 1920×540
intermediate target at 100% with Automatic selected. At 50% the target is
960×270. This saves GPU work on every layer but can soften an ultrawide
wallpaper cropped to fill a narrower monitor. Framing and output size stay
the same. Choose Original at 100% for the original scene resolution.

For a slower GPU, start at 75% with power saving enabled. Switch to 50% for
heavier projects. For sharper text or fine detail, use 100% and keep the FPS
limit. The two lightweight modes are independent.
The lightweight interface can be used without changing desktop animations.

Web pages may rearrange responsive content at lower sizes. Some effects use
fixed-size shader buffers or project-specific animation code. Source textures
and video decoding can still use their original resolution. The optional awww
backend skips transitions under GPU power saving but controls its own rendering.
Login wallpapers have the same selectors under Target display. Default uses
the Playback resolution for that destination, independent of desktop scale,
desktop wallpaper overrides and FPS. Published settings are snapshots.
Publish again to update the boot screen after changing the default.

## Local image backend: awww

In builds with awww support, open **Settings → Playback → Local image backend**
and choose **awww**. Install awww separately and start `awww-daemon` through your
normal session setup. Wallpaper Studio uses the existing daemon. Imported images
and animated GIFs go to awww; videos and Workshop scene/web projects continue
using the native renderer. Preview windows still use the native renderer.

**Import from Caelestia CLI** reads the legacy `~/.config/caelestia/cli.json` (or its XDG
equivalent), backs up Wallpaper Studio's settings, and imports a wallpaper hook
beginning with `awww img "$WALLPAPER_PATH"`. It recognizes transition type, step,
duration, FPS, angle, named origin, and `--invert-y`, including the Hyprland
cursor expression `$(hyprctl cursorpos | tr -d ' ')`. Unsupported command forms
fail without changing settings. The CLI configuration remains unchanged.

A shell command following `&&` is saved as the **Imported post-hook**. Each
import leaves it disabled. Older imports also require fresh consent when you
upgrade. Review the full command before enabling it in Playback settings or
with `wallpaper-studio --awww-post-hook on`. Use `status` to inspect the setting
and `off` to disable it. Only enable commands you trust to run as your user.
Once enabled, it runs after a successful awww application with `WALLPAPER_PATH` set to the
actual imported media file. This can retain an existing cursor-theme rebuild.
Output and failures are recorded in the app's XDG state directory as
`post-hook.log` and `post-hook-status.json`. A failed post-hook keeps the wallpaper
active and displays a notice in Playback settings.

When **Colors from wallpaper** is enabled, Caelestia generates the palette
from the full awww image using your scheme settings. Theme hooks still run.
Wallpaper Studio handles the awww transition and any enabled imported hook.
It leaves your Caelestia configuration unchanged.

Wallpaper Studio supports the Python CLI (`caelestia wallpaper -f`) and
suppresses its wallpaper hook only inside the adapter. Beta.7 also supports
the native Caelestia 2.0 CLI (`caelestia wallpaper set`). The native CLI reads `caelestia/config.json` and has no separate wallpaper hook to import.

Under **Settings → Carousel → Transition**, select any awww effect. **Transition
step** and **Transition duration** sliders appear directly below the style
selector. Step ranges from **1 to 100**, and duration from **0.1 to 10 seconds**.
Click either number to type a value; Enter or clicking elsewhere saves it, and
Esc cancels the edit. The **↑ / ↓** buttons add or subtract one step or one
second from the current value. Duration supports fractional seconds such as
`2.25`; dragging its slider uses 0.1-second increments. Limits also apply to
typed values and backend arguments.
The customize button also exposes duration, step, FPS, origin and Y inversion.
Wipe/wave also expose the angle. These preferences are separate from native transitions
and from the switcher's own animation. Native shader previews are disabled for
awww; apply an image to see the actual effect. Reduced motion selects `none`.

Use one monitor or mirror mode. Multi-monitor panorama is rejected before
launching because awww does not implement Wallpaper Studio's combined canvas.
Native image adjustments, positioning, zoom and playback controls are hidden for
awww images; awww uses its default crop scaling. Cursor origin uses the same
Hyprland coordinates as the imported CLI expression. Mixed-DPI cursor alignment
has not been independently certified.

Carousel selection, saved monitor assignments and restore use the selected
backend. Stop clears only outputs still displaying that application's awww
image, leaves the shared daemon running, and verifies renderer ownership before
signaling a process. A failed awww launch preserves the previous renderer.
`wallpaper-studio --import-awww` performs the same import as the GUI, and `--plan ID`
prints the actual awww argument list for an imported image.

## Library and displays

**Settings → Appearance → Library view** shows four layout previews. Selecting
one saves it independently of the theme, density and carousel layout.

| View | Browsing and application |
| --- | --- |
| Classic (default) | Click a cover to apply it and open the inspector. |
| Gallery | Browse a wide grid of covers. The bottom bar shows the selected item. |
| Cinema | Compare a large featured image with the covers below it. Short windows prioritize the grid. |
| Studio | Select from a compact list beside the preview. Narrow windows keep the list and actions. |

Gallery, Cinema and Studio keep the selected card in view when changing
layouts. In narrow windows, the star beside the Library title filters favorites.
The stars on individual covers edit carousel membership.

In Gallery, Cinema and Studio, click or use left/right to select. Use **Apply**
or Enter to start the candidate. A right click opens the inspector without
applying it. The star changes favorites. Use the monitor button for layout and
target selection. Studio also shows direct output choices when space allows.
A highlighted candidate can differ from the playing wallpaper. The large
artwork is a preview and does not start a second renderer.

Closing the UI
leaves the desktop renderer running. Clicking the already active wallpaper does
not restart rendering or trigger a transition.

In **Display**, choose panorama, mirror or one monitor. In one-monitor mode,
select an output in the map, then a wallpaper. Other outputs retain their own
renderers and assignments. The highlighted output remains the target after the
map closes with X or Esc. Assignments are stored by output name and restored
together. Panorama and mirror target the display group.

The display map supports dragging, edge snapping (hold Alt to bypass it) and
top/center/bottom alignment. Overlapping layouts cannot be saved. Physical-size
calibration compensates for different pixel densities; logical pixels are also
available. Missing panel measurements are marked as estimated. Saving a layout
preserves an XDG backup; **Save and apply** reloads the current wallpaper with
that calibration. Calibration affects panorama, while native output resolutions
and the compositor's monitor/window/cursor geometry remain unchanged.

The inspector has collapsible sections for destination, image/crop, playback and
creator properties. Drag the divider to resize the sidebar. Menus appear above
other controls and provide draggable scrollbars when needed. Binary choices use
toggles; multi-select fields retain independent selections.

## Search and navigation

The active tab is underlined. Library cards show a landscape crop, up to two
lines of title and the project type, source and available resolution. This crop
only affects the gallery. Select a card for details. The inspector labels a
Workshop thumbnail separately from a running native preview, including while
the preview starts. A thumbnail alone cannot confirm scene compatibility.

Hover over a cover or use Tab to reveal its star. Classic also offers a trash
button. A gold star stays visible on favorites. Three white bars in the lower
left mark the active wallpaper. In Cinema and Studio the large preview opens
details. While images load, their spaces remain reserved. A missing image uses
a fallback icon. Hover or focus a compact icon to see its hint.

After a favorite, reorder or view change, use **Undo** in the status bar or
settings footer, or press **Ctrl+Z** outside a text field. The latest confirmation
offers the action for seven seconds. Hover over the row or focus its buttons
to keep it available. A new message replaces it. If the same data changed
elsewhere, the app leaves the newer edit intact. Files moved to the trash
must be restored from the system trash.

**Settings → General → Reduce motion** removes animated zoom, switch travel and
page fades. The selected state, focus ring, messages and actions remain visible.
Lightweight mode also reduces motion.

Narrow filter panels place labels above the menus. Widen the panel by dragging
its right edge or scroll to the remaining filters. Hover or focus a shortened
dropdown value to see its full text.

Resolution filters are grouped by single, dual, ultrawide, triple and portrait
layouts. A group matches any of its resolutions. Individual selections follow
the selected AND/OR combination, as do other active criteria. Workshop name and
author always narrow the search. **Reset** clears filter selections.

Tab and Shift+Tab traverse visible controls. Enter and Space activate a focused
control. Use the arrow keys to navigate an open choice and Escape to dismiss it.
Releasing a pressed button outside its bounds cancels the click. Ctrl+L searches
the library using Unicode case folding. In Settings, Ctrl+F searches section
names and selected translated keywords. Escape clears this search first.
**More information** shows the version, commit, detected graphics devices,
displays, resolved font and diagnostic log path.

The grid footer offers 50, 100 or 200 results per page and navigation arrows.
The new views hide it for collections of 50 results or fewer.
Workshop has the same page-size control. Page size is independent of filters.

| Control | Action |
| --- | --- |
| Star on a cover | Add or remove a carousel favorite |
| Trash on a cover | Open the confirmation for moving a project to recoverable trash |
| Previous / Next | Apply the previous or next favorite |
| Mouse wheel / scrollbar | Scroll the current panel |
| Ctrl + mouse wheel | Resize thumbnails |
| Ctrl + L | Focus search |
| Ctrl + Z | Undo the last eligible edit while its confirmation is visible |
| Ctrl + A / C / V | Select all, copy or paste in text fields |
| Middle-button vertical drag | Scroll grids, properties, settings and menus |
| Esc | Cancel capture or close the active popup/panel |

Deleting the active wallpaper selects the first available alternative favorite,
or another library item if no favorite is available. Steam may download
subscribed projects again. The app has no permanent-delete fallback.

## Local media and library folders

Use the folder-plus button or drag files into the window to import images and
videos. A native picker requires Zenity or KDialog. Imports copy the files and
use ffprobe/FFmpeg to derive names, dimensions and thumbnails. Originals remain
untouched. Reimporting a file with the same path, size and modification time
reuses the existing import.

Accepted images: PNG, JPEG, WebP, GIF, BMP, TIFF and AVIF. Accepted video containers:
MP4, WebM, MKV, MOV, AVI and M4V. Installed FFmpeg and renderer codecs determine
actual playback. With the built-in backend, ordinary PNG and JPEG imports now
render directly, including existing imports. The app keeps the original files
and their local web pages. Animated formats, modified pages and images with
recognized orientation or color metadata still use the web renderer. Videos
use the video renderer. These imports do not require Wallpaper Engine's Steam assets. The file
picker does not import arbitrary projects or executables.

Cards distinguish Steam and Local sources. **Settings → Libraries** selects the
Workshop root (usually `steamapps/workshop/content/431960`) and local import root.
The default local root is `$XDG_DATA_HOME/wallpaper-studio/wallpapers`, or
`~/.local/share/wallpaper-studio/wallpapers`. Changing a root changes scanning and
future import destinations without moving existing files. Steam controls its
own download destination.

```sh
wallpaper-studio --import FILE...
wallpaper-studio --library-path local DIRECTORY
wallpaper-studio --library-path steam DIRECTORY
```

## Workshop

Standalone Workshop videos play directly from their downloaded folders.
Scenes, web projects and presets still require the shared assets from a
Wallpaper Engine installation in a Steam library.

Studio accepts trailing commas in scene effect files without changing the
download. Other JSON errors can still prevent a scene from starting.

Keep Steam running with an account that owns Wallpaper Engine. Catalog queries
and downloads use that client; the app does not collect passwords or cookies.
Filters, sorting, author and search text trigger queries after a short delay.
Reset also clears author, text and sorting. Download from a thumbnail or the
details panel. Downloads subscribe to the item and dependencies through Steam,
then refresh the library. Download availability does not guarantee rendering
compatibility. Workshop thumbnails are previews, not full scene rendering.

**Settings → Workshop → Mature Content** is the only switch for sensitive
and mature Workshop items. It is off by default. With it off, Wallpaper Studio
only shows items tagged **Everyone** without conflicting tags or Steam content
warnings. Unrated items are hidden too. The same check applies before requesting
previews or subscribing to items and their dependencies. Searching by ID or
author also respects this setting. A missing rating on a dependency can prevent
a download.

Changing the switch clears the results and refreshes the search from page one.
Resetting Workshop filters leaves this preference unchanged. The filter relies on
Steam metadata and cannot detect mislabeled images. It leaves existing
subscriptions and your local library untouched.

In the results grid, two wheel ticks move one row at any window width.
You can also hold the middle mouse button and drag to scroll.

## Carousel and shortcuts

Grid, River, Vertical and Wave are available from the switcher selector. Its eye
button opens an in-app animated preview. The adjacent transition selector has a
separate preview for desktop effects: crossfade, fade through black, zoom, slide,
wipe and pointer-centered iris effects. Click inside that preview to change the
iris origin. Close previews with X, Esc or an outside click.

The first shortcut press opens the switcher on the selected output's active
wallpaper; subsequent presses follow favorite order. An active nonfavorite is a
temporary starting card and is skipped on later wraps without changing favorites.
Confirming it leaves the desktop unchanged. Three white bars mark the active
wallpaper. An accent outline follows the selection. Grid supports hover
selection and click confirmation. Other layouts
allow click confirmation without moving their strips on hover.

Wave layers the covers directly over the desktop, without a tray or drop
shadows. The front cover takes the click where two covers overlap. A long
strip can show partial covers at either end. Reduced motion keeps the wave
still between selections.

The switcher reads the focused Hyprland output when it opens. During
navigation and fades it targets the rounded refresh rate, up to 240 FPS.
Without usable refresh information it targets 120 FPS. Between moves it
uses a lower rate near 60 FPS on fast displays. Lightweight mode caps it
at 45 FPS. Actual frame delivery depends on the compositor and GPU.
The desktop renderer keeps its own playback limit.

Choose **Shortcut** in the carousel toolbar or its settings and press the
combination. If the desktop intercepts the Super key, click **Super** in the
recorder and then press the remaining keys. For example, click **Super** and
press Tab to record Super+Tab. Click the button again to deselect it or press
Esc to cancel and keep the previous binding. In Settings, cancellation leaves
the shortcut page open. The Super button stays in place during recording.

On Hyprland, activation checks
conflicts, backs up configuration and manages an app-specific include/binding.
Disabling removes the managed binding; the reusable include remains. Releasing
a modifier confirms the selection by default; Esc cancels. Beside the shortcut
settings, **Keep carousel open** switches to press-once operation. It is off by
default. When enabled, release the shortcut and browse with arrows, Tab or
subsequent shortcut presses. Enter or a click applies the selected wallpaper;
Esc or an outside click cancels. Grid Up/Down moves by a row. Shift+Tab moves
backward when that combination is not itself captured by a global binding.
The persistent popup stays open until you apply or cancel, without an idle
timeout. Toggling this preference does not change or enable your global shortcut;
it takes effect the next time the carousel opens. The app respects shortcut
inhibitors. On other compositors, a manually configured `wallpaper-studio --next`
binding provides direct switching; popup integration needs separate verification.

The customization button next to each selector exposes:

- Switcher size 70–140%, zoom 105–150%, entry/exit 60–600 ms and movement
  100–900 ms. Strip layouts support inversion; Wave adds speed 0–300% and
  amplitude 0–40 px.
- Desktop transition duration 100–2500 ms (initially 700 ms), smooth/linear/ease
  curves, four slide/wipe directions and zoom intensity 5–60%.

Values save on release or selection. Reduced motion takes precedence over
switcher and desktop animation settings. Empty carousels leave the desktop
unchanged; missing or unsupported entries are skipped. Failed replacement
startup preserves the previous renderer. Concurrent changes are rejected while
a switch is in progress.

Transitions capture only the previous wallpaper framebuffer at native output
resolution. Windows and notifications are excluded. If the old renderer cannot
supply a frame, switching proceeds without a transition. Temporary captures stay
in local XDG state. Each output has a separate capture and a shared animation
start signal after renderer readiness. Mirror mode shares the normalized pointer
origin. Iris edges are antialiased and reach the farthest corner.

Native Wayland wallpapers use the background layer so shell widgets on the
bottom layer stay visible when you change wallpapers. If you use Caelestia's
desktop clock or audio visualiser, disable its own wallpaper and leave the
widgets enabled.

On Hyprland, an in-memory rule for `wallpaper-studio-background` prevents compositor
slide/fade animations from adding to the app's transition. It is reapplied at
renderer startup and does not edit compositor configuration files.

## Appearance and languages

Four themes provide 38 palettes and 16 included backgrounds. Each remembers its
palette, background and suggested font. Default offers both light and dark
palettes; 2077 and Arcade are dark;
Strawberry core is light. Fresh installations start with Default.

**Suggested Theme Fonts** selects the theme font. Enable **General Fonts** to
apply an independent font throughout the UI and switcher. Turn off the switch
to return to the theme font. An app background can be imported and reset to a
theme preset. Reduced motion stops decorative animation.
[Theme details and attribution](THEMES.md).

UI transparency ranges from 0% (opaque) to 30%. It affects interface surfaces;
text, thumbnails, Workshop images and live scenes remain opaque. Desktop
rendering is independent of this setting.

The app supports 22 locales: Italian, English, German, Spanish, French,
Portuguese, Dutch, Polish, Romanian, Swedish, Simplified/Traditional Chinese,
Japanese, Korean, Hindi, Russian, Arabic, Bengali, Indonesian, Turkish,
Vietnamese and Urdu. Coverage checks do not replace native-speaker review.
Fixed filter names follow the UI language. Creator content stays in its original
language. Raw diagnostics may contain untranslated text.
Pango/Cairo handles Unicode shaping and Fontconfig fallback, including scene
text. Required script fonts must be installed. RTL text is shaped, but panel
layouts remain left-to-right.

## Monitor selection, zoom and stopping

Open the monitor button or **Settings → Displays**. The destination dropdown lists
model, connector and resolution; the map uses numbered connector labels, with the
complete selected monitor name below it. In **Single monitor** mode, select a
monitor in the map, dropdown or live inspector before applying a wallpaper.
Panorama and mirror still target all connected outputs. Changing the selected
monitor does not apply a wallpaper by itself.

The live inspector's **Zoom** slider accepts **25–300%**. Values below 100% shrink
the image and reveal black padding outside the source. Position and zoom persist
per project and update the renderer live; Workshop thumbnails remain unchanged.

Use the **power icon** in the top right (hover: **Stop and quit**) to stop all Wallpaper Studio desktop renderers,
close previews and exit the library. The existing desktop background underneath
becomes visible again; its background service must still be running. Normal window
close keeps animated wallpapers running. `wallpaper-studio --stop` stops the desktop
renderers without opening a window. Both stop actions conditionally restore the
previous Caelestia palette, respecting later manual edits. Saved wallpapers remain
available to `--restore`; autostart and shortcuts are not changed.

Only one library window runs per XDG state directory. Another launch focuses the
existing library on Hyprland and exits, including settings and Workshop launch
commands. Renderer workers, CLI operations and the transient carousel keep their
separate lifetimes. The kernel releases the library lock even after a crash.

## Optional Caelestia integration

**Settings → Integrations → Caelestia** reveals the **Integrations** tab.
Disabling it hides the tab while preserving your choices. The login editor
has its own independent switch.

Enable **Settings → Integrations → Caelestia → Wallpaper colors** to derive shell
colors from a wallpaper. **Colour source monitor** chooses the output whose
wallpaper supplies the shared palette, independently of the currently selected
application monitor. The saved source uses the connector name; if disconnected,
the first connected output is used without replacing the saved choice. If that
output has no running wallpaper, the previous palette stays in place.

Upstream Caelestia's [Colours service](https://github.com/caelestia-dots/shell/blob/main/services/Colours.qml)
uses a singleton palette and one `scheme.json`; its per-monitor configuration does
not provide independent wallpaper-derived shell palettes (checked 2026-11-03,
including the installed shell). Wallpaper Studio therefore selects one source for
all shell bars and widgets. Fork-specific per-monitor palette APIs are not used.
The same source can be selected with `wallpaper-studio --caelestia-source DP-1`
(replace the connector with one listed by `--display-layout`).

The integration is initially disabled. Install Caelestia separately.
The optional generator needs Pillow and materialyoucolor in the Python
environment used to launch Wallpaper Studio. Preparation checks for existing modules.
It never installs packages. An explicitly configured project environment can be
used if the distribution does not package these modules.

Vibrant, Soft tones, Expressive and Faithful presets generate Material You colors
with automatic/dark/light brightness. Vibrant is the default. A light surface
tint makes the seed visible in bars and widgets. The generator supplies the
complete palette required by Caelestia Shell 2.7. Older generators can leave
the bar unchanged because the shell replaces incomplete palettes with colors
from its own wallpaper. After updating Wallpaper Studio, reselect the color
source with the command above to refresh the current wallpaper's colors.

The app samples the actual rendered frame, including crop and adjustments, and
falls back to the project thumbnail if unavailable. Updates occur on wallpaper
changes and committed adjustments, rather than every frame or beat. The palette
is global; the last wallpaper applied to the selected target wins. Only
`$XDG_STATE_HOME/caelestia/scheme.json` is published. Caelestia's static wallpaper
browser and other applications' themes are separate.

Disabling restores the previous palette only if the current file still matches
the app's last publication. Later manual changes are respected. Preparation and
generation run off the UI thread; stale results after disabling or switching
are discarded. Integration errors do not stop the renderer.

## Image, playback and media controls

Image adjustments include brightness −100…+100%, contrast/saturation 0…200%,
temperature −100…+100%, hue −180…+180°, gamma 0.25…3, vignette, rotation
−180…+180° and horizontal/vertical flip. Changes preview during dragging and
persist on release without restarting the renderer. Rotation crops to fill the
output. Panorama transforms each display separately and does not transform the
logical coordinates of interactive objects. This final framebuffer pass does
not edit Workshop files or provide an HDR color-management guarantee.

The red **Reset image** button restores neutral image adjustments without changing
position, zoom, playback or creator properties. Creator reset is separate.

Per-wallpaper playback options cover wallpaper audio, music response, mouse
interaction, parallax and particles. Both global and local switches must allow
a feature; global disable takes precedence. Enabling a feature does not add it
to projects that do not implement it. Options other than live audio can reload
the wallpaper; per-project settings follow it across display modes and switches.

On systems with more than one GPU, **Settings → Playback → Rendering GPU** picks
the device that renders wallpapers. **Automatic** keeps the system default.
The next wallpaper launch uses the selected device. A missing device reverts
to Automatic for that launch. The setting affects only the native renderer.
The compositor still presents frames on the display GPU.

Mesa drivers, including Nouveau, use `DRI_PRIME`. The NVIDIA driver uses PRIME
render offload. On a hybrid laptop this can free integrated GPU time for the
desktop while increasing dedicated GPU memory use and battery draw. With
multiple NVIDIA devices the driver chooses the offload GPU.

If an explicit selection produces a known software renderer or NVIDIA offload
returns a different vendor, Wallpaper Studio cancels the replacement and keeps
the previous wallpaper running. Check the **OpenGL renderer** line in
`${XDG_STATE_HOME:-~/.local/state}/wallpaper-studio/renderer.log` after applying
a wallpaper. Automatic preserves the inherited driver environment and allows
software rendering.

Global and local audio controls mute immediately without restarting. Web mute
covers media elements, Web Audio and iframes, including reloads and page-side
unmute attempts. Audio capture for music-reactive effects is independent of
wallpaper sound. A local mute stays effective after global audio is reenabled.

## Playback permissions

A fresh profile starts muted with audio processing, media metadata and remote
Web resources off. Choose music reactions separately from playback volume.
Existing explicit playback choices are retained. Apply the wallpaper again to
start a renderer with updated permissions. Closing the library alone keeps the
current renderer running.

Under **Settings → Playback**, allow sharing now playing information only if
you trust the scene scripts. With this enabled, a scene registering a listener
can receive MPRIS title, artist, album, playback state and timeline from compatible
players. Timelines use seconds and require a known duration. Newly initialized
scripts receive existing metadata. MPRIS does not expose a Spotify favorites
library. Creator-provided audio playlists remain separate from system metadata.

Web projects use an isolated project URL for local CSS, scripts and images.
The default content policy allows local resources, data and blob URLs.
Enabling HTTPS resources also allows secure WebSockets. The policy blocks
external frames, form submissions and plugins. Some projects relying on
`file://` access or third-party frames may no longer work. This is a browser
content policy, not an operating-system firewall. Only load trusted projects.
The login renderer does not accept Web projects.

The optional Steamworks library is loaded from the app runtime or an explicit
absolute `WALLPAPER_STUDIO_STEAM_API` path. Wallpaper Studio no longer scans other
applications for shared libraries. Use the installer's optional verified
download if you previously relied on that behavior.

## Command-line reference

```sh
wallpaper-studio --version
wallpaper-studio --build-commit      # Exact source revision for packaged builds
wallpaper-studio --list              # JSON catalog
wallpaper-studio --plan PROJECT_ID   # Renderer arguments without startup
wallpaper-studio --preview PROJECT_ID
wallpaper-studio --apply PROJECT_ID
wallpaper-studio --status
wallpaper-studio --restore
wallpaper-studio --stop
wallpaper-studio --carousel          # Ordered favorites
wallpaper-studio --favorite PROJECT_ID
wallpaper-studio --next
wallpaper-studio --previous
wallpaper-studio --shortcut SUPER+Tab
wallpaper-studio --shortcut-off
wallpaper-studio --display-layout
wallpaper-studio --display-layout-save physical top
wallpaper-studio --display-settings
```

A full preview uses a renderer window that stays open until closed. The library's
live inspector uses the desktop renderer feed instead of starting another scene.

## Platform limits

The verified environment is Arch Linux x86_64 with Hyprland. Other distributions,
compositors and drivers need testing. Raylib's portability does not make the POSIX
controller and Linux desktop engine portable as a whole. Windows/macOS are not
supported; see the [Windows assessment](WINDOWS_PORT.md). Other wallpaper renderers
on the same outputs may overlap surfaces or consume resources concurrently.
Wallpaper Studio does not terminate unrelated applications.

### Switcher colors

Use the customize button next to the switcher layout to select **Color palette**.
Choose from 20 Default colors, including 10 light and 10 dark palettes. The four
layouts use the same plain style; there is no switcher Theme control or themed
artwork. The eye button previews the real popup's colors and layout. The
tray keeps its saved palette when the main theme changes. The thin selection
outline follows the main theme's accent, adjusted for contrast when needed.

## Interface language and diagnostics

The interface supports 22 languages. Labels, fixed Workshop filter tags, stored
notifications and application error summaries follow the selected language.
Changing language also updates an already-visible Steam error without retrying
the operation. Workshop query identifiers remain unchanged internally.

Native Steam, operating-system and renderer diagnostics may contain arbitrary
text. The interface shows a localized summary and the location of
`$XDG_STATE_HOME/wallpaper-studio/diagnostics.log` (normally under `~/.local/state`).
The log retains the original technical message for troubleshooting. Project
titles, author names, descriptions, unknown creator tags, font family names and
named theme/palette artwork remain original content. CLI help and developer logs
are technical output rather than translated interface content.

## Monitor reconnection and fullscreen pause

The native Wayland renderer can restore its surface after a requested connector
is removed and reappears, including monitors that report a disconnect in standby.
The same renderer process resumes; controller process liveness alone does not
prove that an output is currently displaying frames.

On Hyprland, fullscreen pause considers visible workspaces on the renderer's
outputs. Hidden workspaces and unrelated monitors do not pause that renderer.
For a renderer spanning several outputs, all its outputs must be covered.
The active-window policy and application exclusions still apply. Other
compositors retain the generic fullscreen detector behavior.

## Optional native login screen

Under **Settings → Integrations**, enable **Login screen** to reveal its own tab.
When prompted, use **Install greetd and greetd-agreety** to add the authentication
service and text fallback. Approve the package manager dialog. This leaves the
current login service unchanged until you choose **Apply at next boot**.
The workspace has two tabs: **Wallpapers**, combining the supported-first library,
monitor preview and the shared library image inspector; and **Login UI editor**, with Clock,
Date and Login UI widgets. Single mode exposes monitor tabs to assign different
wallpapers. **Copy settings from Library** imports desktop edits for the selected
wallpaper into the separate login draft. Unsupported entries appear at the end
with individual reasons.

Open **Login UI display** at the top of either tab's right panel. Choose the
monitor by number, connector and model or select **All displays**. The clock,
date and form move together, independently of wallpaper assignments. The greeter
[checks for sleeping or late displays](LOGIN_SCREEN.md#display-startup) for
up to three seconds. If the selected display is unavailable, the form can
appear on another awake display for this login. Check the
selection after moving cables. Use **Live preview** before **Apply at next boot**.

The editor supports an optional magnetic grid, independent widget fonts, colours,
text effects and backgrounds. The clock is digital, with 12/24-hour format and
optional seconds. X/Y widget sliders show monitor pixels. Welcome and time-based greetings belong to the
Login UI widget, alongside editable labels and field/button/password styling.
Search and filters follow the same rules as Library. Visual colour pickers include
numeric RGB entry and a screen eyedropper (optional Hyprpicker on Wayland).
**Suggest colors** changes only colors, with an Undo action; opacity, layout and
effects remain unchanged. The old palette/light switches are retired. Appearance
uses collapsible text, effects, background, field and sign-in button sections.
The button has an independently editable label and text effect.

Save **UI presets** in the editor, or **Complete presets** in Wallpapers to include
wallpaper assignments and image edits. Name a new preset to Save, or Update an
existing name; Load restores it into the draft. The folder button opens the JSON
collection under `~/.config/wallpaper-studio/login-presets`. Presets do not include
assets or enable the feature. Reset controls sit below Grid/Snap.
Reset a widget or the entire UI while preserving wallpaper/display settings; a
backup of the previous draft is saved. Preferences save automatically without
changing the desktop wallpaper.

Cards use library posters. The editor asynchronously caches a native scene frame
at its source aspect ratio. Live preview renders the actual scene and accepts
dummy input to try password animations. Never enter your actual password.
The preview does not lock the screen, authenticate, start a session or save input.
Esc dismisses the session dropdown before closing the preview.

**Apply at next boot** copies the selected project, dependencies, engine assets,
font, profile and runtime into a standalone system bundle. Administrator
authentication is required. It enables the greetd service for the next boot and
does not terminate the current desktop. Reapply after changing the draft to update
the published login; the last successfully published version remains active.
Disabling the feature after system publication requests administrator authentication
to restore the original display-manager configuration, then hides the editor.
Cancelling authentication leaves the current installation and settings intact.

Read [Login screen](LOGIN_SCREEN.md) for prerequisites, recovery and test limits.
This replaces the retired SDDM preview integration. Existing SDDM system packages
and historical user settings are retained for recovery.
