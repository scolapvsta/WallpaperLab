# Wallpaper Lab open beta — Arch Linux x86_64

Version: **0.32.0-beta.1** (the executable reports the complete beta version).
This is a testing release, not stable 1.0. It includes all features formerly
labeled through 2.5.1. The version reset does not reset preferences or presets.
See [status and known issues](STATUS.md) before enabling system login.
The package includes the native app, patched renderer, web support and themed
switchers, optional awww/Caelestia controls and the native login editor with ten
Astronaut UI presets. greetd, Hyprland and administrator authentication are required
only when publishing the optional login screen for boot. Installing this package
alone does not activate it. Settings, wallpaper libraries, Steam account data and credentials
are excluded.

This beta restores a native wallpaper frame per connected output in Single,
Mirror and Span without requiring a desktop shell integration. An existing
unmodified Wallpaper Lab background entry using `--restore` is backed up and
migrated. Edited startup files remain user-controlled. See the
[session guide](USER_GUIDE.md#session-start-and-resource-settings) for file locations
and recovery. A fresh installation leaves startup disabled.

Aspect-ratio filters are available in Playback, Library and Login screen.
Settings → Integrations offers the optional greetd packages. Installation and
publishing the login draft remain separate actions.

## Resource use

Open **Settings → General** for optional wallpaper-only startup and the
lightweight selector. Use **Settings → Playback** for internal resolution
and GPU power saving. Reapply the wallpaper to change renderer settings.
[Session and quality guide](USER_GUIDE.md#session-start-and-resource-settings)
covers compatibility, defaults and trade-offs.

The installer streams the payload during verification and extraction. By
default it installs Chromium's US English fallback and matching system language
packs. Add `--all-cef-locales` if this installation serves multiple browser
locales. All Wallpaper Lab translations remain available in either case.
Chromium remains a required library for the integrated web renderer. Its complete
third-party notices are in `licenses/CEF-CREDITS.html.gz` (read with `zcat`).

The selector opens while missing video dimensions are read in the background.
Subsequent scans reuse the dimensions
of files whose size and modification time match. The Workshop preview cache
targets 32 MiB plus any excess needed by the displayed result page. Native
login stills target 24 MiB. Both contain regenerable previews only.

## Install

1. Update Arch normally before testing; the build needs glibc >= 2.44.
2. Use `Wallpaper-Lab-0.32.0-beta.1-Arch-x86_64.run` from a verified build or
   the matching tag when available under [Releases](https://github.com/scolapvsta/WallpaperLab/releases).
   A source version alone does not establish that a binary has been published.
3. From a terminal in that folder, run:

   ```sh
   bash Wallpaper-Lab-0.32.0-beta.1-Arch-x86_64.run
   ```

Run as your desktop user. The installer asks before installing missing Arch
packages through sudo/pacman. It does not perform an unattended system upgrade.
It offers to prepare Workshop support by downloading the separate Valve runtime
from the pinned steamworks.js package; both archive and library hashes are
checked, and no npm/JavaScript code is executed. Internet is needed for missing
packages and this optional download. This is a third-party Valve component with
its own terms, not an app source dependency covered by GPL.

Open **Wallpaper Lab** from your applications menu. The launcher is
`~/.local/bin/wallpaper-lab`; use that absolute path if `.local/bin` is not on PATH.
The installer writes the full path of the flask SVG into the application
menu entry when creating or updating a managed installation. This also applies to the **Super**
launcher in Caelestia. No manual icon edit or desktop shortcut is required.

Full desktop operation is verified on Hyprland. The installer warns on other
desktops; it does not install a compositor or modify its configuration.

For Workshop, open Steam, sign in with an account owning Wallpaper Engine, and
install Wallpaper Engine via Steam. The app detects its library/assets. The
Steam runtime alone does not grant access to the game or its Workshop content.
An existing native Steam install is recommended for this release; Flatpak Steam
catalog paths are detected, but native Steam API connectivity under Flatpak has
not been certified.

## Updates and rollback

Run the selected beta installer in the same way. Installers replace the runtime
only after validation; they do not compare versions numerically. Moving from a
legacy 1.x/2.x installation to 0.25.0-beta.1 therefore retains configuration,
wallpapers and personal login presets. This is a feature-continuation upgrade.
A previously published system login bundle is separate. Provision the matching
[administrative helper](LOGIN_SCREEN.md#install-the-trusted-login-component) before using **Apply at next boot**
to update that bundle after checking the new runtime in Live preview.

Both installers stage new runtimes under
`$XDG_DATA_HOME/wallpaper-lab/releases/` (default data root `~/.local/share`).
The developer installer marks its releases separately. They share an installer
lock, a launcher and the active receipt in `wallpaper-lab/installation.json`.
An unknown or modified launcher stops the operation before execution. The
installer keeps customized menu entries and icons.

Close old selector windows before an upgrade. If a wallpaper is active, the
installer checks the replacement on each recorded output before retiring the
previous native or awww process. It checks PID, start time, executable and
command role. A failed replacement restores previous settings and running
state. Runtime directories are retained. The installer saves previous managed
files, settings and state under `wallpaper-lab/installer-backups/`.

Upgrades preserve the startup preference and shortcuts. An existing managed
startup opt-in gains the Hyprland user target hook described in the
[user guide](USER_GUIDE.md#session-start-and-resource-settings).

For a manual rollback, the simplest option is to rerun the previous trusted
installer. To use a backup instead, close the selector and run
`~/.local/bin/wallpaper-lab --stop`. Choose a backup containing both
`launcher` and `installation.json`. Check that its referenced runtime still
exists. Restore the launcher with mode 0755 and the matching receipt with mode
0600, then run `~/.local/bin/wallpaper-lab --restore`. Leave current preferences
in place and never copy an old PID record into the live state directory.

## Verify or uninstall

```sh
sha256sum -c SHA256SUMS
bash Wallpaper-Lab-0.32.0-beta.1-Arch-x86_64.run --check
bash Wallpaper-Lab-0.32.0-beta.1-Arch-x86_64.run --uninstall
```

`--check` verifies the embedded payload, dependencies and CLI, without replacing
an installation or downloading Steamworks. `--uninstall` stops this app's current
renderer and removes the matching beta launcher and unchanged menu resources.
A developer installation or a mismatched receipt stops the removal. Preferences,
imported wallpapers, release backups, startup hooks, shortcuts and the separate
login deployment remain in place. Disable any integrations you no longer want
in Settings before removing the launcher.

Other flags: `--no-launch`, `--skip-steam`, `--yes` (accept installer prompts;
pacman may still request authentication/confirmation). Dependencies remain normal
system packages. The installer intentionally does not remove them on uninstall.

## Troubleshooting and feedback

- **Library/GLIBC symbol missing:** update Arch fully, install the dependency list
  printed by the installer, then retry. Do not partially upgrade glibc alone.
  This rolling-release binary may require a rebuilt release after future SONAME
  changes; an AppImage-like compatibility promise is not made.
- **Workshop unavailable:** check Steam is open, ownership and game installation;
  rerun installer without `--skip-steam`. The app checks Steam ownership itself.
- **UI does not open:** launch from a terminal. Installer launch output is saved
  in `$XDG_STATE_HOME/wallpaper-lab/beta-launch.log` (default `~/.local/state`).
- **Background not supported:** report its public Workshop ID and project type.
  Not all scene/SceneScript features from Windows Wallpaper Engine are supported.
- **Other desktop:** include compositor/version; Hyprland is the tested baseline.

Use the repository bug-report form. Include app/compositor/GPU versions and
reproduction steps, and review any logs before sharing. Reports are manual;
no telemetry or automatic log upload is added by the installer.

## Release links and history

Check the exact version on the release page. GitHub's `/releases/latest`
endpoint is for stable releases and does not select this beta. The downloadable
helper is pinned to the release beside it and checks the matching checksum.
Old tags/assets remain available for traceability, including the former `v1.0.0`
experimental snapshot; their version strings are historical, not a stability claim.
