# Installer and packaging checks

The 0.32.0-beta.1 development build was tested on Arch x86_64 using CEF
156.0.35 and a local dependency prefix. Tests used temporary HOME and XDG
directories. No package-manager transaction, live Steam request, personal
desktop change or login deployment was performed in this test pass.

| Check | Result |
| --- | --- |
| Focused CTest | Catalog, awww lifecycle, beta installer, downloader and release inputs passed. |
| Installer contracts | 14 tests passed, including wrong command roles, stale temporary links, modified launcher and menu resources, rollback after failed publication and mixed developer/beta receipts. |
| Real awww supervisor with fake daemon | A failed restore kept the old PID and receipt. A successful upgrade changed PID and retained the wallpaper. A renderer subsequently started by the preceding installed binary was recognized and stopped. |
| Developer installation | The staged CLI reported the expected version and source revision and returned an empty isolated catalog. The staged ELF audit passed before adding developer-only libraries. |
| Release inputs | Four fixtures passed for staged and unstaged changes, hash mismatch, unrecorded patch changes and unsafe ELF paths. The current engine and raylib trees matched their reconstructed patch queues. |
| Source packaging | The revised packager exported a clean checkout of the preceding release at `c5d50e1`. Its checksum passed, 12,433 archive members passed path checks and 165 patched input comparisons matched. A separate minimal archive of the new patch queues passed 183 input comparisons. |
| Workflow checks | The local Python contract checks passed, the workflow and issue forms parsed as YAML, and the GIF timing fixture passed with AddressSanitizer and UndefinedBehaviorSanitizer. |

The initial 0.32.0-beta.1 candidate at `2f17a74` passed the clean-source
audit with 12,466 members and 185 matching patch inputs. Both SHA-256 files
verified. Its stripped runtime passed private Web resource and renderer checks.
The offline installer test confirmed source identity, absence of Steamworks,
installation, upgrade with preferences and backup, integrity mode, ELF search
paths and uninstall with retained user data. Package queries were stubbed and
dependency libraries were supplied by an extracted Arch prefix.

A packaged Xvfb run reproduced an intermittent missed Ctrl+F when Control was
released before the end of the same event batch. The follow-up records
modifiers at key press. The input test submits the chord without a delay.
The hosted GIF test also needed its pinned raylib headers explicitly checked out.

At `2be385e`, the corrected candidate passed both checksum checks and all
seven offline installer checks. Its 12,466 source archive entries passed path
validation and 186 patch inputs matched. The packaged Xvfb test passed Ctrl+F,
and the hosted contract job passed. The installed binary also passed the
private Web resource, renderer readiness and media metadata checks. In a
private Sway session, rejecting a corrupt MP4 preserved the running video.

The clean Arch build exposed an undeclared build dependency on GLM headers.
The source build instructions and the Arch CI container now request `glm`.
This header-only dependency is not required by the binary installer.

At `d57115e`, all seven offline installer checks and both checksums passed.
The source audit again found 12,466 safe entries and 186 matching patch inputs.
The packaged binary passed 50 rotating gallery and catalog cases. The Arch
job compiled the engine, then failed to link CEF without XComposite and
XDamage. The CI and source build lists now include these libraries and XFixes,
matching the binary dependency list.

At `1b33a4f`, the clean Arch job linked successfully. CTest reported 30
passes and an expected skip for the unavailable Caelestia CLI. The subsequent
Xvfb step timed out reopening Settings after the first view. The updated
driver waits for the app to report the target pointer coordinates before
sending a single click. Xvfb now allocates its own display where supported
to avoid concurrent server collisions. Four simultaneous local runs with
one CPU and one software rasterizer thread each passed all views and chords.
The application code did not change for this test adjustment.

The follow-up job at `5eaa607` exposed the underlying failure. The selector
expected a Settings click at x = 1336 but the reported pointer stopped at
x = 1279. A 1280 × 800 Xvfb display reproduced those exact coordinates with
the old 1440 × 900 default window. The selector now fits the initial window to
the monitor while respecting its 1000 × 720 minimum. Full local input runs
passed at 1280 × 720, 1280 × 800, 1366 × 768 and 1600 × 1000, including an
explicit assertion that the initial window fits. The CI fixture requests
1280 × 800 to retain coverage of this regression.

Repeat both packaging commands and the archive audit on the final release
commit as described in [the release checklist](RELEASING.md). Full hosted checks,
real compositor handoff and a clean pacman installation require
separate evidence.
