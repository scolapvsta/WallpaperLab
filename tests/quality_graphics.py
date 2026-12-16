"""Opt-in native rendering check. Use a staged runtime and isolated XDG data."""
import argparse
import json
import os
from pathlib import Path
import struct
import subprocess
import time

from PIL import Image, ImageDraw

parser = argparse.ArgumentParser()
parser.add_argument('--app', type=Path, required=True)
parser.add_argument('--output', type=Path, required=True)
args = parser.parse_args()
app = args.app.resolve()
root = args.output.resolve()
root.mkdir(parents=True, exist_ok=True)
env = os.environ | {f'XDG_{key}_HOME': str(root / key) for key in ('DATA','STATE','CONFIG','CACHE')}
env['LD_LIBRARY_PATH'] = f'{app.parent}:{app.parent}/lib'
colors = [(230, 40, 35), (45, 205, 50), (41, 52, 220), (235, 200, 30)]


def check(kind, percent, limit=None):
    fixture = root / f'{kind}-{percent}-{limit or "native"}'
    # A 4:3 limit on a 16:9 source must retain its aspect ratio.
    w, h = (640,360) if limit else (960,540)
    fixture.mkdir(exist_ok=True)
    target = fixture / ('index.html' if kind == 'web' else 'test.mp4')
    (fixture/'project.json').write_text(json.dumps(dict(type=kind, file=target.name, title='Resolution fixture')))
    if kind == 'web':
        # The colors are only shown when Chromium really uses the smaller viewport.
        tiles = ''.join(f'<div style="background:rgb{c}"></div>' for c in colors)
        target.write_text('<style>body{display:none;margin:0;height:100vh;'
                          'grid-template-columns:1fr 1fr;grid-template-rows:1fr 1fr}'
                          f'@media(width:{w*percent//100}px) and (height:{h*percent//100}px)'
                          '{body{display:grid}}</style>' + tiles)
    else:
        frame = Image.new('RGB',(960,540))
        draw = ImageDraw.Draw(frame)
        for n, rgb in enumerate(colors):
            x, y = 480*(n%2), 270*(n//2)
            draw.rectangle((x,y,x+479,y+269),fill=rgb)
        frame.save(fixture/'frame.png')
        subprocess.run(['ffmpeg','-y','-loglevel','error','-loop','1','-i',fixture/'frame.png',
                        '-t','2','-pix_fmt','yuv420p','-threads','2',target],check=True)
    feed = fixture/'feed'
    feed.mkdir(exist_ok=True)
    cmd = [app,'--render','--assets-dir',fixture,'--fps','30','--volume','0','--no-fullscreen-pause',
           '--no-audio-processing','--window','0x0x960x540','--scaling','stretch','--lab-hidden',
           '--lab-feed-dir',feed,'--lab-project',fixture]
    if limit:
        cmd.extend(['--lab-resolution',limit])
    if percent != 100:
        cmd.extend(['--lab-scale',str(percent),'--lab-lightweight','--disable-particles',
                    '--disable-parallax','--disable-mouse'])
    with (fixture/'log').open('w') as log:
        proc = subprocess.Popen([*cmd,fixture],env=env,stdout=log,stderr=log)
        pid_dir = Path('/proc',str(proc.pid))
        start = (pid_dir/'stat').read_text().rsplit(')',1)[1].split()[19]
        try:
            until = time.monotonic()+18
            last = None
            while time.monotonic()<until:
                assert proc.poll() is None, fixture/'log'
                temp = feed/'request.tmp'
                temp.write_text(json.dumps(dict(path=str(fixture),output='default',transition=True)))
                temp.replace(feed/'request.json')
                time.sleep(.15)
                file = feed/'frame-default.bin'
                if not file.exists():
                    continue
                raw = file.read_bytes()
                magic, pid, w, h, count = struct.unpack('=5I',raw[:20])
                if pid != proc.pid or count < 4:
                    continue
                assert (magic,w,h)==(0x574c4631,960,540)
                frame = Image.frombytes('RGB',(w,h),raw[20:])
                last = [frame.getpixel((x,y)) for y in (54,486) for x in (96,864)]
                if all(max(abs(a-b) for a,b in zip(actual,rgb)) < 20 for actual,rgb in zip(last,colors)):
                    print(kind,percent,limit,'full-size output, four corners passed',flush=True)
                    break
            else:
                raise AssertionError((fixture,last))
        finally:
            if proc.poll() is None:
                assert (pid_dir/'exe').resolve()==app
                assert (pid_dir/'stat').read_text().rsplit(')',1)[1].split()[19]==start
                proc.terminate()
                proc.wait(10)


for kind in ['video','web']:
    for scale in [100,75,50]:
        check(kind,scale)
    check(kind,100,'640x480')
    check(kind,75,'640x480')
