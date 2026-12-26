#!/usr/bin/env python3
"""Opt-in hidden CEF test for project resources and enforced CSP, entirely offline."""
import argparse
import json
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import time

from PIL import Image


def fixture(project):
    project.mkdir()
    (project / 'project.json').write_text(json.dumps({
        'type': 'web', 'title': 'Offline resource fixture', 'file': 'index.html'}))
    assets = project / 'Risorse locali 日本'
    assets.mkdir()
    (assets / 'fogli di stile è.css').write_text('#style { background: #e62823 }')
    (assets / 'dati città.json').write_text('{"value":"città 東京","color":"#2934dc"}', encoding='utf-8')
    (assets / 'script città.js').write_text('''
document.getElementById('script').style.background = '#2dcd32';
fetch('Risorse locali 日本/dati città.json').then(response => {
    if (!response.ok) throw Error(response.status);
    return response.json();
}).then(result => {
    if (result.value === 'città 東京') document.getElementById('fetch').style.background = result.color;
});
''', encoding='utf-8')
    # A data: frame violates frame-src 'self' in both modes. Its violation
    # event exposes the page's actual enforced policy without any network URL.
    (project / 'index.html').write_text('''<!doctype html>
<meta charset="UTF-8">
<style>
body { margin: 0; height: 100vh; display: grid; background: #151515;
       grid-template-columns: 1fr 1fr; grid-template-rows: 1fr 1fr }
</style>
<link rel="stylesheet" href="Risorse locali 日本/fogli di stile è.css">
<body>
<div id="style"></div><div id="script"></div><div id="fetch"></div><div id="policy"></div>
<script>
document.addEventListener('securitypolicyviolation', event => {
    if (event.effectiveDirective !== 'frame-src' || event.disposition !== 'enforce') return;
    const directives = event.originalPolicy.split(';').map(d => d.trim().split(/\\s+/));
    const sources = directives.find(d => d[0] === 'default-src').slice(1);
    const local = ["'self'", "data:", "blob:", "'unsafe-inline'", "'unsafe-eval'"];
    const external = sources.filter(source => !local.includes(source)).sort().join(' ');
    if (directives.some(d => d[0] === 'connect-src')) return;
    const policy = document.getElementById('policy');
    if (!external) policy.style.background = '#ebc81e';
    if (external === 'https: wss:') policy.style.background = '#b742dc';
});
const frame = document.createElement('iframe');
frame.hidden = true;
frame.src = 'data:text/html,offline';
document.body.appendChild(frame);
</script>
<script src="Risorse locali 日本/script città.js"></script>
''', encoding='utf-8')


def check(app, root, network, runtime):
    case = root / ('opt-in' if network else 'default')
    case.mkdir(parents=True, exist_ok=True)
    env = os.environ | {f'XDG_{key}_HOME': str(case / key) for key in ('DATA', 'STATE', 'CONFIG', 'CACHE')}
    env.update(HOME=str(case), XDG_RUNTIME_DIR=runtime, TMPDIR=runtime)
    if os.environ.get('WAYLAND_DISPLAY') and os.environ.get('XDG_RUNTIME_DIR'):
        env['WAYLAND_DISPLAY'] = str(Path(os.environ['XDG_RUNTIME_DIR']) / os.environ['WAYLAND_DISPLAY'])
    libs = [str(app.parent / folder) for folder in ('.', 'lib', 'deps') if (app.parent / folder).is_dir()]
    if env.get('LD_LIBRARY_PATH'):
        libs.append(env['LD_LIBRARY_PATH'])
    env['LD_LIBRARY_PATH'] = ':'.join(libs)
    project = case / '42000'
    fixture(project)
    feed = case / 'feed'
    feed.mkdir()
    cmd = [app, '--render', '--assets-dir', project, '--fps', '30', '--volume', '0',
           '--no-fullscreen-pause', '--no-audio-processing', '--window', '0x0x640x360',
           '--scaling', 'stretch', '--lab-hidden', '--lab-feed-dir', feed, '--lab-project', project,
           '--lab-parent', str(os.getpid())]
    if network:
        cmd.append('--lab-web-network')
    expected = {'css': (230, 40, 35), 'js': (45, 205, 50), 'fetch': (41, 52, 220),
                'csp': (183, 66, 220) if network else (235, 200, 30)}
    with (case / 'renderer.log').open('w') as log:
        proc = subprocess.Popen([*cmd, project], env=env, cwd=app.parent,
                                stdout=log, stderr=log, start_new_session=True)
        pid_dir = Path('/proc', str(proc.pid))
        start = (pid_dir / 'stat').read_text().rsplit(')', 1)[1].split()[19]
        try:
            until = time.monotonic() + 18
            frame = None
            mismatches = list(expected)
            while time.monotonic() < until:
                if proc.poll() is not None:
                    raise AssertionError(f'Renderer exited with {proc.returncode}. See {log.name}')
                temp = feed / 'request.tmp'
                temp.write_text(json.dumps(dict(path=str(project), output='default', transition=True)))
                temp.replace(feed / 'request.json')
                time.sleep(.15)
                file = feed / 'frame-default.bin'
                if not file.exists():
                    continue
                raw = file.read_bytes()
                magic, pid, width, height, count = struct.unpack('=5I', raw[:20])
                if pid != proc.pid or count < 4:
                    continue
                assert (magic, width, height) == (0x574c4631, 640, 360)
                frame = Image.frombytes('RGB', (width, height), raw[20:])
                pixels = [frame.getpixel((x, y)) for y in (90, 270) for x in (160, 480)]
                mismatches = [name for (name, rgb), pixel in zip(expected.items(), pixels)
                              if max(abs(a - b) for a, b in zip(rgb, pixel)) >= 20]
                if not mismatches:
                    break
            if frame is not None:
                frame.save(case / 'frame.png')
            if mismatches:
                raise AssertionError(f'{case.name}: failed {mismatches}. See {case}')
            print(case.name, 'external CSS, external JS, local JSON and enforced CSP passed', flush=True)
        finally:
            if proc.poll() is None:
                assert (pid_dir / 'exe').resolve() == app
                assert (pid_dir / 'stat').read_text().rsplit(')', 1)[1].split()[19] == start
                proc.terminate()
                proc.wait(10)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--app', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    root = Path(tempfile.mkdtemp(prefix='resources-', dir=args.output.resolve()))
    print('Evidence:', root, flush=True)
    for network in (False, True):
        with tempfile.TemporaryDirectory(prefix='wl-web-') as runtime:
            check(args.app.resolve(), root, network, runtime)
