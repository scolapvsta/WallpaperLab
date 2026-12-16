"""Opt-in hidden editor test. Exercise the real still path without live preview."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time
from PIL import Image, ImageDraw

app = Path(sys.argv[1]).resolve()
colors = [(230, 40, 35), (45, 205, 50), (41, 52, 220), (235, 200, 30)]


def check(root, width, height, video=False):
    env = os.environ | {f'XDG_{key}_HOME': str(root / key) for key in ('DATA', 'STATE', 'CACHE', 'CONFIG')}
    library = root / 'media'
    library.mkdir(parents=True)
    env.update(WALLPAPER_LAB_LIBRARY=str(library), WALLPAPER_LAB_UI_HIDDEN='1', WALLPAPER_LAB_UI_READ_ONLY='1')
    def run(*args):
        data = subprocess.check_output([app, *args], env=env, timeout=30)
        return json.loads(data) if data.strip() else None

    image = Image.new('RGB', (width, height))
    draw = ImageDraw.Draw(image)
    for n, rgb in enumerate(colors):
        x, y = width * (n % 2) // 2, height * (n // 2) // 2
        draw.rectangle((x, y, x + width // 2, y + height // 2), fill=rgb)
    fixture = root / 'corners.png'
    image.save(fixture)
    if video:
        clip = root / 'fade.mp4'
        subprocess.run(['ffmpeg', '-v', 'error', '-loop', '1', '-i', fixture, '-t', '3',
                        '-vf', "drawbox=c=black:t=fill:enable='lt(t,0.9)'",
                        '-pix_fmt', 'yuv420p', '-threads', '2', clip], check=True)
        fixture = clip
    run('--library-path', 'local', library)
    source = run('--import', fixture)[0]
    run('--login', 'set', json.dumps(dict(enabled=True, mode='mirror', source=source)))
    state = root / 'STATE/wallpaper-lab/login-screen'
    with subprocess.Popen([app, '--login-editor'], env=env, stdout=subprocess.DEVNULL) as ui:
        try:
            def scratch():
                paths = list(root.rglob('preview-*'))
                if env.get('XDG_RUNTIME_DIR'):
                    runtime = Path(env['XDG_RUNTIME_DIR'])
                    paths.extend(runtime.glob(f'wallpaper-lab-*/login-captures/preview-{ui.pid}-*'))
                return paths
            until = time.monotonic() + 25
            while time.monotonic() < until:
                assert ui.poll() is None, 'editor exited before capture'
                still = next((state/'stills').glob('*.png'), None)
                if still and not scratch():
                    break
                time.sleep(.05)
            assert still, 'no still published'
            with Image.open(still) as frame:
                w, h = frame.size
                assert (w, h) == (width, height), frame.size
                for n, rgb in enumerate(colors):
                    point = (w * (9 if n % 2 else 1) // 10, h * (9 if n // 2 else 1) // 10)
                    actual = frame.getpixel(point)
                    assert max(abs(a-b) for a,b in zip(actual,rgb)) < 18, (point, actual, rgb)
            assert not scratch(), 'renderer scratch directory leaked'
            for children in Path(f'/proc/{ui.pid}/task').glob('*/children'):
                for pid in children.read_text().split():
                    stat = Path('/proc', pid, 'stat')
                    if stat.exists():
                        assert stat.read_text().rsplit(')', 1)[1].split()[0] != 'Z', 'zombie renderer'
            print(f'{w}x{h}: four corner colors and renderer cleanup passed')
        finally:
            ui.terminate()
            ui.wait(timeout=10)


with tempfile.TemporaryDirectory(prefix='wallpaper-lab-stills-') as tmp:
    for size in [(1280,720), (400,720), (1200,400)]:
        check(Path(tmp) / str(size[0]), *size)
    check(Path(tmp) / 'video', 640, 360, video=True)
