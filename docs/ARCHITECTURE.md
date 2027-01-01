# Architecture

Local images can select awww through `wallpaper_backend`. The controller resolves
the imported media file, builds an argument vector without shell interpolation,
and launches the same executable in `--awww-render` session mode. This session
reports readiness only after `awww img` succeeds and exits when its outputs no
longer display its image. PID, start-time and executable ownership checks remain
the same as for native renderers. Handoff does not terminate the shared daemon.
Explicit Stop clears only matching, owned output assignments. Native renderer
handoff clears the previous owned awww assignment after readiness.

The Caelestia hook importer accepts a restricted awww command grammar and stores
its optional trailing shell hook separately. Import and migration both leave it
disabled. The user must enable the reviewed command before it runs through a shell, with the media path passed as a positional argument. Native
previews, videos and Workshop projects retain the embedded engine path.

For awww images, `caelestia_cli.py` passes the full media file to Caelestia.
With the legacy Python module it calls `set_wallpaper` and omits the wallpaper
`postHook` from an in-memory config copy. Without the module it runs the native
Caelestia 2 command `caelestia wallpaper set` and reads the XDG state file
`caelestia/scheme.json` only after a successful exit. Caelestia 2.0 has no
separate wallpaper hook. Both paths preserve theme hooks and redirect their
output to the integration log so the app receives only the scheme JSON.
The previous custom palette generator remains for native scene/video artwork.

Wallpaper Studio builds one application executable with a raylib UI and a C++
controller exposed through a C API. Its `--render` mode links the native engine
library directly. Rendering runs in a separate instance of the same executable,
so the UI can close while the wallpaper continues.

## Components

| Component | Responsibility |
| --- | --- |
| `catalog`, `project_source`, `project_properties` | Steam/local discovery, preset dependencies and persistent creator properties |
| `workshop` | Serialized Steam UGC worker, manual callbacks and bounded, cancellable HTTPS thumbnail transfers |
| `preferences`, controller | XDG settings, locks, profiles, assignments and process lifecycle |
| `popup`, selector UI | Four animated thumbnail layouts and favorite navigation |
| `library_views`, `library_query` | Separate candidate and current wallpaper, cached catalog filters and Unicode matching |
| `control_input`, `settings_navigation`, `settings_ui` | Mouse release, keyboard focus, translated section search and deferred overlay menus |
| `shaped_text`, `i18n` | Pango/Cairo shaping, bounded text cache, Fontconfig fallback and 22 locales |
| `local_library.hpp` | Staged media imports and metadata/thumbnail generation |
| `caelestia_integration.hpp` | Optional asynchronous palette generation and conditional restoration |
| `Transition.h` and engine patches | Output composition, image tuning and renderer handoff |
| `build-manifest.json`, `patches/` | Upstream pins, ordered patches and reproducibility metadata |

Workshop previews are static images. Remote project code is not executed before
download/import. Build outputs, captures and runtime data stay in `local/` or XDG
directories. [Test results](../tests/RESULTS.md) describe the verified scope.

## Controller and process lifecycle

`running.json` records PID, start time and executable identity. In one-monitor
mode, `outputs` maps each output to an independent renderer, and a change replaces
only that output. A global change replaces the whole group. The controller starts
a replacement and waits for readiness before retiring the previous renderer.
Startup failure preserves the old wallpaper. Concurrent operations are locked.

A renderer keeps running when its output disappears, for example when a monitor
reports a disconnect in standby. It releases the layer surface when the output
global is removed and recreates it when an output with the same connector name
returns, so `running.json` stays valid without a controller restart.

The controller refreshes current-process information after output discovery.
Selecting an already active project is a no-op; property changes requiring reload
explicitly request a forced start. Before signaling any process, its identity
must match the recorded PID/start/executable.

