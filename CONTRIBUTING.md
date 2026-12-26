# Contributing to Wallpaper Lab

Start with the [build instructions](README.md#build-from-source) and the
[architecture overview](docs/ARCHITECTURE.md). The supported development target
is Arch Linux x86_64. Desktop checks currently focus on Hyprland. The selector
and renderer share the same executable.

## Choose a change

- Use the issue forms for reproducible bugs and feature proposals. See the
  [security policy](SECURITY.md) for private reports.
- Keep a pull request focused. Describe who encounters the problem and how to
  reproduce it. Write repository documentation and code comments in English.
- Preserve the four layouts and distinguish the selector’s thumbnail from the
  applied desktop wallpaper. Check long translated strings, keyboard navigation,
  scaling and reduced motion where applicable.
- Keep upstream pins in Git submodules. Record changes to the engine or raylib
  as ordered patches. Add each patch to the build sequence and its SHA-256 to
  the build manifest. Preserve upstream licenses.
- Keep private assets, logs, screenshots and builds under ignored local paths or
  temporary XDG directories. Use synthetic media for shared test cases.

## Test your branch

A fresh recursive checkout needs the dependencies listed in the README and
network access for the pinned CEF download. Build and run the test suite with
`BUILD_JOBS=2 ./scripts/build.sh`. Adjust parallelism for available memory.

For a configured build, rerun focused checks with commands such as

```sh
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure -R 'catalog|awww|beta-installer|release-inputs'
git diff --check
```

The installer, downloader and release-input tests also run separately with
Python 3.11 or newer, Git, a C compiler and binutils. They use disposable files.

```sh
python3 -B tests/beta_installer_test.py
python3 -B tests/download_helper_test.py
python3 -B tests/release_inputs_test.py
```

Run relevant graphical checks on a test desktop. Read each script’s help and
header first. Some tests apply wallpapers, send input or require a Steam
session. Do not enable startup, shortcuts or a display manager as a routine
test step. Keep backups before changing configuration.

## Submit results

Explain what passed, what was skipped and any known limits. Include the
compositor, GPU, monitor layout, quality settings and workload for performance
changes. Measure selector and renderer separately. For UI changes include
before and after examples with synthetic media. Remove personal data before
posting. Update affected documentation and tests in the same change.

See [release checks](docs/RELEASING.md) for beta packaging and the
[code of conduct](CODE_OF_CONDUCT.md) for community expectations.
