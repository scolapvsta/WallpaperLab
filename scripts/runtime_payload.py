"""Common staging for the developer installer and the public beta archive."""
import gzip
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
CEF_RELEASE = ('libcef.so', 'libvk_swiftshader.so', 'v8_context_snapshot.bin', 'vk_swiftshader_icd.json')
CEF_RESOURCES = ('chrome_100_percent.pak', 'chrome_200_percent.pak', 'resources.pak', 'icudtl.dat')


def cache_path(build, key):
    for line in (build / 'CMakeCache.txt').read_text().splitlines():
        if line.startswith(key + ':'):
            return Path(line.split('=', 1)[1]).resolve()
    raise RuntimeError(f'{key} missing in {build}. Reconfigure the build first.')


def check_elf_paths(runtime):
    """Treat empty search components as current-directory lookups."""
    for path in runtime.rglob('*'):
        if path.is_symlink():
            raise RuntimeError(f'Linked payload entry: {path}')
        if not path.is_file():
            continue
        with path.open('rb') as binary:
            if binary.read(4) != b'\x7fELF':
                continue
        dynamic = subprocess.check_output(['readelf', '-d', path], text=True, env=os.environ | {'LC_ALL': 'C'})
        for line in dynamic.splitlines():
            if '(RUNPATH)' in line or '(RPATH)' in line:
                paths = line.split('[', 1)[1].split(']', 1)[0].split(':')
                if set(paths) - {'$ORIGIN', '$ORIGIN/lib', '$ORIGIN/lib64', '$ORIGIN/deps'}:
                    raise RuntimeError(f'Unsafe ELF search path in {path.name}: {paths}')
            if '(NEEDED)' in line and '/' in line:
                raise RuntimeError(f'Absolute or relative ELF dependency in {path.name}: {line}')


def stage_runtime(runtime, app, engine):
    if (cache_path(app, 'CMAKE_HOME_DIRECTORY') != ROOT or
            cache_path(engine, 'CMAKE_HOME_DIRECTORY') != ROOT / 'vendor/engine' or
            cache_path(app, 'ENGINE_BUILD') != engine.resolve()):
        raise RuntimeError('Build directories do not match this checkout and engine.')
    cef = cache_path(engine, 'CEF_ROOT')
    if cef.parent != engine.resolve() / 'cef':
        raise RuntimeError('Unexpected CEF distribution directory.')
    for build, component in ((app, 'app'), (engine, 'engine-library')):
        subprocess.run(['cmake', '--install', build, '--prefix', runtime, '--component', component], check=True)

    for folder, files in [('Release', CEF_RELEASE), ('Resources', CEF_RESOURCES)]:
        for name in files:
            shutil.copy2(cef / folder / name, runtime / name)
    (runtime / 'locales').mkdir()
    for locale in (cef / 'Resources/locales').glob('*.pak'):
        if re.fullmatch(r'[A-Za-z0-9-]+(?:_(?:FEMININE|MASCULINE|NEUTER))?\.pak', locale.name):
            shutil.copy2(locale, runtime / 'locales' / locale.name)
    if not (runtime / 'locales/en-US.pak').is_file():
        raise RuntimeError('Missing Chromium fallback language pack.')

    # CMake pads uninstalled kissfft RUNPATH with colons. Strip the padding
    # from staged copies only, keeping the engine build tree unchanged.
    lib = runtime / 'lib'
    lib.mkdir()
    with tempfile.TemporaryDirectory() as work:
        script = Path(work) / 'remove-rpath.cmake'
        script.write_text('file(RPATH_REMOVE FILE "$ENV{STAGED_LIBRARY}")\n')
        for source in (engine / 'lib').glob('libkissfft-float.so*'):
            if not re.fullmatch(r'libkissfft-float\.so(?:\.\d+)*', source.name):
                continue
            target = lib / source.name
            shutil.copy2(source, target)
            subprocess.run(['cmake', '-P', script], env=os.environ | {'STAGED_LIBRARY': str(target)}, check=True)
    if not (lib / 'libkissfft-float.so').is_file():
        raise RuntimeError('Missing kissfft runtime.')
    for name in ('wallpaper-lab', 'liblinux-wallpaperengine-lib.so', 'libcef.so'):
        subprocess.run(['strip', '--strip-unneeded', runtime / name], check=True)

    licenses = runtime / 'licenses'
    licenses.mkdir()
    for source, dest in [('LICENSE', 'GPL-3.0.txt'), ('THIRD_PARTY.md', 'THIRD_PARTY.md'),
                         ('assets/LICENSE.hellpaper', 'LICENSE.hellpaper'), ('assets/LICENSE.raylib', 'LICENSE.raylib')]:
        shutil.copy2(ROOT / source, licenses / dest)
    for name in ('LICENSE.txt', 'README.txt'):
        shutil.copy2(cef / name, licenses / ('CEF-' + name))
    with (cef / 'CREDITS.html').open('rb') as credits, gzip.open(licenses / 'CEF-CREDITS.html.gz', 'wb') as zipped:
        shutil.copyfileobj(credits, zipped)
    shutil.copytree(ROOT / 'vendor/engine/src/External/kissfft/LICENSES', licenses / 'kissfft')
    check_elf_paths(runtime)