Desktop renderers (`--render` with `--layer background` and `--awww-render`)
move themselves into a transient systemd user scope under `app.slice` before
initializing graphics or writing readiness files, using `libsystemd.so.0` when
a user systemd manager is reachable. Closing a terminal, installer, or caller
scope therefore does not terminate the active wallpaper, while previews and
non-systemd environments keep the `POSIX_SPAWN_SETSID` path.

## Transition capture and handoff

The inspector requests reduced frames through `request.json` and receives
`frame-OUTPUT.bin`; `frame.bin` remains a compatibility alias. Desktop transitions
instead use `transition-request.json` with a session token, project path and
output. The renderer writes an immutable native-resolution
`snapshot-TOKEN-OUTPUT.bin`. Inspector traffic cannot overwrite it, and another
output in the same process cannot answer for it. Magic, PID, dimensions and
payload length are validated. Cleanup removes only files for the current token.

The new renderer shows the previous snapshot while awaiting readiness and
handoff. After recording the new state and retiring the old renderer, the
controller publishes a shared monotonic timestamp in `start.json`. Each output
uses it for animation timing after three ready frames. An unreadable gate has a
five-second wait limit. Direct `--render` calls without a start file retain
standalone timing. If a previous frame is unavailable, switching has no transition.

Mirror mode shares the normalized pointer position of the output containing the
cursor. Panorama and one-monitor mode use output-relative coordinates. Captures
contain wallpaper framebuffers only, rather than compositor windows.

## OpenGL composition and image tuning

`Transition.h` resolves the current framebuffer into an RGBA8 FBO and combines it
with the previous snapshot. Render targets use bottom-up coordinates; snapshots
use top-down coordinates. Textures use clamp-to-edge and zoom sampling stays
inside the source rectangle. The GL guard restores read/draw framebuffer,
viewport, program, VAO, texture state, unpack alignment, color mask, culling,
stencil and modified enables.

The shared shader applies image adjustments to the new frame. The previous
snapshot already contains its own tuning. Profiles at
`wallpaper_profiles.json[path].image` store brightness, contrast, saturation, hue,
temperature, gamma, vignette, rotation and flips. Rotation adapts crop to fill the
output. Panorama transforms each output separately; scene interaction coordinates
are independent of this final image transform.

Atomic live files contain the project path and image or position payload. The
renderer accepts recent live values for two seconds, then returns to persisted
values, with reads limited to once per 40 ms. `studio_adjust_reset` updates the
image subobject under `ControllerLock` in one write and publishes a live message.
A full reset uses an empty image object, interpreted as neutral values; selective
reset removes only advanced keys. Position, zoom, playback and creator properties
remain separate.

`transition_duration`, `transition_direction`, `transition_curve` and
`transition_zoom` travel in output configuration and preview uniforms. Iris radius
is `length(max(origin, 1-origin) * aspect)`, reaching the farthest corner.
`fwidth`/`smoothstep` antialias the edge; endpoints return the exact old/new image.
Opt-in traces include RGBA samples, snapshot comparisons, timing and frame counts.

## Compositor isolation

On Hyprland, `desktop_surface.hpp` registers a named Lua runtime layer rule using
`hyprctl eval` before `app.setup()`. It matches only
`wallpaper-studio-background` and sets `no_anim=true`, preventing compositor slide/fade
from adding to application effects. A global handle prevents duplicates. After a
configuration reload, the next renderer startup recreates it. Sessions without
`HYPRLAND_INSTANCE_SIGNATURE` skip this step. Popup animation remains separate.
No desktop configuration file is edited.

Native framebuffer tests cannot detect compositor-added transforms. Desktop
pixel regression is therefore separate from shader and readiness checks.

## UI composition, fonts and menus

The UI composes in RGBA when transparency is needed. `window_transparency` (0–30)
affects interface surfaces while media and text remain opaque. Final presentation
uses premultiplied alpha. `window_opacity` remains an inverse legacy key.

Pango/Cairo shapes ASCII and Unicode with grayscale antialiasing and light
hinting. The LRU cache holds 1,024 labels. Texture creation and destruction happen
after flushing queued raylib draws; CPU measurement does not create textures.
FreeType remains for branding and font previews. Fontconfig registers bundled
families within the process. Icons use a 3× atlas with padding and mipmaps;
filled geometry avoids unscalable one-pixel OpenGL outlines.

