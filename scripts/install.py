#!/usr/bin/env python3
"""Stage a developer build and publish through the same transaction as the beta."""
import fcntl
import json
import os
from pathlib import Path
import runpy
import shutil
import tempfile

from release_version import release_version
from runtime_payload import ROOT, cache_path, stage_runtime

# The public installer must also work as a self-contained zip bootstrap.
installer = runpy.run_path(str(ROOT / 'scripts/beta-install.py'))


def local_libraries(stage, runtime):
    # Reuse an existing Steamworks library without fetching credentials or content.
    candidates = []
    if os.environ.get('WALLPAPER_LAB_STEAM_API'):
        candidates.append(Path(os.environ['WALLPAPER_LAB_STEAM_API']))
    if runtime:
        candidates.append(runtime / 'lib/libsteam_api.so')
    for candidate in candidates:
        if candidate.is_absolute() and candidate.is_file():
            shutil.copy2(candidate, stage / 'lib/libsteam_api.so')
            break
    portable = ROOT / 'local/sysroot/usr/lib'
    if portable.is_dir():
        (stage / 'deps').mkdir()
        for source in portable.glob('*.so*'):
            if source.is_file():
                shutil.copy2(source, stage / 'deps' / source.name)


def main():
    if os.geteuid() == 0:
        raise SystemExit('Run the developer installer as your desktop user.')
    app = Path(os.environ.get('WALLPAPER_LAB_APP_BUILD', ROOT / 'build')).resolve()
    engine = cache_path(app, 'ENGINE_BUILD')
    version = release_version(json.loads((ROOT / 'build-manifest.json').read_text()))
    data = Path(os.environ.get('XDG_DATA_HOME') or Path.home() / '.local/share').resolve()
    base = data / 'wallpaper-lab'
    launcher = Path.home() / '.local/bin/wallpaper-lab'
    base.mkdir(parents=True, exist_ok=True)
    with (base / 'installer.lock').open('a') as lock:
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            raise SystemExit('Another installer is running.')
        runtime, _ = installer['installation'](base, launcher)
        with tempfile.TemporaryDirectory(prefix='.dev-stage-', dir=base) as tmp:
            stage = Path(tmp)
            stage_runtime(stage, app, engine)
            local_libraries(stage, runtime)
            installer['validate_runtime'](stage, version)
            installer['publish'](base, launcher, data, stage, version,
                                 (ROOT / 'assets/wallpaper-lab.svg').read_bytes(), developer=True)


if __name__ == '__main__':
    main()
