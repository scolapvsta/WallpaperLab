# Verification results

These are recorded outcomes for the versions named below. Historical tests were
not rerun merely to edit this document. The public summary retains technical
results and limitations while omitting workstation session notes and local
wallpaper choices. Logs, screenshots, generated fixtures and library assets stay
outside Git under `local/` or isolated XDG directories.

## Current beta baseline

The current source version is **0.34.0-beta.7**. Earlier 1.x–2.x labels below identify
historical development snapshots, not stable support guarantees. Current scope,
known issues and release criteria are tracked in [beta status](../docs/STATUS.md).

## Scene effect files with trailing commas

The new scene-parser case reproduced the failure on the unpatched engine.
With the fix, all 36 Release CTest cases passed on Arch Linux. The test
checks nested trailing commas, escaped quotes and backslashes, literal
commas inside strings, and rejection of missing values and separators.

On an isolated 1920×1080 Wayland display, the same unmodified Workshop
package failed at the end of a dependency array before the patch and
rendered with it. The scene responded to a test signal on a virtual audio
output. Native preview, scene replacement and keeping the previous renderer
after a failed launch also passed.

## Wallpaper Studio 0.34.0-beta.7

Release commit `dee0e77` passed all 36 local Release CTest cases on Arch
Linux with no skips, including the Workshop filter, standalone video launch
plans, login configuration and Caelestia CLI parity. The library input and Wave
motion tests passed on isolated displays. The translation audit covered 22 locales.

- The installer verified 295 payload files. Adding an unexpected file to a
  disposable copy caused rejection. The source archive contained 12,485 entries.
  All 42 patch hashes matched and 206 patched file comparisons passed after
  applying the series without Git.
- Offline installs used the host package database. Clean install, upgrade from
  a broken private mpv, backup, preference preservation, dependency resolution
  and removal passed. Headless Sway also verified active renderer handoff and
  rollback after a deliberately failed upgrade. The test compositor required
  an updated wlroots build for libdisplay-info.so.4.
- The packaged runtime passed the simulated Workshop toggle test (1, 10, 1
  visible items), video and scene readiness, web resource policy and login
  editor checks with three image sizes and a video. No live authentication,
  system login deployment or reboot was performed.
- The web audio test initially measured an unmuted signal below its threshold
  on the desktop audio server. The unchanged test passed on an isolated
  PipeWire server with no physical audio devices. Muted states measured zero
  and both unmuted measurements exceeded 0.087 RMS. Desktop audio levels
  remain unverified.
- A managed desktop upgrade from beta.6 retained settings, shortcuts and the
  previous runtime. Both Hyprland outputs kept their wallpaper. The installed
  executable matched the tested package. The existing Steamworks library
  was verified against its pinned digest and reused.
- All seven public prerelease downloads matched the local files by SHA-256.
  The downloaded installer passed `--check` and the published helper matched
  the tracked script. These checks cover file integrity, not publisher identity.

## Workshop content settings after 0.34.0-beta.6

Source revision `398b642` passed all 36 Release CTest cases on Arch Linux,
including catalog, process lifecycle and the new offline Workshop test. The
translation audit covered 22 locales. The published installer was unchanged.

- The simulated Steam API ignored exclusions. Before the fix the app requested
  preview URLs for all ten items. With the default settings it now requests only
  the one unambiguous Everyone preview. Cases include conflicting labels, a
  Steam content warning on an Everyone item, and missing classification.
- Verified direct IDs, links, author search, malformed preferences, attempted
  query overrides, and blocked subscriptions including a restricted dependency.
- On an isolated Xvfb display, pointer input toggled the single Workshop setting.
  The result count went from 1 to 10 and back to 1 without restarting. Repeated
  on the installed executable. The graphical harness requires the executable
  path for process identity checks. The installed launcher passed the CLI test.
- A read-only Steam search returned 50 Everyone items and a direct lookup
  returned one. No real subscription was made. These checks cover metadata
  filtering and do not establish the accuracy of creator ratings.

## Standalone Workshop video playback

- Reproduced the missing-assets error on an already downloaded 4K MP4.
  With an isolated home and no Wallpaper Engine installation, the patched
  controller applied the original video to a private 1280 × 720 Sway output.
  The renderer reached readiness, submitted frames and stopped cleanly.
  The test used a simulated Hyprland monitor query and muted audio.
- Offline launch-plan checks covered a missing video file, a standalone
  video, a dependent preset, a web project and a scene. A scene still
  required the Steam assets directory. Login configuration used a video
  fixture on a second output. No login service was installed or activated.

## Arch library upgrades after 0.34.0-beta.6

Tested source revision `6933cb2` on Arch Linux. All 35 Release CTest cases
passed without skips. The local test installer was built without extracted
dependency libraries. The published beta.6 installer was unchanged.

- A previous private build exited with status 127 after libdisplay-info
  changed from SONAME 3 to 4. The new installer read its status using
  Arch's mpv. A compiled fixture also covered the old `lib` and `deps` paths.
- Verified the public beta.6 archive already requires system mpv, GLFW and
  GLEW. Its normal integrity and dependency check passed. A simulated broken
  private copy blocked its upgrade, then passed with the new installer.
- In isolated profiles, the new installer passed clean install, upgrade,
  backup, preference preservation, dependency resolution and uninstall.
  Headless Sway also passed active renderer replacement and rollback after
  a deliberately failed upgrade. Steam network checks were disabled.
- An isolated developer install and its login manifest contained only kissfft
  in the private library directory. Both active executables resolved system
  mpv, GLFW and GLEW without missing libraries or unresolved symbols.
- The deployed greeter rendered a preview under Xvfb. Three image sizes and
  one video passed the packaged login editor checks. A missing shared library
  triggered the supervisor's text login path with the final exec mocked.
  No live authentication, display manager restart or reboot was performed.

## Native Caelestia CLI support after 0.34.0-beta.6

- Reproduced a skipped parity test and a missing Python module error in the
  adapter with Caelestia CLI 2.0.0. All 35 Release CTest cases then passed
  with no skips. A separate check without the CLI returned skip code 77.
- Compared the direct CLI and the adapter in separate temporary homes with
  desktop theme targets disabled. The build and locally installed adapters
  matched the complete scheme for smart `dynamic` and fixed `dynamic-hard`
  with `fidelity`. Both preserved the config, recorded the image path and
  ran the theme hook once. A missing image failed without emitting stale JSON.
- The legacy Python CLI was unavailable for this run. The published beta.6
  installer was unchanged.

## Wallpaper Studio migration — 0.34.0-beta.6

- Rebuilt the patched engine and selector. All 35 CTest cases passed in
  Release and in the application ASan/UBSan build with leak detection off.
  This includes catalog, GIF timing, lifecycle, preset and release checks.
  The engine and its external libraries were outside sanitizer coverage.
- Verified all 41 patch hashes against their pinned sources and checked
  translation coverage in 22 locales. The shortcut fixture tested previous
  managed bindings, inactive and edited entries, backups and reload failure.
- Reproduced a selector configuration directory escaping the requested XDG
  root. The same check passed after the fix in all 12 isolated Xvfb gallery
  cases. The native input suite and four Wave motion cases passed. Inspected
  the new mark and longer wordmark in the 2077 header.
- Audited the full source export from the release tag. All 12,482 archive
  entries passed the path checks. Applying the patch series independently
  yielded 205 matching file comparisons against the built tree.
- Tested the beta.5 installer to both Studio installers in disposable profiles
  with simulated monitor, package and awww commands. Failed restore preserved
  the running process. Successful replacement retained the imported image.
  Verified the menu, alias, startup backup, uninstall and reinstall.
- Tested the final Arch installer offline with extracted dependency libraries
  and package query stubs. A private headless Sway session exercised active
  renderer replacement and failed upgrade rollback. The installed binary
  matched the release commit and passed all 50 gallery cases, rotating
  through 38 palettes, 22 locales and 35 font choices. Hidden renderer checks
  covered video, scenes and offline web resources under both network policies.
- Verified a live two-output Hyprland upgrade using the release runtime plus
  the host's separately verified local dependencies. Both outputs retained
  the same wallpaper. The profile settings, favorites, presets and Steamworks
  library were unchanged. Checked the menu icon, managed startup files and
  existing Super+Tab binding. Login deployment and recovery used fixtures
  only. No reboot, sign-in test or new performance measurement was performed.
- Downloaded all seven public assets and compared them with the tested
  files. Verified the six SHA-256 entries and versioned download links.

## Workshop wheel scrolling

- On a private Wayland display with 192 Workshop results, five wheel ticks
  moved 2½ rows whether sent together or 120 ms apart. At 3400 × 1350,
  this was 673 px in both cases. Before the fix, the same burst moved
  64 px and spaced ticks moved 320 px. Repeated at 1520 × 900, including
  reverse scrolling and the top boundary. A 240 px middle drag still
  moved the grid 320 px.
- The new Xvfb check failed on the original build and passed after the
  fix. Three rapid ticks moved the Studio list 240 px in each direction.
  The remaining library input checks and all four Wave motion cases passed.

## Performance checks

The 0.34.0-beta.5 build was compared with beta.4 on the same
Ryzen 7 7700X and RTX 5070, using private headless Sway sessions at 1920 × 1080.
The desktop renderer kept running. These are warm samples from one machine.
CPU percentages refer to one logical core. Protocol traces count submitted
buffers and cannot tell when a physical monitor displayed them.

### Selector

| Workload | beta.4 | beta.5 |
| --- | ---: | ---: |
| Idle library, 144 Hz, median CPU in two runs | 46.82%, 46.84% | 3.90%, 3.89% |
| Idle library, 144 Hz, EGL submissions/s | 826 | 29.2 |
| Simple UI, 144 Hz, EGL submissions/s | 929 | 12.0 |
| Horizontal River, 2,048 favorites, mean host CPU | 17.5% | 9.1% |
| Repeated command to popup state, 144 Hz, median | 64.0 ms | 26.7 ms |
| Repeated command to popup state, 240 Hz, median | 59.2 ms | 22.7 ms |

The library showed 100 synthetic entries with static covers, design 2 and
theme 3. CPU sampling lasted five seconds after three seconds of warmup.
Separate Wayland traces used the last five seconds of buffer timestamps.
At 60 and 240 Hz, beta.5 also submitted 29.2 buffers/s in normal mode and
12.0 in simple mode. The [visible idle regression](selector_idle_benchmark.py)
uses a different theme and checks both redraws and timer progress.

All four layouts reached all 25 steps in separate five-second bursts with
2,048 favorites at 144 Hz. That is one complete run per layout. The latency
probe used five Wave covers, 132% zoom, 350 ms motion and 40 repeat commands
per rate through the installed beta.4 launcher and a staged beta.5 launcher.
At 144 Hz the median time to the event file fell from 51.2 to 16.0 ms.
This excludes cold opening, physical input and scan-out. The first step
still uses the application. Repeat and release can use the helper only
while a host owns the matching session.

### Built-in renderer

* **Imported PNG.** Two visits to the same 1080p image before and after a
  switch used 10 processes each in beta.4 and one each in beta.5. Median
  proportional memory across each process tree fell from 646 and 607 MiB
  to 158 and 198 MiB. All observed processes exited. The
  [graphics test](native_image_graphics.py) checked PNG transparency,
  JPEG, transforms, snapshots and original files at 100%, 75% or 50% scale.
* **Six PNG changes.** At a 60 fps cap, median command return fell from
  858 to 626 ms and observed completion from 1,565 to 1,332 ms. Each new
  700 ms fade produced 43 frames and the previous renderer retired.
* **Video.** A synthetic 1080p H.264 clip at 24 fps with NVDEC and a 60 fps
  cap submitted 299 buffers in each five-second baseline and 120 in each
  repeat. The driver still checks for updates at the cap. The
  [cadence test](video_cadence_graphics.py) also covered two virtual outputs,
  slow playback, resize, capture and transitions. This does not measure power.
* **Scene.** Four particle objects that failed shader compilation in beta.4
  loaded again. Five NVIDIA C7050 warnings remain. The
  [shader test](particle_shader_test.cpp) checks the conditional sampler and
  overrides. Depth-enabled visual fidelity still needs a reference comparison.
  At 60 fps, median framebuffer allocation for the repaired scene was
  827 MiB at 100% scale and 597 MiB at 75% in single untraced runs.

Release and ASan/UBSan builds each passed 35 CTest cases, Wave motion and
library input checks under Xvfb. Leak detection was disabled and prebuilt
libraries were outside sanitizer coverage. The installer tests cover both
launcher formats. Physical Hyprland timing, low-end GPUs, real audio and
long-session memory behavior remain unverified in this pass.

### Beta.5 release checks