Menus draw after other fields and defer selection until drawing finishes. Their
overlays block input to covered controls. `Choice` uses `ToggleChoice` for exactly
two alternatives; `BoolChoice`, switches and creator booleans share toggle
components. Two nonboolean options preserve their original value/index. Creator
labels are copied before drawing because the C API reuses a static buffer.
Two-value multi-select fields retain independent toggles. Larger sets use menus.

The translation catalog uses Italian lookup keys and translated values for the
other 21 locales. These are internal identifiers, separate from the English
repository documentation. RTL text is shaped, but panels remain left-to-right.
Backend diagnostics and creator content are not fully localized.

## Catalog, filters and imports

Resolution groups match with an internal OR and then combine with other criteria
using AND/OR. Workshop AND uses `AddRequiredTagGroup` plus individual tags; OR uses
a flattened list. UI pages of 50/100/200 use 1/2/4 Steam queries of 50. Sequential
cursor navigation can exceed numbered-query limits; cursors are cached for up to
64 queries. Filtered author searches scan author pages and count locally, with
the historical 1,000-page author limit.

`local_library.hpp` uses argv-based subprocesses for ffprobe/FFmpeg. It validates
extensions and dimensions, copies to hidden staging, generates metadata and a
thumbnail, then publishes with rename. Scans ignore staging. Import identity
hashes canonical path, size and modification time. Images retain a managed web page
with `object-fit: cover` for compatibility. The engine can display a PNG or
JPEG directly if the import markers, filename and original wrapper match.
Animated PNG, recognized EXIF or ICC metadata and declared dimensions over
64 megapixels or 16,384 pixels per side select the web path. Videos use mpv.
The renderer skips unchanged presentations for native stills and video,
tracking the source revision, placement and output geometry per viewport.
Transitions and capture requests still trigger composition. An app-managed
empty asset directory permits local media without Steam assets. Manually placed
scene projects may still need upstream assets.

Catalog metadata includes `studio_origin`, `studio_media_kind`, `studio_width` and
`studio_height`; without markers, projects under the local root are classified as
local. Custom roots replace defaults without migrating files. Pickers, copies
and scans run asynchronously. Catalog replacement happens on the UI thread after
thumbnail workers finish.

## Switcher and themes

Switcher navigation follows `carousel.json`, starting from the selected output's
active wallpaper. A nonfavorite active item is a temporary anchor shown on opening
and skipped on subsequent wraps. Confirmation of the active item is a no-op.
Mouse input uses the actual drawn rectangles, including offsets and enlarged
layers. Grid hover changes selection; strips keep geometry stable until click.
The active dot is shared by cards and selector.

Switcher preferences use explicit percent, pixel and millisecond units.
`popup_frame_scaled` reserves room for maximum zoom and Wave amplitude without
growing the surface on each advance. The in-app demo uses `PopupImages` and the
same rounded shader without starting another process.

The current theme catalog provides four designs, 38 palettes and 16 native
backgrounds. Suggested fonts are remembered per theme; General Fonts is an
independent opt-in override. Historical collection/migration markers preserve
older preferences. Native shaders and drawings implement effects; external theme
CSS and reference-image assets are not executed or bundled.

## Playback and media

Profiles store audio, music reaction, mouse, parallax and particles separately.
Global disables take precedence over local enables. Live audio gates are reread
every 100 ms; CEF host mute is applied before its message loop, including when
visual rendering is paused. MPV updates volume on changes and SDL uses the same
live volume policy. Audio capture for reactive effects is independent of mute.
Other playback changes can reload the project.

After explicit opt-in, MPRIS metadata and timelines are forwarded to scene scripts, including those
initialized after metadata arrives. Timeline units are converted to seconds and
require a known duration. Creator audio playlists are separate from system media.

