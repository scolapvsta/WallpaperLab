"""Opt-in XDG session restore using one synthetic wallpaper and an isolated HOME."""
import argparse
import io
import struct
import json
import os
from pathlib import Path
import subprocess
import time
from PIL import Image

parser = argparse.ArgumentParser()
parser.add_argument('--app',type=Path,required=True)
parser.add_argument('--output',type=Path,required=True)
parser.add_argument('--gpu',help='PCI tag for explicit renderer and Mesa software fallback checks')
args = parser.parse_args()
app = args.app.resolve()
root = args.output.resolve()
root.mkdir(parents=True,exist_ok=False)
launcher = root/'.local/bin/wallpaper-lab'
launcher.parent.mkdir(parents=True)
launcher.symlink_to(app)
env = os.environ | {f'XDG_{key}_HOME': str(root / key) for key in ('DATA','STATE','CONFIG','CACHE')}
env.update(HOME=str(root), XDG_CONFIG_DIRS=str(root/'empty'), LD_LIBRARY_PATH=f'{app.parent}:{app.parent}/lib')
personal = Path.home()/'.local/bin/wallpaper-lab'
before = subprocess.check_output([personal,'--status'])
settings = root/'CONFIG/wallpaper-lab/settings.json'


def run(*arguments):
    return subprocess.check_output([launcher,*arguments],env=env,timeout=60,text=True)


def status():
    return json.loads(run('--status'))


try:
    layout = json.loads(run('--display-layout'))
    output = next(iter(layout['renderer']))
    picture = root/'sample.png'
    Image.new('RGB',(960,540),(36,92,128)).save(picture)
    selected = json.loads(run('--import',picture))[0]
    doc = json.loads(settings.read_text()) if settings.exists() else {}
    doc.update(path=selected,mode='single',screen=0,monitor_wallpapers={output:selected},
               lightweight=True,fps=90,render_scale=50,muted=True,theme_scoped_v3=True)
    if args.gpu:
        doc["render_gpu"] = args.gpu
    settings.parent.mkdir(parents=True,exist_ok=True)
    settings.write_text(json.dumps(doc))
    original = settings.read_bytes()
    run('--session-start')
    assert not status()['alive']
    assert json.loads(run('--autostart','on'))['enabled']
    generator = Path('/usr/lib/systemd/user-generators/systemd-xdg-autostart-generator')
    if generator.exists():
        generated = root/'generated'
        generated.mkdir()
        subprocess.run([generator,generated,generated,generated],env=env,check=True)
        units = [u for u in generated.glob('*.service') if '--session-start' in u.read_text()]
        assert len(units)==1 and str(launcher) in units[0].read_text()
        print('XDG autostart service generated')
    # Systemd on plain Hyprland may only receive the two compositor sockets.
    session_env=env.copy()
    session_env.pop('XDG_SESSION_TYPE',None)
    session_env.update(PULSE_SERVER='unix:'+str(root/'missing-audio'),SDL_AUDIODRIVER='dummy')
    subprocess.run([launcher,'--session-start'],env=session_env,timeout=60,check=True)
    time.sleep(1)
    first = status()
    assert first['alive'] and first['outputs'][output]['path']==selected
    process = Path('/proc',str(first['pid']))
    cmd = (process/'cmdline').read_bytes().decode().split('\0')
    assert '--render' in cmd and '--lab-lightweight' in cmd
    assert cmd[cmd.index('--lab-scale')+1]=='50' and cmd[cmd.index('--fps')+1]=='30'
    run('--session-start')
    assert status()['pid']==first['pid']
    assert settings.read_bytes()==original and not (root/'STATE/wallpaper-lab/selector.lock').exists()
    if args.gpu:
        assert cmd[cmd.index('--lab-gpu')+1]==args.gpu
        log = root/'STATE/wallpaper-lab/renderer.log'
        print(next(line for line in log.read_text().splitlines() if 'OpenGL renderer:' in line))
        # Force EGL onto the Mesa software path for this replacement only.
        mesa = Path('/usr/share/glvnd/egl_vendor.d/50_mesa.json')
        assert mesa.exists()
        software = env | {'__EGL_VENDOR_LIBRARY_FILENAMES': str(mesa),
                          'LIBGL_ALWAYS_SOFTWARE': '1', 'LP_NUM_THREADS': '1'}
        failed = subprocess.run([launcher,'--apply',selected],env=software,timeout=45,capture_output=True)
        assert failed.returncode and 'refusing fallback renderer' in log.read_text()
        after = status()
        assert after['alive'] and (after['pid'],after['start'])==(first['pid'],first['start'])
        assert settings.read_bytes()==original
        print('Forced software fallback rejected, original renderer preserved')
    assert not json.loads(run('--autostart','off'))['enabled']
    assert status()['pid']==first['pid']
    run('--stop')
    if args.gpu:
        # The previous renderer's shutdown must not overwrite the failed attempt.
        assert 'refusing fallback renderer' in log.read_text()
    run('--session-start')
    assert not status()['alive']
    if len(layout['outputs'])==1:
        state=root/'STATE/wallpaper-lab'
        cached=state/'startup-frame.bin'
        # Use the palette capture without publishing to the real shell.
        (state/'integrations').mkdir(exist_ok=True)
        (state/'integrations/caelestia-runtime.json').write_text('{"python":"/usr/bin/false"}')
        doc.update(caelestia_enabled=True,render_scale=100)
        settings.write_text(json.dumps(doc))
        run('--autostart','on')
        cached.write_bytes(struct.pack('=4I',1,640,360,len(selected))+selected.encode()+bytes(640*360*3))
        for mode in ['legacy','cached','truncated']:
            if mode=='truncated':
                cached.write_bytes(cached.read_bytes()[:32])
            before_cache=cached.read_bytes()
            result=subprocess.run([launcher,'--session-start'],env=session_env,timeout=60,check=True,capture_output=True)
            assert status()['alive']
            assert (b'startup frame submitted' in result.stderr)==(mode=='cached')
            data=cached.read_bytes()
            version,w,h,length,size=struct.unpack('=5I',data[:20])
            assert version==2 and size<=4*1024*1024 and len(data)==20+length+size
            assert data[20:20+length].decode()==selected
            assert (cached.stat().st_mode & 0o777)==0o600
            with Image.open(io.BytesIO(data[20+length:])) as image:
                assert image.size==(w,h) and image.format=='JPEG'
                image.verify()
            output_info=layout['outputs'][0]
            if sorted((output_info['width'],output_info['height']))==[1080,1920]:
                assert sorted((w,h))==[1080,1920]
            if mode=='cached':
                assert data==before_cache
            run('--stop')
        run('--autostart','off')
        assert not cached.exists()
        print('Startup cache resolution, reuse, invalidation and cleanup passed')
    print('Restore, duplicate suppression, disable and settings preservation passed')
finally:
    run('--stop')
    assert before==subprocess.check_output([personal,'--status'])
