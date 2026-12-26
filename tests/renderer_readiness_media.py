#!/usr/bin/env python3
"""Exercise the embedded renderer using hidden windows, synthetic projects and a private MPRIS bus."""

import argparse
from contextlib import contextmanager
import json
import os
from pathlib import Path
import struct
import statistics
import subprocess
import sys
import tempfile
import time


def identity(process):
    root = Path('/proc', str(process.pid))
    return (root / 'exe').resolve(), (root / 'stat').read_text().rsplit(')', 1)[1].split()[19]


@contextmanager
def child(cmd, env, log):
    with log.open('w') as stream:
        process = subprocess.Popen(cmd, stdout=stream, stderr=stream, env=env)
        owner = identity(process)
        try:
            yield process
        finally:
            if process.poll() is None:
                assert owner[0] == Path(cmd[0]).resolve() and identity(process) == owner
                process.terminate()
                try:
                    process.wait(6)
                except subprocess.TimeoutExpired:
                    assert identity(process) == owner
                    process.kill()
                    process.wait(3)


def fixture(root, name):
    project = root / name
    project.mkdir()
    scene = name.startswith('scene')
    target = project / ('scene.json' if scene else 'clip.mp4')
    (project / 'project.json').write_text(json.dumps({
        'title': name, 'type': 'scene' if scene else 'video', 'file': target.name,
    }))
    if scene:
        target.write_text(json.dumps({
            'camera': {'center': '0 0 0', 'eye': '0 0 1', 'up': '0 1 0'},
            'general': {'orthogonalprojection': {'width': 320, 'height': 180}, 'clearcolor': '0 0 0'},
            'objects': [],
        }))
    elif name in ('empty', 'corrupt'):
        target.write_bytes(b'' if name == 'empty' else b'invalid test video')
    else:
        source = 'anullsrc' if name == 'audio' else 'color=red:s=320x180:r=25'
        subprocess.run(['ffmpeg', '-v', 'error', '-f', 'lavfi', '-i', source, '-t', '2',
                        '-threads', '1', target], check=True)
    return project


