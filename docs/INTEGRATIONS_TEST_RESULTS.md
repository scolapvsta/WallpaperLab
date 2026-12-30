# Caelestia Shell 2.7 palette validation — 2026-12-30

Tested the updated helper with Wallpaper Studio 0.34.0-beta.7 on Arch Linux,
Hyprland, Caelestia Shell 2.7.0, libcaelestia 0.1.0 and materialyoucolor 3.0.4.

- Before the fix, the native parser rejected the published scheme. It lacked
  50 of 95 required roles. The shell logged a regeneration from its default
  wallpaper and overwrote the file despite a successful controller write.
- The new CTest palette check failed on the original generator. After the fix,
  all 37 CTest checks passed, including catalog, publication/restore, awww
  lifecycle and CLI parity. The installed native parser accepted 24 generated
  schemes across two input colors, four presets and three brightness settings.
  Each preset resolved to a valid dynamic flavour.
- Refreshing the selected source with the existing renderer changed the bar
  from blue to pink on both 2560 × 1440 and 1920 × 1080 outputs at scale 1.
  The shell retained the published scheme without new regeneration warnings.
  All 71 previous color values, renderer identity and settings were preserved.
- The installed lifecycle check found 142 entries, opened scene and video
  previews and preserved an unrelated process. No desktop replacement was
  requested. A legacy Python Caelestia installation was not tested live.

# Shared Integrations UI validation — 2026-11-19

Development version: 1.2.1. Arch Linux x86_64 / Hyprland Wayland.
The existing SDDM greeter and desktop renderer behavior is unchanged.

## Behavior

Settings contains independent Caelestia and SDDM switches. The Integrations
launcher tab follows Workshop and exists only while at least one integration is
enabled. Its sidebar contains only enabled integrations. Caelestia configuration
and SDDM wallpaper/login controls moved here from Settings. SDDM retains its health
check before enabling controls. Disabling the visible panel selects the remaining
integration. Disabling the last returns the main page to Library without closing
an open Settings dialog. Previously saved integration preferences are preserved.

## Checks

- Release build succeeded, including the optional Caelestia helpers now copied
  alongside the development binary as they already are in installed runtimes.
- CTest: all 20 tests passed, including catalog, process lifecycle, preferences,
  localization, Caelestia publication/restore and SDDM staging/rollback checks.
  The Caelestia legacy fixture explicitly overrides the optional helper path so
  it remains isolated when a real helper exists beside the test executable.
- Native lifecycle integration passed: 106 catalog entries, native scene/video
  preview startup and preservation of an unrelated process on Stop.
- `tests/integrations_ui_integration.py`: real launcher, pointer input and isolated
  XDG paths tested no integrations, Caelestia only, SDDM only and both enabled;
  navigation placement, saved palette/preset changes, disabling the current panel,
  hiding the last tab while retaining Settings, re-enabling saved preferences,
  and preventing the library search shortcut from entering a hidden search field.
- Screenshots of activation settings and the separate management panels were
  inspected at 1400 × 900. The page uses the existing scrollable panel controls.
- Python syntax and `git diff --check` passed. Existing localization is reused.

The UI test substitutes only Caelestia dependency preparation with a local fixture;
there is no active wallpaper in its isolated state and no palette is published to
the user's shell. Real Caelestia publication behavior remains covered by CTest.
SDDM activation in the UI test uses the real installed Qt6 greeter in test mode.
The earlier [SDDM media report](SDDM_TEST_RESULTS.md) records image/GIF/video playback;
media backend behavior was not changed for this UI reorganization.

Screenshots, logs and generated data remain under ignored `local/` directories.
The development preview is separate from the installed user launcher. No system
SDDM settings, autostart entries or shortcuts were enabled or modified.