## Optional Caelestia palette generation

`caelestia_palette.py` selects one of four Material You generators. `--prepare`
requires existing materialyoucolor and Pillow modules and performs no installation. Presets are registered in the data directory;
the shell is installed separately.

The controller requests a fresh frame from its own verified renderer, writes a
temporary PPM and removes it after generation. If unavailable, it uses the project
thumbnail. Surface/background roles get a restrained seed tint. Caelestia Shell
2.7 validates all 95 roles before accepting the palette. The generator adds
British-spelling aliases for Material palette keys, semantic colors, named
accents, terminal colors and KDE roles. Native Caelestia uses the preset as
the dynamic scheme's `flavour`. When the legacy Python module is present,
the generator keeps `flavour: default` with a separate `variant`. This path
does not populate the static wallpaper browser or change Caelestia package files.

Before publishing `scheme.json`, the callback rechecks enablement, active project,
variant and brightness mode under `ControllerLock`. Late results are discarded
or regenerated. Generation runs off the UI thread and errors are independent of
renderer status. Disabling restores the previous palette only when the current
file still matches the app's last publication. Palette state is global and sampled
after transitions or committed adjustments, rather than continuously per frame.

## Switcher layout and colors

`switcher_palette` is scoped to the 20 Default palettes and independent of the
UI's `ui_design` and `ui_theme`. Default offers 10 light and 10 dark palettes;
the palette's mode is used consistently by settings, the live UI and the popup.
Existing numeric palette IDs remain stable, with new entries appended.

Wave draws visible slots once, from the outside toward the center, at
80% of the tile width. When two cards exchange depth, their facing edges
recede until the two rims meet. The focus changes sides at that point.
Mouse input follows reverse paint order using the inset card bounds clipped
to the panel. Reduced motion freezes the wave and snaps to the selected slot.

The selection rim uses the main UI accent with a contrast adjustment cached
by UI and tray palette. The renderer scopes a fixed Default override to popup rendering and restores
the UI palette after each preview. Preview and popup omit card shadows.
Only Grid, River and Vertical draw the tray.
`switcher_theme` and `switcher_palette_<design>` have been retired. Migration
maps old themed accents to the nearest Default accent in the same light/dark
mode; existing Default selections remain unchanged. Font selection and reduced
motion remain shared preferences. UI themes themselves remain available.

## Localization boundaries

`translations.json` contains canonical Italian keys and 21 translated locale
columns. The generator validates cells and printf placeholders and embeds
`ui_messages.json` alongside the catalog. That registry maps owned diagnostic
prefixes to localized user-facing summaries; dynamic OS/Steam details are logged
locally instead of being concatenated into translated UI text.

Workers retain their original results. The C application boundary translates
Workshop failures, download errors, integration status and catalog/controller
failures at display time. Notifications retain their canonical text or single
argument template, allowing language changes without freezing the prior locale.
Fixed Steam taxonomy labels have a separate display mapping; query tags and
creator metadata are never rewritten.

The source audit covers C, C++ and headers, direct UI labels, conditional keys,
formatted notices, dynamic label tables and owned diagnostic prefixes. Tests also
verify all 22 catalog columns, stable string lifetimes, live language changes and
font coverage. A fake Steamworks component reproduces initialization errors in a
hidden native UI; framebuffer captures avoid desktop occlusion and focus changes.

## Optional native login screen

`login_config` owns a validated, versioned document separate from desktop profiles.
`login_canvas` rasterizes widgets using Cairo/Pango. The launcher caches these
textures and shares the catalog thumbnails. A bounded hidden native renderer
captures a neutral still for the selected source; the cache key includes saved
creator properties. Once cached, image/placement edits use the preview shader
without reloading the scene. No Qt renderer is involved. Draft writes are
debounced. Real
previews are asynchronous, bounded and owned by verified PID/start-time/executable
identity; failed replacements leave the previous preview and desktop intact.
An explicit owner identity is polled by the engine, avoiding Linux parent-death
signals tied to the lifetime of a temporary launch thread.