def run_case(root, app, env, name, effect=1, transition_only=False):
    project = fixture(root, name)
    ready = project / 'ready'
    requests = root / 'requests'
    requests.write_text('')
    cmd = [app, '--render', '--ready-file', ready, '--assets-dir', project, '--fps', '60',
           '--no-fullscreen-pause', '--no-audio-processing', '--volume', '0',
           '--window', '0x0x320x180', '--scaling', 'stretch', '--lab-hidden', '--lab-project', project]
    if not transition_only and name in ('video', 'scene-opt-in', 'scene-no-bus'):
        cmd.append('--lab-media-metadata')
    if name == 'scene-default':
        # A stale inherited variable must not bypass the renderer's explicit flag.
        env = env | {'WALLPAPER_LAB_MEDIA_METADATA': '1'}
    if name == 'scene-no-bus':
        env = env | {'DBUS_SESSION_BUS_ADDRESS': 'unix:path=' + str(root / 'missing-bus')}
    trace = project / 'trace.log'
    if name == 'scene-opt-in':
        # The first position reply arrives well after one transition duration.
        (root / 'delay').touch()
    if name in ('video', 'scene-opt-in'):
        snapshot = project / 'old.bin'
        snapshot.write_bytes(struct.pack('=5I', 0x574c4631, 0, 1, 1, 0) + bytes((0, 255, 0)))
        env = env | {'WALLPAPER_LAB_TRANSITION_TRACE': str(trace)}
        cmd.extend(['--lab-transition', json.dumps({'default': {
            'effect': effect, 'duration': 0.7, 'file': str(snapshot),
        }})])
    log = project / 'renderer.log'
    with child([*cmd, project], env, log) as proc:
        until = time.monotonic() + 10
        while not ready.exists() and proc.poll() is None and time.monotonic() < until:
            time.sleep(.025)
        if name in ('audio', 'corrupt', 'empty'):
            assert not ready.exists() and proc.poll() == 1, f'{name} must fail before readiness. See {log}'
            assert 'Video ended before' in log.read_text() or 'no selected video track' in log.read_text(), log
            print(name, 'rejected before readiness', flush=True)
            return
        assert ready.exists() and ready.read_text().strip() == str(proc.pid), log
        if name == 'scene-opt-in':
            start = time.monotonic()
            while (root / 'delay').exists() and time.monotonic() - start < 1:
                time.sleep(.025)
            assert not (root / 'delay').exists(), requests
            time.sleep(1.15)
            assert 'completed' in trace.read_text(), 'slow MPRIS player blocked the transition'
            time.sleep(max(0, 4.5 - (time.monotonic() - start)))
        else:
            time.sleep(1.3 if name == 'video' else .4)
        assert proc.poll() is None, log
        calls = [line.split() for line in requests.read_text().splitlines()]
        if name == 'scene-opt-in':
            assert {'Metadata', 'PlaybackStatus'} <= {key for _, key in calls}, calls
            polls = [float(t) for t, key in calls if key == 'Position']
            assert 2 <= len(polls) <= 3 and all(b - a >= 1.85 for a, b in zip(polls, polls[1:])), polls
        else:
            assert not calls, (name, calls[:6])
        if name == 'video':
            samples = [json.loads(line) for line in trace.read_text().splitlines() if line.startswith('{')]
            final = samples[-1]
            r, g, b, _ = final['rgba']
            assert final['progress'] == 1 and r > 200 and max(g, b) < 40, samples
            if transition_only:
                return final | {'effect': effect}
            print('transition', final, flush=True)
        print(name, 'ready, MPRIS requests', len(calls), flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--app', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--transition-repeats', type=int, default=0,
                        help='only measure the eight video transition effects this many times')
    args = parser.parse_args()
    app = args.app.resolve(strict=True)
    args.output.mkdir(parents=True, exist_ok=True)
    root = Path(tempfile.mkdtemp(dir=args.output.resolve(), prefix='renderer-'))
    print('Evidence', root, flush=True)
    env = {k: v for k, v in os.environ.items() if not k.startswith('WALLPAPER_LAB_')}
    env['HOME'] = str(root)
    for key in ('DATA', 'STATE', 'CONFIG', 'CACHE'):
        env[f'XDG_{key}_HOME'] = str(root / key)
    paths = [str(app.parent / sub) for sub in ('.', 'lib', 'deps')]
    if env.get('LD_LIBRARY_PATH'):
        paths.append(env['LD_LIBRARY_PATH'])
    env['LD_LIBRARY_PATH'] = ':'.join(paths)
    if args.transition_repeats > 0:
        results = []
        for trial in range(args.transition_repeats):
            for effect in range(1, 9):
                case = root / f'trial-{trial}-effect-{effect}'
                case.mkdir()
                results.append(run_case(case, app, env, 'video', effect, transition_only=True))
        (root / 'results.json').write_text(json.dumps(results, indent=2))
        for key in ('elapsed_ms', 'max_gap_ms', 'frames'):
            values = [sample[key] for sample in results]
            print(key, 'median', statistics.median(values), 'max', max(values))
        return
    service = Path(__file__).with_name('media_metadata_integration.py')
    with child([sys.executable, service, app, root, '--service', '--count'], env, root / 'service.log') as proc:
        deadline = time.monotonic() + 6
        while not (root / 'service-ready').exists():
            assert proc.poll() is None and time.monotonic() < deadline, root / 'service.log'
            time.sleep(.05)
        for name in ('empty', 'corrupt', 'audio', 'video', 'scene-default', 'scene-no-bus', 'scene-opt-in'):
            run_case(root, app, env, name)


if __name__ == '__main__':
    if len(sys.argv) > 1 and sys.argv[1] == '--private-session':
        del sys.argv[1]
        main()
    else:
        config = Path(__file__).with_name('renderer_bus.conf')
        os.execvp('dbus-run-session', ['dbus-run-session', '--config-file=' + str(config),
                                       '--', sys.executable, __file__,
                                       '--private-session', *sys.argv[1:]])