The [tested commit](https://github.com/scolapvsta/WallpaperStudio/commit/1f2a95953738ec5af11003a181327989c9b37946)
passed [CI](https://github.com/scolapvsta/WallpaperStudio/actions/runs/52183296176).
The packaged build ran on a two-monitor Hyprland desktop. The existing
wallpaper appeared on both outputs after the upgrade. The launcher, menu
entry, startup setting, Super+Tab binding and saved preferences were verified.
The host used private copies of several Arch libraries. These are separate
from the public installer, which checks for system packages.

Offline tests with simulated package queries covered a fresh installation,
upgrading with an active wallpaper, failed upgrade recovery and removal.
A separate beta.4 to beta.5 upgrade exercised repeat and release events
and restored the previous launcher and receipt. The full source archive
passed standalone patch application and all 205 patched file comparisons.

## Compact Wave — 0.34.0-beta.4, 2026-12-27

On beta.3, the [Wave fixture](wave_motion.py) detected a dark strip beside a
single cover. The layout test rejected the expanded strip. With 160 px tiles
and 132% zoom, the center-to-neighbor distance at rest was 185.6 px.
The new layout restores 128 px, draws the front cover last and leaves the
space around the stack transparent.

- Release and Clang ASan/UBSan each passed 33 CTest cases and the isolated
  Wave tests. Leak detection was off. Prebuilt libraries were uninstrumented.
- The private Xvfb checks covered single-cover transparency, forward and
  reverse motion, rapid wrapping, reduced motion and focus at the overlap.
  Seven preview clicks covered both overlaps, exposed neighbors, reverse
  order and one or two favorites. No desktop wallpaper was applied.
- The native color check passed 32 popup captures across 20 palettes.
  Software captures test geometry and pixels. Physical presentation timing
  on a mixed-refresh desktop still needs visual confirmation.

The installed [Wave build](https://github.com/scolapvsta/WallpaperStudio/commit/08ee7eb5709249e9c519c18709345c83fea77d0b)
passed seven isolated installer checks, 32 popup captures and seven preview
clicks. The upgrade preserved both display assignments, preferences and
Super+Tab. The maintainer confirmed the new layout on Hyprland.

## Desktop beta — 0.34.0-beta.3, 2026-12-27

### Public release verification

- The former `v0.34.0-beta.3` prerelease used [e752d26](https://github.com/scolapvsta/WallpaperStudio/commit/e752d26e66cd3588900eb48d7680ba48385aeed9).
  Both [CI jobs](https://github.com/scolapvsta/WallpaperStudio/actions/runs/52151073569) passed on this revision.
- The packaged runtime passed seven isolated offline checks and nine checks in
  the active upgrade suite, including forced rollback. Tests used extracted
  Arch libraries and simulated package queries. The source archive audit
  covered 12,473 entries and 188 reconstructed patched inputs.
- All seven public assets were downloaded without credentials and compared
  byte for byte with their originals. The helper, Arch installer and full
  source archive passed the published SHA-256 checks. The remaining files
  are the checksum list and three UI captures made with synthetic artwork.
- Authenticated Steam search returned 50 results. Six simulated download
  cases passed. A live subscription and download remain untested. Web audio
  passed mute and unmute checks on isolated PipeWire. The host unmute check
  failed with very low per-stream gain on both beta.2 and beta.3.

All 130 relative links and anchors across 35 Markdown files resolved. The eight
versioned README links matched the release tag and assets. GitHub rendered
the icon, three screenshots and the login warning. Both shell examples passed
`bash -n`, and the build dependency list matched the previous revision.
All 33 Release CTest cases passed again.

### Input and login checks

- The previous Arch input job timed out when recording after Escape. The
  [input test](library_input.py) reproduced a 60 px shift in the Super target
  after the first frame. Its original center could cancel recording instead.
  Reserving the wider caption keeps both targets fixed. Physical Super keys,
  virtual Super, Escape and immediate re-recording passed in private Xvfb.
- Release and Clang ASan/UBSan each passed 33/33 CTest cases and the native
  input and Wave checks. Leak detection was off. Prebuilt engine dependencies
  were outside sanitizer coverage.
- [Login deployment](login_deploy_test.py) passed 19 tests. A simulated
  compositor that lingered for 8.5 seconds after success or failure was
  released in about 6.1 seconds with the default grace and detection interval.
  Normal simulated exit took 0.37 seconds. A separate process-group fixture
  verified termination of a resistant descendant in three repeat checks.
  This does not resolve the historical DRM crash or validate real PAM recovery.

### Selector timing

The comparison used a private 1600 × 1000 Xvfb display, software rendering
with three worker threads, five synthetic covers, Wave at 100% size, 132%
zoom, 24 px amplitude and 350 ms motion. Each case warmed up for 1.4 seconds,
then held for five seconds and advanced 25 times in five seconds. The
Hyprland monitor fixture reported 143.981 or 240.002 Hz. Each row represents
one trial. CPU is the median of quarter-second process samples from procfs,
where 100% represents one CPU core. Intervals use post-draw trace timestamps.

| Focused output | Phase | Median interval, beta.2 → beta.3 | Median CPU, beta.2 → beta.3 |
| --- | --- | --- | --- |
| 144 Hz | Held | 8.33 → 13.89 ms | 108 → 68% |
| 144 Hz | Scrolling | 8.33 → 6.94 ms | 108 → 135% |
| 240 Hz | Held | 8.33 → 16.67 ms | 104 → 56% |
| 240 Hz | Scrolling | 8.33 → 4.17 ms | 116 → 207% |

Higher active cadence costs more CPU in software rendering. Held cadence
reduces work. Neither trace timestamps nor the configured FPS measure real
presentation. These numbers exclude the separate desktop renderer.

### Earlier installed baseline checked on the same day

The cold boot used a 0.30.2-beta.1 greeter and 0.34.0-beta.2 desktop.
Login, keyring unlock and both wallpaper layers were observed. One clean
boot cannot rule out an intermittent compositor failure.

On beta.2, authenticated Steam search returned 50 results without a
subscription change. The offline fixture covered 22 languages. Local catalog
indexing does not prove scene compatibility. A real awww 0.12.1 daemon passed
24 checks on two private Sway outputs, including GIF playback and final
pixels for 14 effects. Hyprland monitor queries were simulated. Separate
native renderer checks covered ten dual-output handoffs, corrupt replacement
rejection, scale changes, fullscreen pause, virtual output power cycling and
reverse-order reconnection. System suspend and physical unplug remain open.

## Window startup and shortcut regression — 0.34.0-beta.2, 2026-12-26

With no display, a debugger traced a crash to GL initialization after
platform startup failed. With Xvfb running without GLX, GLFW asserted on a
null window. The [display test](display_unavailable.py) now checks exit code
1 and a diagnostic for the library, preview and shortcut. The popup event
finishes, favorites remain intact and no renderer state is created.

- Release and Clang ASan/UBSan each passed 33/33 CTest cases and the separate
  Xvfb check with GLX disabled. Leak detection was off. Prebuilt engine
  dependencies were outside sanitizer coverage.
- On a slow instrumented run, the timed demo advanced before a settled frame
  was sampled. The Wave check now sends shortcut events directly and waits
  for the capture to finish. Forward, reverse, reduced motion and rapid wrap
  passed across 367 Release and 169 instrumented samples. Maximum reported
  hit overlap was 0.1 px at one-decimal precision.
- All 32 native popup color captures passed. These checks cover geometry
  and pixels in software rendering. Physical refresh timing remains open.

The preceding 0.34.0-beta.1 package also passed isolated offline installation
(7 checks), active upgrade and rollback (9 checks including the offline
cases), virtual output reconnect, ten dual-output handoffs and Caelestia
palette generation. Simulated greeter release at 0, 150 and 650 ms did not
exercise authentication or a physical VT/DRM handoff.

## Wave and switcher selection — 0.34.0-beta.1, 2026-12-26

Five synthetic covers in a private Xvfb session reproduced 57.7 px of overlap
between neighboring hit targets on 0.33.0-beta.1. The combined visual gutter
was 8 px. At 100% size, 132% zoom, 350 ms motion, 24 px amplitude and 100%
wave speed, 0.34 drew each slot once and made room for the enlarged cell.

- The Release and Clang ASan/UBSan builds each passed 32/32 CTest cases.
  Leak detection was disabled. Prebuilt engine dependencies were outside
  sanitizer coverage. The geometry test checks 54,000 successive cell pairs
  over three sizes and three zoom levels.
- The [Wave regression](wave_motion.py) sampled 810 Release frames and 366
  instrumented frames. Forward, reverse, reduced motion and rapid wrap passed.
  The maximum reported overlap was 0.1 px at one-decimal trace precision.
  The test also checks zoom, center pixels, hit clipping and idle motion.
  These are software-rendered geometry checks, not physical frame timings.
- All 38 UI accents crossed with the 20 switcher surfaces met the 3:1
  palette contrast target. The [pixel test](switcher_colors_integration.py)
  checked 32 native popup canvases spanning all tray palettes and all four
  layouts, including transparent margins and the thinner selection rim.
  This does not guarantee contrast against arbitrary wallpaper pixels.

Run the Wave check with Xvfb, xauth, Pillow and the direct executable. Use
a dedicated output directory. The test runs its own private X server.

```sh
python3 -B tests/wave_motion.py --app build/wallpaper-studio --output local/wave
```

## UI feedback and reversible edits — 0.33.0-beta.1, 2026-12-26

The [combined roadmap](../docs/ROADMAP.md) records the application review and
the ten UI changes. Arch x86_64 checks used isolated preferences, synthetic
media and a separate Xvfb server for mouse and keyboard input.

| Check | Observation |
| --- | --- |
| Release and instrumented builds | All 32 CTest cases passed in each build, including catalog, lifecycle, motion, input and preference conflict tests. Clang ASan and UBSan covered application code with leak detection disabled. Prebuilt engine dependencies were outside that coverage. |
| Motion | Tests reversed controls at 30% and 70%, including a slow run, and exercised rapid taps, page switches, bounded cache saturation and reduced motion. The selector uses a fixed 512-track cache. |
| Native input | At 1280 × 800 and a 1000 × 720 window, verified the settings Undo button, general font switch, hover hints, favorite edits, Ctrl+Z, refusal of a conflicting edit, the three alternate views, motion preference changes and carousel shortcut capture. Modifier tests used a simulated Hyprland configuration. |
| Covers and layouts | Interrupting hover changed the sampled preview while keeping the card bounds fixed. A 130 × 80 patch returned to identical pixels. A rotating set of 38 cases covered the four views, all 38 palettes and 22 languages. Twelve additional fixtures included empty and 1,000-item catalogs. This samples combinations. |
| Localization | 658 catalog entries and 196 diagnostic routes passed source checks. Pango found zero missing glyphs across 22 locales on this host. This does not certify translations or assistive technology support. |
| Rendering | 162 shader cases passed, the alpha mask recovered and 1,100 labels through a 1,024-entry text cache matched the reference with zero differing pixels. |
| Idle selector | With 100 synthetic 320 × 180 previews in a hidden Graphite library, CPU time over 12 seconds was 1.08% of one logical core in normal mode and 0.50% in lightweight mode. Tracing was enabled. No renderer was launched by this fixture. |
| Renderer | A separate 320 × 180 hidden video fixture at a 60 FPS limit with audio processing disabled ran eight effects once each. At 700 ms requested, median duration was 705.06 ms with 43 frames and a worst observed gap of 19.91 ms. This measures the internal transition, not physical display latency. |

To repeat the input checks with an isolated X server, use Xvfb, xdotool and
Pillow with XCB. Omit `--pixels` for the base input run. The optional
`--screenshots` flag needs ImageMagick.

```sh
python3 tests/library_input.py --app build/wallpaper-studio --output local/input --pixels
python3 tests/gallery_graphics.py --app build/wallpaper-studio --output local/gallery --matrix
```

The packaged candidate at `4730294` passed the seven offline installer checks,
both checksums and the archive audit (12,470 safe entries, 186 matching patch
inputs). In private Sway sessions the recorder handled physical key codes from
a virtual keyboard and a modifier-only Super event. All four carousel layouts
kept the old video until release. A corrupt file left the renderer running.
Disabling and re-enabling a virtual output restored moving frames. Web
resource checks passed with both default and opt-in policy settings.

At 1000 × 720, this candidate hid the favorites filter and left the selected
tenth item off screen after switching from Studio to Gallery. The follow-up
reserves a compact star and reveals the selected row when changing views.
The input test checks the selected card bounds and filters ten items down to
one and back to ten before testing hover.

The installed `2fd7c1e` build passed the compact favorites and selection tests.
At 1000 × 720, a separate run in all 22 locales exercised view selection,
Undo, the empty favorites state and restoring the full library. A mock Steam
initialization failure was localized in all 22 languages and refreshed after
a language switch. A four-second delay exposed a split Italian filter label
and truncated sort value at the default panel width. After stacking narrow
filter fields, the full label and sort value were visible. Navigation remained
available during the delay. Opening and closing the library filter dropdown
passed at minimum window size, as did both 32-test suites.

At `cfff36d`, the packaged selector passed 50 rotating gallery cases, all 22
localized mock Workshop failures, navigation during a delayed request, the
input and hover pixel checks, seven offline installer checks and both checksums.
The installed executable passed the view, Undo and empty favorites sequence in
all 22 locales. Three sequential idle samples per mode and version used ten
seconds per sample and the same workload described above. Median CPU usage
was 0.8% of one logical core in normal mode and 0.5% in lightweight mode for
both 0.32 and 0.33. No other graphical tests ran during these samples.

The hosted Arch job built the app and passed 31 CTest cases with one Caelestia
CLI skip. The subsequent input fixture reported a 1280 × 1024 root but stopped
at pointer y = 737 while trying to reach Undo. With a 900-pixel window at
y = 62, limiting the pointer to the requested 800-pixel display reproduced
that exact result locally. The fixture now checks the original bounds before
moving the window to the origin and limiting its height for interaction.
The full input sequence passed at 1280 × 800 and 1280 × 1024, including a
repeat of the clipped-pointer simulation. This test change leaves the
application binary unchanged.

## Library, renderer and open-source readiness — 2026-12-26

Tested on Arch x86_64 with an NVIDIA GPU under Wayland. Tests used isolated
HOME/XDG paths and synthetic projects. X11 input checks used a separate Xvfb
server with software rendering. No system login, desktop assignment, global
shortcut or real autostart entry was changed.

| Area | Observed result |
| --- | --- |
| Native tests | All 31 CTest cases passed in Release and again with Clang AddressSanitizer and UndefinedBehaviorSanitizer on application code. Leak detection was disabled. The prebuilt renderer dependencies were outside sanitizer coverage. |
| Library views | Twelve gallery fixtures passed, including empty, one-item, multilingual and 1,000-item catalogs. The hidden UI smoke run captured 12 stages. |
| Input | Reproduced dropped quick clicks, then verified four rapid selections in each new view. Right-click, Escape, settings persistence, 1000 × 720 resizing, keyboard wraparound and translated section search passed. |
| Languages, themes and fonts | 631 messages across 22 locales had no missing glyphs with installed fallback fonts. A rotating set of 38 screenshots covered 38 palettes, all 22 locales, four views and all 35 menu choices in the isolated profile. This is pair sampling, not every possible combination. |
| Accessibility | Pango bidirectional editing, grapheme selection, focus and press cancellation passed. The preference tests cover 1,064 foreground/background cases on opaque surfaces. There was no screen-reader certification, native-speaker review or contrast guarantee over user artwork. |
| Graphics | Five scales/limits each for Web and video preserved all four corner colors. Two Web policy fixtures loaded local CSS, JavaScript and JSON with Unicode and spaces. CSP enforcement and the HTTPS/WSS opt-in were verified without network traffic. Four login still sizes passed. |
| Storage | Local import, deduplication, source preservation, path changes, owner-only JSON and hook logs, and helper timeout/output limits passed. |
| Xvfb graphics | 162 shader cases passed. The compositor restored the alpha mask. Rendering 1,100 labels through a 1,024-entry cache matched the reference with zero differing pixels. |
| Optional integrations | Private D-Bus media, mocked awww/upgrade handoff, Caelestia palette generation and fixture-based login deployment passed. No live Steam download, real PAM, cold boot, physical hotplug, suspend or vendor-driver matrix was exercised. |

The packaged app on a private 640 × 360 headless Sway output with a simulated
monitor list retained its original PID and red video after rejecting a corrupt
MP4. Changing to a blue video, stopping and restoring also passed. Center pixels
sampled from the compositor were (254, 0, 0), (0, 0, 255) and (0, 0, 255).
This covers the earlier corrupt-video failure on a single virtual display.

The carousel recorder previously stayed open after a rapid Super+Tab from a
Ctrl+Tab configuration. After queuing modifier states with each key, Xvfb
input with a simulated Hyprland configuration verified left Super+Tab, right
Super+Shift+F7, Super+Alt+W, Ctrl+Tab, cancellation and composing Super+Tab with the on-screen
Super button. These tests cover recording and persistence. They do not claim
that every desktop forwards reserved combinations.

Additional installed-runtime checks at `d57115e` used virtual input on private
Sway outputs. Both physical key codes and a Super modifier flag alone with Tab
saved Super+Tab. Hyprland 0.57.2 parsed the resulting Lua with a separate Super
release binding. Nested Hyprland startup failed on a Wayland protocol version
mismatch, so live Hyprland registration was not tested. With Sway test bindings
dispatching a fixed two-step selection, all four popup layouts kept the video
while Super+Tab was held and switched on release. Disabling and re-enabling a
virtual output while another remained active restored changing video frames
with the same renderer PID.

See [renderer and idle measurements](../docs/RENDERER_AND_IDLE_CHECKS.md) and
[installer checks](../docs/PACKAGING_TEST_RESULTS.md). The unresolved compositor
teardown report and remaining release checks are in [Status](../docs/STATUS.md).

Reproduce the opt-in display checks in a disposable test session with the
matching engine and runtime libraries. The last command requires Xvfb,
xauth and xdotool and launches a private server.

```sh
python3 tests/gallery_graphics.py --app build/wallpaper-studio --output local/gallery --matrix
python3 tests/i18n_rendering.py --output local/languages
python3 tests/quality_graphics.py --app build/wallpaper-studio --output local/quality
python3 tests/web_resources_graphics.py --app build/wallpaper-studio --output local/web
python3 tests/library_input.py --app build/wallpaper-studio --output local/input
```

## Wayland desktop layer integration — 2026-12-26 (PR #7)

- The new native launch plan assertion failed on the 0.31.1-beta.1 baseline.
  After integration, the rebuilt application passed all 25 CTest cases and
  the local media import test. The first run exceeded the Unix socket path
  limit in login-auth. The full rerun used a shorter temporary directory.
  Catalog, awww lifecycle and session settings also passed with ASan and
  UBSan enabled for the application's C++ code.
- On headless Sway with a simulated monitor listing and a real 640×360
  Wayland output, a Quickshell widget on the bottom layer disappeared under
  the baseline video after both `--apply` and `--restore`. With the patch,
  Sway logged the wallpaper on the background layer both times. Captures
  showed the widget and changing video frames. Stopping each renderer
  released its process.
- Video → image → video replacement passed with GLES2 and XWayland. The
  image step timed out under software rendering when CEF could not initialize
  its GPU process. Both builds kept the running wallpaper after rejecting a
  malformed scene.
- Separate pre-existing issue on both builds: applying a corrupt MP4 returned
  success and replaced the previous renderer even though the decoder logged
  an unrecognized file format.
- This check used a test widget and local media. It did not exercise a live
  Caelestia session, a physical monitor reconnect or the login screen.

## Application menu icon — 2026-12-23 (0.31.1-beta.1)

- Reproduced the name-only icon entry in the beta installer test before
  applying the fix. All nine installer tests then passed, including a clean
  install, migration from the old entry, updated SVG bytes and uninstall in
  a custom data directory containing spaces. These contract tests stub
  package checks and external processes.
- Rebuilt the application and passed 25/25 CTest cases and all six synthetic
  gallery cases. The source installer ran in an isolated home with local
  dependency libraries. Its launcher reported 0.31.1-beta.1, the menu entry
  passed `desktop-file-validate` and its absolute icon path resolved to a
  byte-identical copy of the SVG master.
- The absolute path workaround was previously checked in the running
  Caelestia launcher on two displays at scale 1. Other desktop shells may
  have different cache and refresh behavior.

## Gallery and icon release — 2026-12-23 (0.31.0-beta.1)

- Rebuilt the selector and passed all 25 CTest cases, including release
  identity, installer rollback, catalog, GIF and process ownership checks.
  The six opt-in synthetic gallery cases passed again.
- Rendered the landscape flask SVG at 16, 24, 32, 48, 64, 128 and 256 px.
  Inspected the embedded icon in Default and 2077 using native captures.
  Strawberry and Arcade retain their themed characters. Wayland uses the
  desktop entry for the launcher icon and can ignore the window icon request.
- Passed eight header geometry cases from 1000 to 1900 px under nested
  Hyprland. The nested output clipped wider windows, so the geometry results
  and the in-app screenshots are separate checks. An isolated 138-item
  catalog opened native scene and video previews and preserved a foreign PID.
- Build-host tests use local shared libraries for missing Arch dependencies.
  The public installer still requires the declared system packages. No boot,
  authentication or new compositor support is claimed.

## Selector redesign — 2026-12-23 (development build based on 0.30.3-beta.1)

- All 25 CTest cases passed, including catalog, lifecycle and the expanded
  popup geometry sweep. In isolated Hyprland, a 137-item catalog loaded,
  native scene and video previews started and the foreign process survived.
  A read-only Workshop query completed with 197 results. No subscription,
  download, boot or login authentication was exercised.
- Checked all four themes at widths of 1000, 1440 and 1840 pixels with
  animation and reduced motion. Eight additional 2077 header cases covered
  optional navigation and custom typography from 1000 to 1900 pixels.
  Translation checks covered 613 messages across 22 locales with no missing
  glyphs. The text cache comparison found no pixel differences for 1100 labels.
- The opt-in `tests/gallery_graphics.py` passed six isolated synthetic
  catalogs from empty through 1000 items, including missing images, long
  multilingual titles, right-to-left text, light colors and lightweight mode.
  A local input harness exercised search filters, refresh, settings, palettes,
  monitor and login editors, integrations, carousel previews and cancellation
  of the trash dialog. A selector-only ASan/UBSan run reported no errors
  during the 12-view smoke test. Leak detection was disabled.
- Checked Grid, River, Vertical and Wave with stepping, rapid repeats,
  wrapping and cancellation. The nested compositor tiled the popup, so
  visual comparisons used native canvas captures. The color suite covered
  20 switcher palettes and independent and transparent modes in 32 captures.
  The transition shader checks passed 162 cases.
- A local switch to the new runtime, back to the original, then to the new
  runtime again retained the active wallpaper and configuration. The original
  launcher and installation receipt matched their backups on rollback.
  No autostart, shortcut or system login configuration was changed.

### Selector resource sample

Compared baseline `3aa7334` and the redesign in that order and then in reverse
on the same system. The hidden, unfocused 1440 × 900 Graphite selector used
normal MSAA, full opacity, 137 projects, 100 per page and 90/12 FPS active/idle
limits. Each run warmed up for 2.5 seconds, then sampled ten approximately
300 ms intervals at idle and ten with alternating wheel input every 60 ms.
CPU comes from process ticks as a percentage of one core. Each cell gives
the two run medians.

| Workload | Previous CPU | New CPU | Previous RSS (MiB) | New RSS (MiB) |
| --- | ---: | ---: | ---: | ---: |
| Idle | 6.7%, 6.7% | 6.7%, 6.7% | 352.4, 351.7 | 361.8, 362.8 |
| Scrolling | 21.6%, 21.6% | 16.6%, 16.6% | 346.3, 348.7 | 358.9, 360.1 |

Idle resident memory rose by about 10 MiB. The layouts show different numbers
of covers. These short selector samples exclude the renderer and do not
measure GPU load, graphics memory or foreground performance.

## Late login panorama outputs — 2026-12-17 (0.30.3-beta.1)

- Passed 25/25 CTest cases, including catalog, process lifecycle, login
  layout and deployment. Fixtures covered missing and disabled outputs,
  complete versus partial calibration, kernel/compositor disagreement,
  a single private compositor retry and no retry for an unplugged display.
- Built the updated engine with the ordered login hotplug patch. In an
  isolated Hyprland session the native preview became ready with only the
  right output available. Adding the missing left output produced two
  login layers with the same renderer PID. A generated horizontal gradient
  yielded red-channel samples of 8, 64, 120 on the left and 125, 180, 236
  on the right, confirming distinct consecutive slices. The nested session
  also passed a mock greetd handoff. Automatic input wake was disabled in
  the test compositor to keep the standby fixture asleep until the probe.
- The compositor retry was tested with a process fixture. Physical cold
  boot, panel link training, live PAM authentication and real hotplug
  during password entry remain unverified.

## Greeter handoff — 2026-12-17 (0.30.2-beta.1)

- Passed 25/25 CTest cases including catalog, lifecycle, authentication,
  localization and deployment. Fixtures covered primary monitor preference,
  the shorter healthy-output interval, late display recovery, a successful
  notification, an invalid byte and exit with only a success message on stdout.
- An isolated nested Hyprland session recovered a virtual display from
  DPMS off, explicit disable and removal followed by delayed recreation.
  The native preview and greeter each mapped wallpaper layers on two outputs.
  A test-only input shim submitted a synthetic identity to a mock greetd
  server. The supervisor received the acknowledgement with the renderer
  still running, recorded success and requested compositor exit.
- No live PAM session, physical display handoff or reboot was performed.
  The test does not measure panel wake order or time saved at boot. Driver
  changes are outside the application and its packages.

## Greeter display recovery — 2026-12-17 (0.30.1-beta.1)

- Passed 25/25 CTest cases including catalog, lifecycle, authentication,
  configuration, deployment and rollback. Fixtures covered bounded retries,
  targeted wake, late and absent connectors, empty replies, form fallback
  and renderer-specific layer reporting. Local Arch libraries supplied
  GLFW, GLEW, mpv and dependencies on the build host.
- In an isolated Hyprland 0.57.2 session a second virtual output recovered
  from DPMS off and an explicit disable. Removing and recreating that output
  after about one second also passed. The native preview then exposed a
  login layer on each output. A preferred-mode retry alone failed the
  disable case during development. Explicitly enabling the output fixed it.
- A native scene preview in Span at 60 FPS requested on an RTX 5070
  produced both login layers and nonuniform image samples on each side
  of both physical outputs (1920×1080 at 144 Hz and 2560×1440 at 240 Hz).
  One particle shader failed to compile in that scene. No physical panel
  was powered down, and no cold boot or real authentication was tested.
  The original boot lacked per-output greeter logs, so its root cause
  remains unconfirmed.

## Login UI display selection — 2026-12-17 (0.30.0-beta.1)

- Passed 25/25 CTest cases, including catalog, lifecycle, localization, login
  configuration, authentication and isolated deployment. The build host used
  local Arch shared libraries for GLFW, GLEW, mpv and dependencies.
- On Hyprland with 1920×1080 and 2560×1440 displays, an isolated GLFW input
  fixture exercised the new selector from both tabs. The form and reference
  dimensions followed the selected display. Choosing All retained the reference
  connector. Widget settings and wallpaper assignments stayed unchanged.
- The two-output native preview test used solid images and a two-colour panorama
  at 60 FPS requested. Captured pixels verified the form on each display alone,
  both displays, a legacy secondary layout and the first display when the
  configured connector was absent. Single, Mirror and Span wallpaper samples
  and independent brightness edits passed.
- A missing connector was simulated in the draft. Physical hotplug, a real
  login, a reboot, three physical displays and the full preset editor suite
  were not exercised in this run.

## Startup registration and per-output handoff — 2026-12-17 (0.29.0-beta.1)

- Passed 25/25 CTest cases, including catalog, lifecycle, installer rollback
  fixtures, translation coverage, startup migration, disabled/custom entries,
  symlinks, conflicts and backups. All 31 patch hashes matched. The build host
  used local Arch shared libraries for GLFW, GLEW, mpv and dependencies.
- Verified migration on a live Hyprland session. The generated user service
  uses the installed launcher with `--session-start`. Reloading the user
  manager left the wallpaper process unchanged. In a separate profile the
  General switch migrated a legacy entry. An isolated GLFW input fixture
  completed two on/off cycles and preserved a custom entry with a diagnostic.
- On Hyprland 0.57.2, two displays at 1920×1080 (144 Hz) and 2560×1440
  (240 Hz), native playback and Caelestia disabled, the session graphics test
  observed both named temporary surfaces, full-size JPEGs and correct sample
  colours in Single, Mirror and Span. Two independent renderers or one shared
  renderer survived duplicate notifications. A truncated file skipped only its
  own output and was regenerated. Disabling restore cleared both samples.
  Forced software fallback was rejected without replacing the active renderer.
- With a native animated scene spanning those displays on an RTX 5070, 60 FPS
  requested, 100% scale, original resolution, muted and palette integration off,
  two warm runs submitted the first frame at 66–67 ms and the second at
  85–86 ms. Renderer readiness arrived at 448–462 ms. The two samples occupied
  about 1.9 MiB together. These intervals begin at controller invocation and
  exclude authentication, monitor modesetting and physical scanout.
- The GPU transition state test passed 162 cases. The embedded graphics check
  passed all eight effects and live colour edits. Rotation, fractional scale,
  changed layouts, connector ordering and disconnected outputs were tested as
  geometry fixtures. Physical unplug/replug, a cold boot and a real greeter
  handoff were not exercised in this session.

## Quiet session launch and startup image — 2026-12-16 (0.28.2-beta.1)

- Passed 25/25 CTest cases including shell argument quoting, direct compositor
  startup with and without the journal, unchanged managed commands, private
  bus configuration, mock authentication and isolated publication/rollback.
- On Hyprland 0.57.2, a nested login preview reached readiness with service
  activation disabled. A control launch wrote 3,798 bytes to the console.
  Running the same nested compositor through the new journal command produced
  zero console bytes and retained the startup banner in the journal.
- On a single 1920×1080 display, two isolated session restores used an RTX 2050,
  a native animated scene, lightweight mode, 15 FPS and muted audio. With palette
  publication stubbed, startup frame submission took 84 and 73 ms from process
  launch. The renderer reported ready at 643 and 632 ms respectively. The
  1920×1080 cached sample used about 1.3 MiB. Both the old 640×360 format and
  truncated data were skipped and replaced. A valid sample was reused.
- A 137-entry catalog scan, native video and scene previews, foreign process
  protection, XDG startup, forced software renderer rejection and Caelestia
  palette publication/restore all passed with isolated state.
- The previous build restored a real session after a reboot. Diagnostics were
  visible on the login terminal and the greeter portal crashed on shutdown.
  The new build still needs a physical reboot to measure the display switch
  and confirm the portal behavior. Nested tests exclude real authentication,
  hardware modesetting and display scanout.

## Session restore and login handoff — 2026-12-16 (0.28.1-beta.1)

- Passed 25/25 CTest cases including opt-in migration, custom file preservation,
  display refresh, panel selection, login arguments, mock authentication and
  deployment rollback. The user target passed systemd ordering verification.
- Catalog scan returned 137 entries. Video and scene previews passed and the
  foreign process guard preserved an unrelated process.
- The XDG generator produced one restore service. An isolated graphical launch
  succeeded without XDG_SESSION_TYPE and with an unavailable PulseAudio socket
  and dummy SDL audio. Repeated invocation, forced software fallback rejection,
  disabling and settings preservation passed on NVIDIA PRIME.
- One 1080p Hyprland display, native scene at 15 FPS, lightweight mode, muted,
  RTX 2050, Caelestia palette publication stubbed. In one cached launch the
  controller submitted a background after 56 ms and reported the animated
  renderer ready after 600 ms. The private sample used about 675 KiB and was
  removed when startup was disabled. This measures time from process launch,
  excluding authentication, display switching and physical scanout.
- Verified generated Lua and a nested Hyprland login preview with the normal
  desktop audio server unavailable. The playback detector previously blocked
  during startup. The updated preview reached the login ready marker and the
  nested compositor exited cleanly. Physical reboot, real authentication and
  multi-display transitions remain unverified for this build.

## Login resolution, input and setup — 2026-12-16 (0.28.0-beta.1)

- Passed 25/25 CTest cases, including format filtering, pixel order, independent
  output limits, inheritance, Original, complete/UI presets, preflight errors,
  mock authentication, isolated deployment/rollback and 22-locale coverage.
- Checked all ten Astronaut presets at four sizes, base action hit regions,
  system action confirmation, prefilled username animation, rapid masked input,
  deletion, easing endpoints and cropped redraws. Inspected vector controls on
  light and dark previews. No end-to-end input latency measurement.
- Native scene and video preview, catalog and foreign process checks passed.
  Hidden login captures preserved all four reference corners at 1280×720,
  400×720, 1200×400 and 640×360. Checked both selectors in the hidden editor.
  An isolated 800×600 display default and a 1280×720 login override reached
  prepared documents independently.
- Reproduced missing greetd and agreety before package installation. The same
  preflight passed afterwards. The exported login bundle passed file checksums,
  the generated Hyprland configuration parsed successfully, and a windowed
  preview reported a 960×540 scene target and a ready overlay at a 15 FPS cap.
  Tested one physical display. Multi-output checks used fixtures. No live
  service activation, real authentication, reboot or power actions were run.

## Resolution limits and covered desktops — 2026-12-16 (0.27.0-beta.1)

- Passed 25/25 CTest cases. Coverage includes connector and wallpaper
  overrides, preset order for 4:3, 16:9, portrait and ultrawide monitors,
  malformed limits, rotated/scaled displays, overlapping and tiled windows,
  hidden workspaces, pinned clients, focus filtering and multi-output rules.
- Passed 10 native video and web output checks. A 640×480 limit on a 960×540
  fixture kept the 16:9 proportions. Browser CSS queries verified 640×360
  and 480×270 with 100% and 75% scale. All four reference colors remained
  visible on the 960×540 output. Video checks cover the presented image,
  not the decoder's buffer dimensions.
- Catalog, native scene/video preview, foreign process preservation, isolated
  session restore and forced software fallback checks passed. The hidden UI
  smoke run included the inspector and Italian playback settings. Reviewed
  the automatic resolution label, scale, FPS and pause hint.
- The Hyprland desktop renderer paused under real window coverage, resumed
  for on-demand captures and paused again. With controlled window geometry
  supplied to the same native renderer, two resume checks took 76 and 327 ms.
  This was a single physical display. Window geometry cannot establish opacity.

Compared an animated 5120×1440 scene on a 1920×1080 display using NVIDIA PRIME,
GPU power saving, 15 FPS and muted sound. Each running test disabled pausing
to isolate the resolution change. The original desktop process stayed present
behind the isolated test surface. The point samples below use the test PID's
framebuffer memory from NVIDIA process monitoring and the board's average
power over 13 seconds. Power includes other GPU users and varies with clocks.

| Render mode | Main scene target | GPU memory | Board power |
| --- | ---: | ---: | ---: |
| 0.26.1, 100% | 5120×1440 | 382 MiB | 5.66 W |
| Automatic, 100% | 1920×540 | 178 MiB | 3.75 W |
| Automatic, 50% | 960×270 | 148 MiB | 2.80 W |

In a separate covered run the board reported 0% utilization for the sample.
Holding a frame keeps allocations resident. Neither a full VRAM release nor
zero power draw is expected. These short measurements cannot predict savings
for every wallpaper or GPU.

## Hybrid GPU selection — 2026-12-16 (0.26.1-beta.1)

An Intel display GPU drove a 1920×1080 144 Hz Wayland output under Hyprland.
The second GPU used the NVIDIA driver. On this system Mesa's PCI selection
alone produced llvmpipe with 16 worker threads. An EGL probe and a live scene
confirmed that NVIDIA PRIME offload reached the dedicated GPU.

The following seven-second samples isolated the renderer process before
rebuilding. Both used the same animated scene, 15 FPS cap, 100% render scale,
GPU power saving enabled and sound muted. The comparison used the previous
binary with its original environment and then with NVIDIA offload enabled.

| Renderer | CPU share across 16 logical CPUs | Proportional RAM (PSS) |
| --- | ---: | ---: |
| llvmpipe | 89.09% | 621 MiB |
| NVIDIA PRIME | 0.09% | 322 MiB |

The selector was open in the first sample and used a separate 0.54% CPU and
198 MiB PSS. It was closed for the second sample. The dedicated GPU also
allocated about 541 MiB for the scene. The RAM figures exclude dedicated
graphics memory. A small Wayland presentation probe reported 144 Hz in both
samples. This does not measure workspace animation latency or guarantee
that all other applications remain smooth.

Checks on the rebuilt beta without external offload overrides:

- Passed 25/25 CTest cases, including PCI enumeration, NVIDIA and Nouveau
  driver fixtures, environment switching and software renderer detection.
- The same desktop scene reported NVIDIA in OpenGL and appeared under the
  same PID in `nvidia-smi`. Three native 1920×1080 frame captures differed.
- Tested isolated session starts with Automatic, NVIDIA and Intel graphics.
  With each explicit choice, forced Mesa software rendering on a replacement.
  The new renderer exited before readiness. The prior PID, start time and
  preferences were preserved. The replacement log has its own file so shutdown
  messages cannot overwrite its GPU diagnostic. No reboot or system-wide GPU change was needed.
- Catalog scan, scene/video previews, foreign-process protection and all six
  video/web output checks at 100%, 75% and 50% passed.

Only one NVIDIA GPU was available. Multi-NVIDIA device selection and other
driver combinations remain unverified.

## Session restore and render quality — 2026-12-16 (0.26.0-beta.1)

- Passed 25/25 CTest cases. The new isolated test covers a missing launcher,
  paths with spaces, desktop-file validation, idempotent on/off, backup before
  removal, edited and symlinked entries, rejected scale values and restoration of
  saved settings after GPU power saving is disabled.
- Used a synthetic wallpaper and isolated HOME/XDG directories in a running
  Hyprland session. The installed systemd generator created the expected XDG
  unit. Running its launcher started the saved wallpaper without a selector.
  Repeating the command kept the PID. Disabling preserved the active wallpaper
  and prevented restart after Stop. Preferences stayed byte-identical.
- Checked all four corner colors and full 960×540 output at 100%, 75% and 50%
  on video and web fixtures. CSS media queries checked the actual browser
  viewport. All six cases passed. The login editor passed three aspect ratios
  and a black-intro video with child cleanup. All 32 popup captures passed
  across 20 palettes and four layouts. Native scene/video preview and foreign
  process preservation passed.
- Sampled one 3840×2160 scene in a hidden 1280×720 window on Intel integrated
  graphics. Each run requested 30 FPS with input, audio analysis and parallax
  disabled. After three seconds, sampled the renderer's i915 DRM client counters
  over four seconds. The scene had some unsupported shader effects in this
  engine. All four outputs remained visible with consistent framing.

| Internal scale | GPU power saving | Allocations reported by DRM | Render engine busy time |
| --- | --- | ---: | ---: |
| 100% | Off | 723 MiB | 55% |
| 75% | Off | 569 MiB | 36% |
| 50% | Off | 446 MiB | 18% |
| 50% | On | 446 MiB | 17% |

The figures are individual samples of client allocations and render engine
time, not resident VRAM, total system load or power draw. Hidden windows already
omit multisampling. In a separate five-second idle selector sample with 137
library entries, lightweight UI changed the cadence from 30 to 12 FPS and
client allocations from 99 to 67 MiB. Hardware, wallpaper and driver behavior
vary. No reboot, physical multi-display test or discrete GPU benchmark was run.

## Resource use and native login — 2026-12-16 (0.25.1-beta.1)

- Reproduced the broken still in the editor without opening live preview. In
  the old capture a 640×480 area occupied only part of a 1280×720 frame.
  Checked three aspect ratios with color-coded corners and a video with a
  black introduction. Checked temporary capture cleanup and child reaping.
- Replayed eight affected projects in the editor. Seven produced visible
  stills including all three videos. One scene with shader errors remained on
  its labeled Workshop thumbnail. It did not cache a blank frame. Verified the
  selected display and sidebar with a neutral placement in single-output mode.
- The eight web transition cases collected 25 frames each. Orientation,
  unplanned black frames, live color edits, persistence and reset were checked.
  The original desktop renderer remained unchanged.
- Passed all 24 CTest checks, including invalidation of replaced video metadata,
  deferred and cached video sizes, protected preview files, installer integrity
  and version consistency. The OpenGL state test passed 162 custom shader cases
  and restored the color mask. Text cache stress produced zero differing pixels.
- Verified 32 hidden popup captures across 20 palettes and all four layouts.
  The stock web mute test missed its 0.005 unmuted RMS threshold with both the
  previous and current runtime on this host (about 0.0024 each). An additional
  diagnostic using 0.001 for the audible threshold measured zero in every muted
  state, including after reload, and about 0.0024 on live unmute. The committed
  audio test retains its original threshold.
- An isolated Arch install and upgrade preserved the settings sentinel. The
  default runtime used about 303 MiB on the test locale before optional Steam
  support. The download still includes all Chromium languages for offline use.
  Native scene and video preview passed and an unrelated process survived
  the lifecycle test.
- One paired read-only run with 137 entries and fresh application state
  compared 0.25.0-beta.1 with this build. First library UI status took
  2.31 s vs 0.53 s (0.47 s on a repeat). Login editor status took 0.42 s vs
  0.46 s. Library RSS was 270 vs 253 MiB and editor RSS was 276 vs 228 MiB.
  Library CPU time over four idle seconds fell from 15.5% to 8.5% of one
  core. These are selector process samples from hidden windows after a
  three-second settling period. They exclude renderer, GPU and helper memory.
  First status measures UI availability, not completion of every thumbnail.
- Tested on one Arch Linux x86_64 Hyprland display. No physical multi-monitor
  check, boot-time display-manager change or actual PAM sign-in was performed.
  Editor checks cover composition and capture, not every Workshop project.

## Wayland desktop layer (2026-12-15)

On headless Sway, a Quickshell widget on the bottom layer was visible before
starting a local test video. With the published beta, both `--apply` and
`--restore` covered the widget. With the patch, the widget stayed visible
and video frames continued to change after each command. Sway reported the
wallpaper on the bottom layer before the fix and the background layer after it.

All 24 CTest checks passed, including the native and awww launch plans.
The graphical check used a simulated monitor listing and a real Wayland
surface. It did not exercise the login screen or a physical monitor reconnect.

## Consolidated beta — 2026-11-21 (0.25.0-beta.1)

- Rebuilt the application with the full canonical beta identity. **24/24 CTest
  checks passed**, including catalog/process lifecycle, login configuration and
  authentication protocol, Astronaut assets, installer integrity and the new
  executable/manifest/download-helper/documentation version agreement check.
  Helper tests reject altered installers and missing matching checksums.
- Built the allowlisted Arch installer. All **nine installer integration outcomes
  passed**: clean CLI install, pinned Steam runtime verification, real active
  renderer handoff, failed-upgrade rollback, preserved preferences/backups,
  check mode, no build RPATH, a real Steam query and uninstall retaining user data.
  These tests used isolated HOME/XDG directories and stubbed pacman package-query
  responses with host/extracted matching Arch libraries. They did not install
  system packages or prove a fresh-machine pacman transaction.
- The packaged runtime passed **18 interactive editor checks**: shared filters,
  independent image edits, Library import, position endpoints, text/reset controls,
  color-only suggestions/Undo, RGB validation, desktop eyedropper/cancel, button
  styling and preset save/load/import/restart. All ten shipped designs loaded and
  accepted an enabled/edited Welcome without changing wallpaper settings.
  Compact editor and preset screenshots were inspected.
- Both base and Astronaut native previews passed animated GIF, editable password,
  cursor operations, session dropdown and mock greetd authentication checks.
  Astronaut additionally passed the preview power confirmation/cancel and virtual
  keyboard tests. GPU blur reduced high-frequency detail while preserving color,
  orientation and pixels outside the form; fixture readiness was below one second
  with and without blur on this machine.
- Real desktop lifecycle checks passed over a 106-entry local catalog: scene/video
  previews, scene replacement, failed-replacement preservation and foreign-process
  protection. Test renderers used isolated state and were cleaned up.
- The full source archive audit passed safe-path and standalone patch application
  checks: 12,385 entries and 131 patched inputs identical to the built worktree.
  Dependency pins and existing ordered engine/raylib patches were preserved.
- No physical cold boot, PAM/keyring login, greeter compositor shutdown, real awww
  daemon, physical reconnect or suspend/resume cycle was rerun for this packaging
  pass. The unresolved system-login observation below remains applicable. No
  system login, autostart, shortcut or firmware configuration was changed.

## Login Library import and motion — 2026-11-19 (former source 2.5.1)

See the [Library import and motion report](../docs/LOGIN_COPY_MOTION_TEST_RESULTS.md)
for the 23 CTest checks, 18 interactive editor checks, all-ten-preset Welcome audit,
partial overlay rendering comparison, native preview/mock greetd and renderer
lifecycle verification. Personal preferences and presets were retained.

## Native Astronaut designs — 2026-11-19 (former source 2.5.0)

See [Astronaut validation](../docs/ASTRONAUT_PRESETS_TEST_RESULTS.md) for the ten
editable designs, source comparison, fonts/licenses, GPU blur, input actions and
preset persistence. Reference backgrounds are excluded from the application.

## Subsequent system-login observation — 2026-11-19

A real local greetd login completed and the user's keyring unlocked. A crash was
also recorded in Hyprland/Aquamarine's DRM cleanup when the dedicated greeter
compositor exited after authentication. The desktop still started. This issue
remains open and limits claims of reliable boot/session handoff. Separately reported
machine-level resets have no established causal link to the application; the beta
does not claim to resolve them. Raw system logs and machine identifiers stay local.

## Native login presets and colors — 2026-11-19 (source 2.4.0)

UI-only/complete presets, independent button text styling, RGB input, the screen
eyedropper and color-only suggestions are covered by the
[presets and color controls report](../docs/LOGIN_PRESETS_TEST_RESULTS.md).
The old palette/light switches are retired; existing opacity and layout persist.

## Native login library and editor polish — 2026-11-19 (source 2.3.0)

Shared library filters/inspector controls, visual colours, light/dark wallpaper
palettes, reset backups and pixel widget positions are covered by the
[native login polish report](../docs/LOGIN_POLISH_TEST_RESULTS.md). The digital
clock replaces the retired analog styles. Earlier reports remain historical.

## Native login customization — 2026-11-19 (source 2.2.0)

See [customization validation](../docs/LOGIN_CUSTOMIZATION_TEST_RESULTS.md) for the
unified wallpaper/display page, three styled widgets, magnetic grid, clocks,
interactive preview, native session dropdown and independent font publication.

## Native login refinement — 2026-11-19 (source 2.1.0)

See [refinement validation](../docs/LOGIN_REFINEMENT_TEST_RESULTS.md) for the base
UI editor, preview lifetime repair, native scene stills, independent output
wallpapers, keyring/launcher corrections and local installation. The new system
changes still require a subsequent real login; the user confirmed boot/login on
the previous 2.0.0 implementation.

## Native login screen — 2026-11-19 (source 2.0.0)

See [native login validation](../docs/NATIVE_LOGIN_TEST_RESULTS.md) for the native
canvas/renderer, greetd protocol, export/rollback, real dual-output previews and
local runtime update. Physical cold-boot/PAM validation is recorded separately
from desktop previews and fake IPC tests. The SDDM reports below are historical.

## SDDM native scenes and panorama — 2026-11-19 (source 1.4.0)

See the [scene and panoramic preview report](../docs/SDDM_SCENE_TEST_RESULTS.md)
for real animated-scene delivery, multi-monitor pixel/physical-output checks,
renderer cleanup and failed-selection preservation. Real pre-login deployment
remains a separate phase.

## SDDM visual library and image editor — 2026-11-19 (source 1.3.0)

See the [SDDM library/editor report](../docs/SDDM_LIBRARY_TEST_RESULTS.md) for
automated checks, native greeter/media captures, pixel verification and local
installation results. System-login activation remains a separate phase.

## Cyberpunk header and local update — 2026-11-19 (source 1.2.2)

See the [header and local installation report](../docs/HEADER_TEST_RESULTS.md)
for resize checks and installed-runtime verification. The earlier
[Integrations UI report](../docs/INTEGRATIONS_TEST_RESULTS.md) covers activation
and management routing.

## Community integration — 2026-11-19 (source 1.1.0)

- Reviewed and combined PRs #2, #3, #4 and #6, preserving contributor commits.
  #5 was already closed and superseded by #6. Resolved overlapping build patch
  lists, manifest entries, test records, translations and CLI preference output.
- Follow-up fix: Hyprland output filtering now checks mapped, visible fullscreen
  clients and preserves active-window and application-exclusion policies. Tests
  cover visible/hidden normal and special workspaces, unrelated outputs, span
  coverage, focused clients, excluded applications, maximized and hidden clients.
- Complete Release engine and application builds passed from the existing patched
  dependency tree. Fixed quoted prefix-map flags for source paths containing
  spaces and upgrade validation for an overlapping, already-applied patch prefix.
  The 20-patch engine series also validates against clean pinned source files.
  Dependency pins remain unchanged; pre-existing local dependency edits were
  backed up and retained. CTest supplies runtime dependency paths to its app test.
- **19/19 CTest checks passed**, including catalog, process lifecycle with a fake
  awww daemon, GPU discovery/fallback, fullscreen policy, patch upgrade/preservation,
  preferences, source containment, translations and real Caelestia CLI parity.
- Explicit desktop carousel tests passed in Grid, River, Vertical and Wave:
  persistent release, repeated shortcut taps, arrows/Tab, Enter and Escape;
  default hold-mode release still applies. Personal wallpaper status was unchanged.
- Explicit GUI numeric tests passed for inline and customization controls:
  integer/fractional entry, steppers, limits, invalid/empty input, click-away,
  field-only Escape, keyboard Up and slider endpoints. Screenshots inspected.
  Test input sockets use XDG runtime paths so long source paths stay supported.
- An owned headless output was removed and recreated with the same name. The
  native video renderer retained its PID, restored its layer and resumed changing
  frames. Repeated with an explicit AMD integrated GPU request; DRM fdinfo reported
  `amdgpu` on the requested PCI device. No physical monitor was disconnected.
- Native lifecycle checks passed over a 106-entry local catalog: scene and video
  previews, scene replacement, failed-scene preservation and foreign-process
  preservation. Isolated test renderers were stopped; the personal wallpaper
  process remained unchanged. Workshop assets and session logs are excluded.
- Glyph audit passed for **443 messages across 22 locales**, with zero missing
  glyphs. Installed Caelestia CLI default/hard palette parity tests passed.
- Limits: awww is absent on this workstation, so its real daemon, multi-output
  handoff and mixed-DPI cursor origin were not retested. Panorama remains rejected
  for awww. NVIDIA proprietary offload is not configured/certified by DRI_PRIME.
  Fullscreen visibility policy is covered deterministically; physical standby and
  every live fullscreen/focus/exclusion combination were not replayed here.
- Post-merge local installation passed staging and runtime checks. The installed
  executable reports 1.1.0; the same wallpaper was restored under a new verified
  renderer identity. Its live frame feed returned fresh, changing frames on both
  physical outputs. All existing preference values were preserved; native backend
  and hold-mode carousel remain the defaults. Configuration backup and the prior
  runtime remain local for rollback.
- This is a source/local runtime update. The public downloadable installer remains
  1.0.0; no replacement release installer, shortcut or autostart activation is made.

## Editable transition timing — 2026-11-11

- awww step is limited to 1–100 throughout preferences, hook import and backend
  arguments. Duration remains limited to 0.1–10 seconds and is now displayed in
  seconds rather than milliseconds. Existing oversized settings are bounded.
- Inline and customization timing controls accept direct numeric input and
  provide vector-drawn up/down buttons. Buttons change step by 1 or duration by
  1 second; fractional durations are preserved. Enter/outside click commits,
  Escape cancels only the field, and empty/nonfinite/malformed input is discarded.
- All **16 automated checks passed**, including numeric parsing, decimal comma,
  upper/lower bounds, invalid/nonfinite input and backend argument caps.
- Explicit Hyprland GUI checks passed for both control locations: typing integer
  and fractional values, button changes, keyboard Up, maximum disabled buttons,
  slider endpoints, click-away commit, invalid/empty input preservation and Esc
  keeping the settings/customization dialog open. Native screenshots were
  inspected; arrows use geometry rather than a font glyph.
- Installed the updated runtime with backups. Verified both timing bounds while
  preserving the wallpaper, shortcut configuration and carousel preference.

## Optional persistent carousel — 2026-11-11

- Added **Keep carousel open** beside the carousel shortcut settings. It defaults
  to off and persists independently of shortcut activation or the generated bind.
- Persistent mode ignores modifier-release confirmation, keeps subsequent
  shortcut taps in the same window, and closes on Enter/click confirmation or
  Esc/outside-click cancellation. It has no idle timeout. Both modes support
  arrows and Tab; keyboard rotation preserves the temporary nonfavorite anchor.
- All **16 CTest checks passed**, including catalog/lifecycle, backward wrap,
  grid-row navigation, transient-anchor exclusion and opt-in preference defaults.
- Explicit Hyprland desktop checks passed for all four carousel layouts using
  real virtual-keyboard input and isolated XDG state with a fake awww daemon:
  early shortcut release kept the persistent popup open, another shortcut tap
  advanced the same window, late old releases were ignored, arrows and Tab
  navigated, Enter applied and Esc cancelled. Hold-mode release still confirmed.
  The personal wallpaper and application state were unchanged by these checks.
- The GUI toggle round trip saved both on/off values without creating or changing
  shortcut configuration. Its placement was visually inspected. All 441 messages
  passed glyph checks across 22 languages. Installed the updated runtime with
  backups, retained the existing shortcut and wallpaper, and verified the new
  setting remains off by default.

## awww timing sliders and CLI palette parity — 2026-11-11

- Added Step and Duration sliders directly under the awww transition selector in
  Carousel settings. Values persist to the existing awww preferences and are
  passed as step and seconds; the customize dialog remains available.
- The local-image colour path now calls the installed Caelestia CLI on the media
  file, preserving its smart mode/variant, flavour, thumbnail/quantization cache
  and theme application. The CLI wallpaper hook is suppressed in memory so it
  cannot override GUI transition values or duplicate the imported trailing hook.
  CLI theme hooks remain enabled; no user CLI configuration is rewritten.
- Real CLI adapter tests passed in isolated XDG directories: generated colours
  and metadata matched `caelestia wallpaper -f` exactly for default and hard
  flavours. Theme hooks ran, wallpaper hooks were suppressed only by the adapter,
  wallpaper links updated, and CLI configuration stayed byte-identical.
- Controller lifecycle coverage checks that the CLI adapter receives the actual
  media file and publishes its returned variant instead of generating a preview
  tint. Native scene/video palette generation remains unchanged.
- All **16 CTest checks passed**. Hyprland virtual-pointer checks changed both
  inline sliders and verified persisted values; duration snaps to 100-ms steps.
  The inline controls were visually inspected. Pango checked 439 messages across
  all 22 languages without missing glyphs.
- Installed the updated runtime and reapplied the active image: the complete
  resulting scheme matched the CLI's expected colours and metadata exactly.
  Theme/cursor hooks completed, CLI configuration stayed byte-identical, and the
  previous runtime, preferences and scheme were backed up before handoff.

## Custom awww backend — 2026-11-11

- App rebuilt against the pinned source headers and the installed 1.0 engine/CEF
  libraries; the engine itself was not rebuilt or changed for this feature.
- All **15 CTest checks passed**, including catalog, preferences, parser,
  localization, installer/download checks, the new awww argument/import test,
  and the isolated controller lifecycle test.
- Lifecycle checks used a fake awww daemon and real application supervisor
  processes: CLI import and backups, actual media-path arguments, cursor
  coordinates, image handoff, carousel advance, saved assignment restore, failed launch retaining its
  predecessor, post-hook failure retaining its wallpaper, explicit Stop, and
  preservation of an unrelated process/image all passed. An external wallpaper
  change ended the app's supervisor without clearing the new image. Unsupported
  imports left settings unchanged. This is not a real multi-monitor certification.
- Hyprland/Wayland GUI checks with virtual pointer input passed: the backend
  dropdown, awww transition customization, origin/Y controls, and persisted
  144-FPS slider value. Playback and transition screenshots were visually checked.
- Pango/Cairo checked all 438 messages across 22 languages: no missing glyphs.
  Translation coverage and format checks passed. Technical awww effect/origin
  names remain literal command values.
- Real awww image application on one Hyprland output passed using outer, step 2,
  2-second duration, 144 FPS, cursor origin and Y inversion. The imported trailing
  hook also completed successfully. Native image/video preview windows remained
  functional, and video planning still selected the embedded renderer.
- Installed a separate custom runtime with the original launcher, preferences
  and runtime metadata backed up. The active native image was handed over to
  awww; the original Caelestia CLI configuration remained byte-identical.
- awww daemon startup remains the session's responsibility. Panorama is rejected
  for multiple outputs; mixed-DPI cursor alignment and real multi-output awww
  handoff were not verified. Native image transforms are not implemented by the
  awww backend. The published 1.0 installer was not rebuilt or replaced.

The verified desktop environment is Arch Linux x86_64 with Hyprland and a
two-output setup. Readiness, short survival, shader output, compositor pixels and
UI interaction are different checks; a pass in one is not certification of all
Wallpaper Engine projects, drivers or desktops. Performance measurements below
are observations from the test environment.

## 1.0.0 — Release, icon and installer — 2026-11-05

- Release build and CTest: **13/13 passed**, including catalog, preferences, installer integrity and checksum download helper (valid and tampered payloads).
- Actual packaged installer in isolated HOME/XDG: clean install, upgrade, preserved preferences/backups, live synthetic renderer handoff, failed-upgrade rollback, check mode and uninstall retention all passed. System package queries used the existing test stub with extracted dependency libraries; this is not a fresh-machine pacman installation test.
- Optional Steamworks hash verification and an actual Steam Workshop query passed.
- Native scene/video previews and preservation of an unrelated process passed. All four interface themes completed the graphical smoke sequence; the final header icon was visually inspected and its smoke test repeated. SVG/PNG icon inspected at 256 px. Wayland uses the desktop entry icon; an X11 window-manager icon was not independently verified.
- Full source archive: 12,252 members, safe paths, standalone patch application, and all 109 patched inputs identical to the built worktree.
- Tracked content and packaged payload checked for personal names/home paths: no matches. History audit checked 520 existing blobs without credential-pattern matches or unexpected private files. Canonical repository URLs and upstream attribution are retained. Installed app/renderer have no development RPATH.
- Logs, screenshots, fixtures and runtime artifacts remain local and are excluded from Git. No Workshop assets or user settings are packaged.
- Platform coverage remains Arch Linux x86_64 / Hyprland. Other compositors, Windows/macOS and complete Wallpaper Engine compatibility are not certified. Previous feature tests below remain historical unless explicitly repeated above.

## 0.29.0 — Interface localization audit — 2026-11-03

- Release build and all 12 CTest checks passed. The catalog now contains 429
  entries with all 21 translated columns plus canonical Italian. The source audit
  covers C/C++ and headers, conditional labels, formatted notices, dynamic tables
  and 133 explicitly registered diagnostic prefixes. Unregistered diagnostics,
  untranslated direct UI labels, missing cells and mismatched formats fail checks.
- All catalog entries and diagnostic routes were exercised in all 22 locales.
  Tests verify the reported Steam IPC initialization failure, unknown vendor
  errors, existing errors after a language switch, formatted notification changes
  and stable string lifetimes. UTF-8 notice arguments remain untouched.
- Pango/Cairo audited every message in every locale: zero missing glyphs. Native
  hidden framebuffer captures reproduced the Steam error in all 22 languages
  using a fake SDK, without Steam access or network requests. An English → German
  → English switch relocalized the existing error without pressing Retry.
  English, Arabic and Chinese native captures were visually inspected. Native
  capture replaced compositor screenshots that could be occluded by other apps.
- Fixed Workshop taxonomy labels, appearance/font controls and file picker
  filters are localized. Raw Steam query tags, creator metadata and named artwork
  remain unchanged. Technical error details are retained in the local diagnostic
  log; visible summaries and the log-location label follow the chosen language.
- The lifecycle integration scanned 106 catalog entries, opened native scene and
  video previews and preserved a foreign process during stop. Localization
  tests preserved the existing desktop renderer. The local 0.29.0 runtime was
  installed and restored the saved wallpaper.

Evidence remains under `local/i18n-029/`. These checks establish source coverage,
format safety, glyph availability and the tested rendered paths. They are not a
native-speaker certification of every translation or every possible UI layout.
CLI usage and raw developer/vendor logs are technical output; author content,
font family names, theme names and protocol identifiers are not translated.

## 0.28.0 — Power icon and Arcade refresh — 2026-11-03

- Release application build and all 12 CTest checks passed, including catalog,
  display layout, preferences, translations and Caelestia restoration.
- `arcade_header_integration.py` passed with isolated XDG state and a read-only
  fixture library. All four designs were captured at 1000, 1440 and 2200 pixels
  wide. The compact power hitbox stayed clear of the navigation and right-side
  decoration. Arcade character animation changed captured pixels; reduced motion
  produced identical settled header frames. Screenshots were visually inspected.
- The standalone artwork probe captured all four Arcade backgrounds, a character
  and button contact sheet, and eight chase stages. Sprite rows were validated as
  16 × 16. Small icon controls are round cabinet buttons; text controls have raised
  bezels. The four palettes retain their IDs with brighter, saturated accents.
- `monitor_session_integration.py --desktop` passed: clicking the new power icon
  stopped both owned outputs, exited the library and restored the original test
  palette. Monitor dropdowns, live zoom-out padding, independent palette source,
  failed replacement preservation, duplicate launches and crash reopening passed.
- The lifecycle integration scanned 106 entries, opened native scene/video
  previews and preserved a foreign process during stop. Tests used synthetic
  libraries and preserved the existing desktop renderer and palette.
- The hidden native popup regression passed 32 captures over 20 independent
  colours and all four layouts, retaining plain styling and transparent margins.
  Its initial ownership check overlapped runtime installation; the isolated rerun
  after installation passed with the personal renderer unchanged.
- The local runtime was installed as 0.28.0 and restored the saved wallpaper.

The first still-frame comparison caught compositor resize motion; the final
visual test waits for settled geometry before comparing frames. Character art is
hand-drawn in code, with no extracted game sprites or asset packs. The decoration
is scripted, not playable game logic. Visual checks cover the tested Hyprland
session and fixture library; performance and other desktops are not certified.
Evidence remains under `local/arcade-028/` and is excluded from Git.

## 0.27.0 — Monitor controls and application lifetime — 2026-11-03

- Release engine library and application builds passed. All 12 CTest checks passed,
  including catalog, display layout, preferences,
  Caelestia restoration, translations and installer checks. New assertions cover
  zoom-out geometry, rejection of zero/negative scales, persisted zoom below 100%
  and monitor model/description/connector fallbacks.
- `monitor_session_integration.py --desktop` passed on two Hyprland outputs with
  disposable XDG directories and local images. It verified monitor labels, named
  two-monitor dropdowns, an independently persisted palette source, changes through
  the actual Caelestia settings dropdown, two surviving renderers after a failed
  replacement, and a native 50% zoom frame with black borders and a visible center.
- Four duplicate launch paths exited while the existing library and renderers
  remained alive. Stop and quit closed the library, stopped both owned outputs and
  restored the original test palette. Reopening worked after normal exit and
  SIGKILL. The existing desktop renderers and palette were preserved during tests.
- The standard lifecycle integration scanned 106 catalog entries, opened native
  scene and video previews, and preserved a foreign process during `--stop`.
- Screenshots of monitor selection, Caelestia source selection and the zoomed
  framebuffer were inspected. Small monitor map cards retain connector labels;
  full model, connector and resolution remain available below the map and in the
  expanded dropdown. Evidence and generated fixtures remain under `local/`.
- The ordered engine patch series, including `engine-zoom-out.patch`, passed
  reverse verification without changing the dependency pins or pre-existing
  submodule edits. A standalone source archive passed safe-path validation and
  patch application; all 109 checked patched inputs matched the built worktree.
- The local runtime was installed as 0.27.0 and the saved desktop wallpaper was
  restored successfully. The GitHub repository remained public.

Caelestia upstream and the installed shell were checked: `Colours.qml` is a
singleton consuming one `scheme.json`. The source selector drives that global
palette; independent per-monitor palettes and fork-specific APIs are unsupported.
A disconnected source falls back to the first detected output; a source with no
owned renderer leaves the existing palette unchanged. The stop action reveals an
existing background surface; restarting a previously stopped third-party
background service is outside this change. Graphical checks cover the tested
Hyprland setup and fixture media, not all projects or compositors. Transient
carousel windows and renderer workers retain separate lifetimes from the single
library window. The published beta installer remains the separately named release
linked from the README; source and local runtime are version 0.27.0.

## Documentation cleanup — 2026-10-29

Repository documentation and contributor instructions were rewritten in English.
Personal references and machine-specific session narratives were removed; public
project URLs and upstream attribution remain. Application translations and
runtime behavior were unchanged. Validation for this change is recorded at the
end of this document.

## 0.1–0.2 — Initial integration (2026-10-26)

Initial checks covered catalog discovery, scene preview, application startup,
renderer persistence and panorama output. A preview fit-mode border defect was
corrected. An early persistence attempt ended unexpectedly; a subsequent test
passed, without establishing the original shutdown cause.

Version 0.2 added a persistent mouse-driven window and favorite carousel.
Graphical selector checks used opt-in test modes and did not establish all
desktop effects, fullscreen behavior or display modes. An interrupted early
shortcut run was not counted as passing. Native shortcut integration was tested
on Hyprland Lua; legacy Hyprlang output was generated but not verified on an older
compositor. Workshop browsing/downloading and independent output assignments were
not available at this stage.

## 0.3–0.3.4 — Popup animation (2026-10-26)

Popup checks covered all four layouts, compact transparent surfaces, rounded
masks, enlarged selection, entry/exit fades, repeated advances, wrap, cancellation
and reopening during fade-out. Process and configuration checks separated popup
navigation from desktop application. Later input behavior confirmed only on
modifier release; Esc/window close canceled.

Native alpha-canvas inspection was used where desktop captures contained unrelated
surfaces. Selection zoom extended outside the mosaic while fitting inside the
native popup. Continuous strip movement preserved velocity through rapid input.
One shared test environment crashed during a run; a separate isolated graphical
and session-handoff check completed. These results cover thumbnail selection,
rather than desktop crossfade, which was not implemented in these versions.

## 0.3.5 — Audio response (2026-10-26)

Stereo output-monitor capture, shader/SceneScript/web audio delivery, disabled
capture, web properties and document reload were exercised. Scene and web
playback shut down cleanly in the final regression. Wallpaper sound and reactive
capture remained independent. Full-library compatibility and physical headset
switching were not established.

## 0.4 — UI refresh (2026-10-28)

Release build and catalog/GIF/preferences/popup tests passed. Popup focus tests
ran 3,000 phases for 1, 2, 4 and 21 entries, preserving bounds, normalized weights
and cyclic-wrap invariance. All layouts passed native rapid-repeat, wrap, cancel
and fade-out/session-handoff checks with isolated state and 32 additional advances
per layout. No desktop renderer was started by those popup checks.

Canvas captures covered dark/light library, output selection, playback,
appearance and confirmation. Recoverable trash retained files and `.trashinfo`;
invalid projects and symlinks were rejected. Cross-filesystem GIO trash failure
had no permanent-delete fallback. Mouse injection was blocked by a locked desktop
and was explicitly not counted as passing. Scene preview still used a separate
window and one-monitor selection replaced the renderer group.

## 0.5 — UI redesign (2026-10-28)

Catalog/filter/metadata regressions and the existing unit targets passed. Native
canvas inspection covered a 1263 × 673 tiled surface, inspector, filters, settings
and trash. CJK titles were checked with FreeType/TTC fallback. Video dimensions
came from ffprobe and scene dimensions from projection metadata, rather than
thumbnail guesses.

All popup layouts passed rapid-repeat/cancel/wrap/session checks; Wave end caps
were inspected. Shortcut capture used actual modifiers and temporarily suspended
only the app-managed binding. Real mouse/recorded-key end-to-end checks remained
blocked by the desktop lock. Install validation retained configuration and
restored the running wallpaper with process identity checks.

## 0.6 — Physical calibration (2026-10-28)

Five CTest targets passed, including mixed DPI, alignment, negative offsets, seam
rounding, connector order, rotation, scale, missing size and invalid payloads.
A static HTML gradient on two outputs retained native 1920 × 1080 and
2560 × 1440 resolutions. Across 400 matched physical heights, mean absolute
red-channel difference improved from 18.92 with pixel layout to 0.18 with physical
calibration. The test used isolated state and verified process identities before
cleanup. No compositor geometry was changed.

## 0.7–0.8 — Placement, library and carousel (2026-10-28)

Checks covered live placement, persistence, display controls, library filtering,
favorites, carousel navigation, refresh and recoverable deletion using isolated
fixtures. Runtime replacement preserved settings and display calibration.
Unsupported creator control types remained visible as limitations rather than
being reported as complete implementations.

## Scene interaction and creator properties (2026-10-28)

Seven CTest targets passed after scene-parser/clipping fixes. Cases included
texture padding, malformed JSON recovery and actual GLSL compilation of corrected
UV expressions. SceneScript fixtures exercised init/applyUserProperties,
scriptProperties, visibility/vector/angle setters, effect visibility and world
cursor events. Audio regression passed web, stereo, disabled capture, SceneScript
and clean shutdown.

Workshop project `3257420414` rendered in one-output and physically calibrated
panorama modes. Two cursor positions moved the lens across outputs and exposed
the second video. Final runs had no shader/object-setup/script errors. An initial
fullscreen run did not reach readiness; repeating with the fullscreen application
minimized passed. Advanced event payloads, alpha-pixel picking, custom material
selection and universal visual equivalence remained unverified.

Eight CTest targets then passed creator conditions, combo/numeric validation,
inert HTML labels and UV limits. A nonzero-origin output fixture moved world X
from 192 to 448 as expected. Real-project single/mirror masks rendered without
shader/script errors. At 200% zoom, mean crop errors were 0.008 horizontal and
0.030 vertical color levels, with no black padding. Compound conditions,
file/directory/scenetexture pickers and advanced engine quality settings remained
incomplete.

## 0.9 — UI customization (2026-10-28)

Customization, shortcut configuration and popup checks used isolated settings and
simulated compositor interfaces where appropriate. Native popup and installed
runtime checks preserved process identity, configuration and display calibration.
These checks did not establish every scene's visual compatibility.

## 0.10 — Catalog compatibility and performance (2026-10-28)

An audit launched 102 installed projects in single, mirror and panorama modes:
306 real starts. The first pass found 10 problematic projects; nine corrected
projects were repeated (27/27) and 11 web projects were repeated after the file-URL
fix (33/33). Combined outcome: 303/306, or 101 projects starting in all three modes.
Each case checked readiness plus 0.6 seconds of survival at a 30 FPS target.

Project `3477054430` remained unsupported: null orthogonal projection,
perspective camera and `.mdl` models require 3D rendering/material support.
Seven presets depended on Audio Visualizer `893418273`; local dependency
resolution retained separate preset identity without editing Steam files.
Readiness is not a visual or interaction audit of every effect.

## 0.11 — Inspector, fonts and sound (2026-10-28)

Nine CTest targets passed, including creator JSON volume and `startsilent`.
Catalog startup audit: 100/101 in single mode, with the documented 3D project
excluded. Twelve additional mirror/panorama starts covered audio and
property-linked-volume projects. Final CEF/audio regressions passed after
lifecycle and message-pump changes.

Inspector checks covered HSV selection, live/persisted zoom, creator reset
preserving position, shared display controls and distinct font previews.
Customization covered 10 languages, theme variants, TTF/TTC, layout, shortcuts and
refresh. A 102-slider panel took up to 2.499 ms to draw during concurrent graphics
tests, with 70 FPS observed.

The property audit found 196 colors, 589 sliders, 334 booleans and 119 combos.
Twenty-nine file, nine directory and two scenetexture controls still needed
pickers. A limited visibility parser did not fully interpret 144 compound
conditions. Cross-process localStorage and scene-reloading properties remained
follow-ups. Unrelated renderers can overlap surfaces or consume resources;
tests did not establish them as the cause of application defects.

## 0.12 — Native Workshop (2026-10-28)

Nine CTest targets passed. Real Steam queries covered AND/OR, type/resolution,
author/text pagination, direct ID/link, metadata, page two and unavailable IDs.
Preset `1806366520` downloaded dependency `893418273`. Real downloads of
`3100052627` (35,578,473 bytes) and `1818234419` (217,520 bytes) completed, including
a one-click UI download and automatic library refresh. These checks performed
real subscriptions; they were separate from desktop rendering.

UI checks exercised UTF-8 clipboard editing, resizable/persisted filters,
settings, author details, search and download. Customization covered 10 languages,
10 themes × two variants, fonts and reload; a 102-property panel reached a maximum
0.767 ms draw time with 90 FPS observed. Active-delete fixtures verified favorite
fallback, library fallback, last-wallpaper stop, recoverable trash and rollback
when replacement or trash failed. Clicking during delayed deletion did not queue
an invalid reapply. Workshop shutdown during active requests exited cleanly.

A post-download catalog contained 102 items, 101 recognized/supported, without a
new full rendering audit. Global Steam display-name lookup returned HTTP 401;
author resolution used encountered identities, profile/vanity links or SteamID64
without extracting browser credentials. Ninety-two sampled projects declared
`schemecolor`; absent direct scene references did not prove scripts never used it.
Static thumbnails and successful downloads do not certify Linux rendering.

## 0.13 — Independent outputs, MPRIS and transitions

Nine CTest targets passed; 279 catalog messages covered 22 locales, with advanced
fallback text still partial. Two independent web renderers verified replacing
one without changing the other's PID/start identity, plus group stop/restore.
Iris start/completion was traced.

An isolated DBus/MPRIS player supplied multilingual metadata before renderer
startup. Position 30 seconds and duration 180 seconds were converted correctly
from microseconds. A real scene's two text scripts received the metadata and
rebuilt textures after fixing the separate text-layer event registry. This
verified the MPRIS contract rather than a new Spotify/YouTube playback session.

Input checks covered overlay blocking, shaped Arabic, automatic Workshop filters
and separate switcher/transition previews. A missing previous snapshot skips the
desktop effect. RTL panel mirroring and Spotify favorites import were not provided.

## 0.14 — Transitions, image profiles and navigation (2026-10-29)

Ten CTest targets passed, including UI key/printf checks for 305 messages × 22
locales. Eight effects used 25 captured frames each on the embedded renderer;
old/new orientation, readiness timing and expected black phases passed. Live
brightness/contrast/saturation persisted and reset without PID change.

Text-cache regression compared 1,100 labels against a 1,024-entry cache:
zero differing pixels across 187,909 text pixels. A real scene's live brightness
change increased measured average intensity from 42.21 to 79.19 without restart
or sampled black frames. Global/local playback plans covered all four
combinations for five options; global OFF always won.

A 205-project synthetic UI catalog exercised pagination, 50/100/200 page sizes,
grouped resolutions, image sliders, local playback, splitter, transparency and
all 22 languages. Real read-only Steam queries checked grouped OR resolutions
inside AND, dependencies and two 100-result pages without duplicate IDs. Workshop
UI auto-applied filters and page size; no new thumbnail subscription was performed
in this version. These checks did not repeat the whole project compatibility audit
or establish HDR color management.

## 0.15 — Local media, active anchor and Caelestia (2026-10-29)

Eleven CTest targets passed, including 328 messages × 22 locales. Native carousel
checks verified favorite order, active-item no-op and temporary nonfavorite
anchors. UI transparency at 0/30% left thumbnail/live-scene pixels identical.
Selecting one output preserved the other renderer's identity.

Generated PNG/MP4 imports verified metadata, thumbnails, deduplication, custom
roots and unchanged original SHA-256. Both rendered with an empty asset directory.
The picker response was simulated while import/refresh were real. Sixteen theme
presets and independent display/theme controls passed UI checks.

Caelestia tests covered valid publication, conditional restore, manual edits,
invalid palettes and stale-result cancellation. A real installed CLI generated
more than 30 roles in isolated XDG state and restored its previous palette on
disable. No static wallpaper was set. At this version the seed was the thumbnail;
rendered-frame generation followed in 0.16. PNG/MP4 success does not certify every
accepted codec. The complete 0.14 transition/MPRIS checks were not rerun here.

## 0.16 — Animation customization and transforms (2026-10-29)

Eleven CTest targets passed. Native UI checks covered switcher size, zoom,
entry/exit/movement, inversion, Wave parameters, mouse geometry and previews.
Image fixtures covered X/Y flips, rotation, color transforms, neutral reset and
same-process live updates. Slide/wipe used four directions with configured
1.2-second linear duration.

All four Material You variants generated distinct chromatic primary/surface
roles in dark/light modes. Optional bootstrap from an empty environment installed
materialyoucolor 3.0.4 and Pillow 12.3.0 into a private venv and generated a valid
palette. A red rendered frame with a deliberately blue thumbnail proved the
actual frame was sampled; enable/disable and prior-palette restoration passed.

Carousel order/anchor checks passed with restored zoom. The text-cache comparison
again produced zero differing pixels for 1,100 labels. Panorama transforms remain
per output and do not transform logical scene interaction. Caelestia updates are
event-driven and global, with a separate shell installation.

## 0.17 — Handoff, reset and languages (2026-10-29)

Application/engine builds and 11/11 CTest passed; ordered patches and manifest
hashes matched unchanged upstream pins. A stress test reproduced a missing effect
on one mirrored output in 0.16 while inspector requests overlapped. Separate
snapshots and a shared gate fixed the same test: 808 concurrent inspector writes,
36 intermediate desktop crossfade samples and no black flash, including delayed
old-renderer retirement.

Eight embedded effects passed orientation and live/persist/reset checks. Nine
real scene changes across three projects and single/mirror/panorama modes used
native output snapshots and one shared gate, with 669 concurrent live requests.
The first-start/no-feed case was also corrected.

Native UI checked direct flips, selective/full/already-neutral reset, preserved
position/zoom/playback/creator values and all 22 languages. The 368-message
catalog included 34 previously fallback rows; Pango rendering found zero missing
glyphs with installed fonts. Native-speaker review, RTL panel mirroring and full
backend localization remained outside scope. Earlier real-project checks covered
readiness/completion but did not yet detect compositor-added transformations.

## 0.18 — Compositor isolation and anchors (2026-10-29)

Application/engine builds and 11/11 CTest passed. On Hyprland 0.56.2 with layer
slide/fade enabled, a striped fixture sampled the desktop before the app's gate.
Without the targeted runtime rule: two unexpected changes in 90 samples. With
`wallpaper-studio-background` isolation: zero in 90. An initial test stopped the old
renderer too early and was discarded after correcting child identity checks.

The GL test reproduced RGBA 180,30,60,0 with alpha writes masked, then
180,30,60,255 after defensive composition, restoring original state. A GPU matrix
of 162 combinations covered eight effects, three curves, three origins, relevant
directions and zoom strengths. Endpoints, opaque alpha, expected black phases and
monotonic iris passed. Six native changes also passed without the alpha defense,
so it was not treated as the sole compositor defect explanation.

Twenty-seven real scene changes across three projects/display modes/configurations
passed snapshot comparisons, shared-gate timing and retirement. Minimum frames
per output were 42/39/132; maximum measured interval was 18.2 ms. Effects configured
for 700/350/1200 ms ended within 716/359/1209 ms. Separate 1.2-second slide/wipe
measurements were 1.176–1.203 seconds. These are environment-specific observations.

All four layouts loaded the nonfavorite active thumbnail and skipped its temporary
slot over subsequent wraps without changing favorites. UI reset preserved
position/zoom/playback; all 29 historical presets and six collections persisted.
Pango found zero missing glyphs across 373 messages × 22 locales. The runtime rule
uses Hyprland's Lua API and is recreated at renderer startup after config reload.

## 0.19 — Binary toggles (2026-10-29)

Eleven CTest targets and localization coverage passed. UI checks exercised
resolution alternatives, five playback controls, creator bool/two-option combo
values, display measurement, inversion and AND/OR. Three-option controls remained
menus; independent multi-select values remained independent. Label copies avoided
static-buffer reuse. Tests used read-only apply mode to avoid renderer reloads
and inspected shortcut/integration toggles without enabling bindings or preparing
extras. An initial focus-loss run was repeated successfully with PID focus checks.
No renderer or engine patch change was needed.

## 0.20–0.21 — Theme design and backgrounds (2026-10-29)

Eleven CTest targets passed in each version. Migration checked 32 historical IDs,
mode/font retention and independent scoped palettes. Native UI checks selected
all historical palettes in 0.20, then all eight active Strawberry/2077 palettes
in 0.21, including restart persistence and four carousel previews.

Background import from a path containing spaces/apostrophe copied to XDG,
survived original-file removal and restart, retained the previous image on invalid
input and reset to the theme preset. Reduced motion produced identical skyline
captures 0.5 seconds apart. Width, Pango centering, UTF-8 clipping and preview
issues were corrected and the full targeted UI test repeated successfully.

These were small synthetic libraries, not large-library benchmarks. Imported
backgrounds were static/center-cropped, GIFs used their first frame and transient
popups initially retained earlier geometry with theme colors. A 0.20 install
exposed the executable-identity effect of replacing a live binary (`deleted`
suffix); subsequent handoff used a verified replacement before retiring the old
process. Configuration and prior runtimes were backed up.

## 0.22 — Fonts, Workshop performance and live mute (2026-10-29)

Application/engine Release builds and 11/11 CTest passed. Patch application was
verified in a temporary copy and all manifest SHA-256 values matched. OFL font
sources, commit pins and hashes were checked. UI tests covered contextual font
menus, fixed theme modes, backgrounds/import, restart/reset and four layouts.

A real 100-result Workshop scroll test observed median 90 FPS and zero new text
rasterizations while idle. CPU text measurement created no textures in 3,000
measurements. Eviction testing again produced zero differing pixels across
187,909 text pixels for 1,100 labels in a 1,024-entry cache.

An isolated PulseAudio null-sink web fixture included HTML audio, Web Audio and
an iframe. Global/local mute, reload and page-side unmute attempts measured RMS
0.0; both gates open measured approximately 0.152–0.158. The renderer PID stayed
unchanged. No default audio device was changed. Synthetic browser mute coverage
does not certify every web wallpaper; fullscreen pause was not forced during the
test, though host mute updates execute before the pause branch.

## 0.23 — Four themes and switchers (2026-10-29)

Release build and 11/11 CTest passed. Engine and pins were unchanged from 0.22.
All four themes, 21 palettes and 16 distinct native backgrounds were checked.
Silkscreen provenance/OFL hashes and process-local font registration were verified.
Suggested/general font selection, override toggling and return to theme font
passed.

The theme suite checked hover feedback, Pixel animation, reduced motion,
16 switcher previews and 16 real popups. Theme, palette, effective font and border
pixels matched, including a General Fonts override. Pixel animation changed more
than 20 pixels by over three RGB levels; reduced motion froze the scene within
one-level compositor dithering tolerance. Fixtures contained three synthetic
projects, so this was not a large-library or rendering-compatibility benchmark.
Install handoff verified replacement readiness and process identity before
retirement, with recoverable runtime/configuration backups.

## 0.24 — Arch open beta (2026-10-29)

Application 0.24.0 / release `v0.24.0-beta.1` retained the 0.23 feature set and
engine pins/patches. A targeted audit of 448 prior historical blobs found no
matches for the credential patterns searched, unexpected binaries beyond fonts,
or user-media paths. It was not proof against every possible sensitive value.

The approximately 135 MiB installer was built from allowlisted outputs: app,
engine, CEF resources/locales, kissfft, helpers, fonts and notices including CEF
`CREDITS.html`. Installed RPATHs were relative and did not reference the development
build directory. System dependencies remained Arch packages, with glibc >= 2.44.
Steamworks preparation separately verified pinned archive/library SHA-256 and ABI
symbols without executing npm/JavaScript.

Twelve CTest targets passed, including seven installer contract cases covering
integrity, tampering/duplicates, unexpected entries, traversal, process identity,
atomic writes and rollback. `beta_install_integration.py` passed isolated
HOME/XDG install, CLI, real Steamworks download/checksum, real Workshop search,
upgrade with preferences/backups, check mode and uninstall preserving data.
An active synthetic-image handoff verified the new renderer before retiring the
old one. A missing-project restore failure kept the old renderer alive and
restored launcher/menu/receipt/configuration intact.

The environment was not a clean Arch VM. HOME/XDG were fresh, but missing package
database entries corresponded to extracted Arch dependencies used by the build.
Only `pacman -Q` was simulated; actual `sudo pacman -S` was not exercised. Loader,
app, Steam network, renderer, filesystem and handoff were real. Other machines
and drivers remain beta-testing scope.

The extracted installer runtime also passed the complete theme suite, all
16 backgrounds, font override, hover/reduced motion, 16 previews and 16 actual
popups. Image/video metadata, deduplication and import passed. Web mute measured
RMS 0.0 when muted and approximately 0.153 when open, with the same PID.

The full source archive was checked without `.git`: 12,239 entries, safe paths,
original submodule pins and standalone patch application. All 107 modified inputs
matched the build worktree byte for byte. The uninitialized optional upstream
test262 corpus was excluded and was not required by the build. No certification
is claimed for other compositors, Windows/macOS or every Workshop project.

## Running checks

After a configured build with its runtime dependencies available:

```sh
ctest --test-dir build --output-on-failure
```

Graphical scripts require an unlocked desktop and, where applicable, Hyprland,
ydotoold and grim. Run desktop input tests one at a time. Tests that apply a
wallpaper must use isolated state and verify owned PID/start/executable before
cleanup. Steam tests may perform real subscriptions/downloads; inspect each
script's options and fixture requirements before running it.

Representative targeted checks:

```sh
python3 tests/local_library_integration.py --help
python3 tests/transition_graphics_integration.py --help
python3 tests/transition_handoff_integration.py --help
python3 tests/theme_rework_integration.py --help
python3 tests/web_mute_integration.py --help
python3 tests/beta_install_integration.py --help
```

## Documentation cleanup validation

- `ctest --test-dir build --output-on-failure`: **12/12 passed** using the
  existing configured build; application source and binaries were unchanged.
- All 11 tracked Markdown documents checked for personal names and absolute
  home paths; no matches. Canonical GitHub project URLs retain the account name.
- Local Markdown link targets validated; all resolved. Tracked project text
  checked for removed personal identifiers; no matches.
- All 17 patch SHA-256 hashes matched `build-manifest.json`; submodule pins and
  pre-existing vendor worktree modifications were preserved.
- `git diff --check`: passed. No new graphical or Workshop-download integration
  run was needed for the documentation change. Historical installer and desktop
  results above remain attributed to their original versions.

This cleanup updates the current source tree. Earlier Git commits and already
published beta archives retain their original content.


## Repository rename and independent runtime check — 2026-10-30

- Renamed the GitHub repository to `WallpaperStudio`, verified the repository ID was
  preserved and visibility remained public, and updated `origin`, public guide
  links, the repository homepage and beta release-note links.
- Removed an inspected user-local WallpaperX installation, its application-menu
  entry, launchers, autostart entry and inactive legacy service. Configuration and
  startup files were backed up locally before removal. Steam library content was
  outside the removed application directories.
- Before signaling WallpaperX processes, verified PID, start time and executable;
  used pidfds to prevent PID reuse. Final scan found no remaining WallpaperX
  processes. Wallpaper Studio retained the same live PID/start/executable, status,
  configuration hashes and independent Steamworks library hash. Its process maps
  and runtime links had no dependency on the removed installation.
- After removal, the installed application read its catalog successfully
  (106 entries in the verification environment). A read-only Workshop query
  reached Steam initialization but could not connect because the Steam client was
  not running. A successful online Workshop query is therefore not claimed.
- Validation: **12/12 CTest passed** using the existing configured build; local
  documentation links resolved, all three beta release assets used the renamed
  repository URL, and `git diff --check` passed. No application code, engine
  patches, upstream pins or release binaries changed.

## 0.25 — Independent switcher themes and Arcade (2026-10-30)

- Release build and **12/12 CTest passed**, including catalog, preferences,
  popup lifecycle/motion, process-related persistence and translation coverage.
  Added normalization/migration checks proving UI changes preserve independent
  switcher theme/palette preferences and reject palettes from other themes.
- Updated the graphical theme suite on the active Wayland compositor:
  **16/16 in-app previews and 16/16 actual popups passed** across four themes and
  four layouts. Actual popup UI themes deliberately differed from switcher themes.
  Checked theme/palette trace values, border colors, opaque decorative margin
  pixels, scoped palette counts, palette recall, font override behavior and
  continued separation between preview thumbnails and desktop rendering.
- All 16 app backgrounds produced distinct preview samples within their theme.
  Arcade animation changed **100 pixels** by more than three RGB levels in the
  exposed background sample; reduced motion produced **zero channel difference**.
  The sample now covers the exposed star field rather than a static cabinet row.
  Strawberry button hover feedback remained visible.
- The standalone `theme-art-graphics-test OUTPUT_DIRECTORY` target exported
  eight full-size Strawberry/Arcade compositions and eight chase stages in one
  contact sheet. Visually inspected the simplified rabbit, cakes, neon/prize
  cabinets, power pellet, frightened ghosts, capture scores and returning eyes.
- Native scene and video previews survived their lifecycle smoke checks; a
  foreign process with a matching recorded start time was preserved by Stop.
  The current catalog contained 106 entries. Isolated image/video imports,
  metadata, deduplication, configurable library paths and original-file hashes
  passed. UI tests preserved the personal desktop renderer throughout.
- Installed the verified 0.25 executable locally with configuration/binary
  backups. Started the same wallpaper successfully before retiring its previous
  renderer; verified PID, start time and executable and used pidfds for signaling.
  The installed selector opened successfully. No autostart or shortcut was enabled.
- Limits: graphical results cover the tested Linux/Wayland environment only.
  The arcade chase is a scripted decorative loop, not an interactive maze game.
  UI fonts and reduced motion remain shared settings. Reference images are not
  shipped; the published 0.24 beta installer has not been replaced by this change.
  Existing engine/raylib patch worktrees and upstream pins were preserved.

## 0.26 — Default palettes and plain switchers (2026-10-30)

- Release build and **12/12 CTest passed**. Default now provides **20 palettes,
  10 light and 10 dark**, with stable existing IDs. Preference tests cover
  palette-driven mode, all Default colors, independence from UI changes,
  migration from every old themed palette and removal of retired theme keys.
- The interactive theme suite selected all 20 Default palettes and checked their
  mode. It also passed the 16 background samples, scoped font overrides and
  Arcade motion/reduced-motion checks. Visually inspected light Porcelain and
  the captured plain switcher canvases. Primary text/surface contrast across all
  20 Default palettes was at least **9.07:1** in the palette definitions.
- That interactive run was interrupted by pointer movement before the switcher
  controls section; a complete interactive rerun is not claimed. Added a
  capture-only hidden-surface option so native graphical checks need no desktop
  input. `switcher_colors_integration.py` passed **32 native popup captures**:
  all 20 colors, with four representative light/dark colors across all four
  layouts. Verified fixed Default styling, independent color persistence,
  expected border colors and transparent top margins without decoration bands.
  These captures exercise native OpenGL popup rendering without mapping the
  windows; live compositor placement/focus is not covered by this run.
- The catalog contained 106 entries. Native scene/video preview smoke tests and
  foreign-process preservation passed. Isolated graphics checks preserved the
  personal renderer and never applied their thumbnail fixtures to the desktop.
- Installed 0.26 locally with binary/configuration backups. The same wallpaper
  started successfully before retiring the previous renderer, verifying PID,
  start time and executable and signaling with pidfds. Opened the new selector.
  Other UI themes remain available; switcher artwork and its Theme control are
  removed. Engine/raylib worktrees and pins remain unchanged. No autostart or
  shortcut changes and no replacement public beta installer were made.

## Output hotplug (2026-11-08)

- Release build and **13/13 CTest passed**; the ordered patch series including
  `engine-output-hotplug.patch` validated with `apply-patch-series.py --check`.
- On Hyprland 0.57 a renderer was started with `--screen-root` on a headless
  output created by `hyprctl output create headless`. Removing the output closed
  the layer surface and removed the viewport; the process stayed alive. Creating
  an output with the same name restored the `wallpaper-studio-background` layer and
  two captures one second apart differed, confirming the frame loop resumed.
- Reported trigger: a monitor that signals a DisplayPort disconnect during DPMS
  standby previously left its renderer alive without a surface while `--status`
  still reported it as running.

## Visible fullscreen pause (2026-11-08)

- On Hyprland 0.57 with a fullscreen window in a special workspace and another
  on a different monitor, a renderer on a headless output with the default
  "pause on fullscreen" policy kept producing new frames (three captures two
  seconds apart all differed); the previous build froze (identical captures).
- Reported trigger: one fullscreen window anywhere paused the wallpapers on all
  monitors, including fullscreen windows in hidden special workspaces.

## Rendering GPU selection (2026-11-08)

- Release build and **14/14 CTest passed**, including the new `render-gpu` test
  for render-node listing, pci.ids names and fallback for missing devices.
- Arch with Radeon RX 7900 XTX (0000:03:00.0) and Radeon 610M (0000:12:00.0):
  a video renderer started with `--studio-gpu pci-0000_12_00_0` used about
  **138 MiB** of `drm-memory-vram` on the 610M and about **10 MiB** on the
  7900 XTX, read from `/proc/PID/fdinfo`.