The ordered native-login engine patch exposes weak application hooks for drawing
and input. Normal desktop rendering has no login behavior. Login mode composites
one cached premultiplied widget texture per output directly onto the engine's
framebuffer, refreshing on input, resize, caret blink, short input animation or
minute changes. Independent outputs use separate materialized projects, creator
properties and cached image/placement values within the same renderer process. Scenes and mpv media
retain their normal native render path; there is no continuous CPU frame-file
transport. Output geometry reuses the desktop canvas/layout implementation.

`login_auth` implements the length-prefixed greetd protocol over a private Unix
socket, asynchronously handling arbitrary secret/visible/informational PAM prompts.
Only authenticated sessions can start. Desktop commands come from installed
Wayland session descriptors. Remembered state contains username and session ID;
passwords are never written to settings or logs. Live preview accepts transient test input through the same field renderer but
never constructs an Auth object or persists input. Session dropdown geometry is
shared by drawing and hit-testing. Version 3 documents retain three widgets,
per-widget style/font records and editor-only grid/snap settings. Native clocks
refresh once per second only when seconds are requested; other canvases keep the
minute/input cache. Publication includes each selected widget font. Retired clock
styles migrate to digital without changing format/seconds preferences. The login
library calls the same filter, adjustment and placement controls as Library, with
an explicit backend route that preserves desktop profiles. Login resolution
variants also remain independent. An explicit shader sample (at most 64×64) of the UI monitor's edited
wallpaper region feeds the native histogram/contrast suggestion in `login_colors.inc`.
Only whitelisted color fields change; undo stores a color-only snapshot. Schema 3
migration drops retired palette/light flags without altering current widget styles.
`login_presets.inc` serializes whitelisted UI or complete-scene settings to named
JSON collections, backs up updates/loads and validates all referenced wallpapers
before applying a complete preset. Authentication/activation/runtime fields are excluded.
HSV/RGB pickers, including numeric RGB and the optional nonblocking Hyprpicker
adapter, are shared with creator properties. Eyedropper results remain bound to
the originating picker; cancellation never applies a color. PID/start/executable
identity is verified before stopping the helper. UI reset backs up the draft first.

The desktop helper exports a user-owned draft. Only the separately provisioned,
administrator-owned `login_deploy.py` can publish the reviewed bundle. Its
runtime allowlist is installed separately using the trusted release. Privileged copying uses no-follow directory descriptors and hashes the
bytes actually copied. Config/service aliases have rollback snapshots. Missing optional GNOME Keyring
PAM hooks are added when its module is installed; rollback snapshots include the
original PAM file and detect external modifications. Activation
uses `systemctl enable --force`, never `--now`. `login_session.py` supervises a
private Hyprland compositor through `start-hyprland`, native background fallback and terminal agreety
fallback. Startup has a deadline. See [Login screen](LOGIN_SCREEN.md) and the
[customization report](LOGIN_CUSTOMIZATION_TEST_RESULTS.md) for current boundaries.

## Beta version identity and imported login profiles

`build-manifest.json` stores the complete pre-1.0 beta version. CMake derives its
numeric project version from that string but embeds the full beta identity in
`wallpaper-studio --version`. Both packagers use `release_version.py`; the download
helper pins the matching GitHub prerelease. A release identity check prevents the
binary/helper/docs from drifting apart.

`login_library_copy.inc` snapshots desktop creator options in `project_profiles`
and copies image edits into the selected login image/output. Complete presets
retain this snapshot; UI-only presets leave it untouched. Still capture and full
native preparation read the same snapshot. Existing drafts keep the older Library
fallback until an explicit import occurs.

`login_motion.hpp` retains per-character animation timestamps, not a second
password copy. Focus, caret and menu/keyboard fades share the native canvas;
animation-only frames redraw/upload their affected region. Newly enabled Astronaut
Welcome text grows into a usable slot above clock/date, including old personal
presets whose hidden header slot was only one pixel tall.
