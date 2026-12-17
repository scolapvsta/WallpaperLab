"""Opt-in XDG session restore using synthetic wallpapers and an isolated HOME."""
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
        log = root/'STATE/wallpaper-lab'/('renderer-'+output+'.log' if len(layout['outputs'])>1 else 'renderer.log')
        print(next(line for line in log.read_text().splitlines() if 'OpenGL renderer:' in line))
        # Force EGL onto the Mesa software path for this replacement only.
        mesa = Path('/usr/share/glvnd/egl_vendor.d/50_mesa.json')
        assert mesa.exists()
        software = env | {'__EGL_VENDOR_LIBRARY_FILENAMES': str(mesa),
                          'LIBGL_ALWAYS_SOFTWARE': '1', 'LP_NUM_THREADS': '1'}
        log = root/'STATE/wallpaper-lab/renderer.log'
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
    state = root/'STATE/wallpaper-lab'
    folder = state/'startup-frames'
    screens = layout['outputs']
    names = [screen['name'] for screen in screens]
    assert names
    second = root/'other.png'
    Image.new('RGB',(960,540),(150,55,35)).save(second)
    other = json.loads(run('--import',second))[0]
    # Give Span two unmistakable halves. Mirror and Single use solid colours.
    panorama = root/'panorama.png'
    canvas = Image.new('RGB',(3840,1080),(36,92,128))
    canvas.paste((150,55,35),(1920,0,3840,1080))
    canvas.save(panorama)
    wide = json.loads(run('--import',panorama))[0]
    doc.update(caelestia_enabled=False,render_scale=100,lightweight=False,fps=30,
               monitor_wallpapers={name:other if i%2 else selected for i,name in enumerate(names)})
    run('--autostart','on')
    legacy = state/'startup-frame.bin'
    legacy.write_bytes(struct.pack('=4I',1,640,360,len(selected))+selected.encode()+bytes(640*360*3))

    def restore(expected):
        start = time.monotonic()
        controller = subprocess.Popen([launcher,'--session-start'],env=session_env,
                                      stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True)
        observed = set()
        duplicate = subprocess.Popen([launcher,'--session-start'],env=session_env,
                                     stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True) if not expected else None
        while controller.poll() is None and time.monotonic()-start<40:
            if expected:
                layers = json.loads(subprocess.check_output(['hyprctl','layers','-j']))
                for name, row in layers.items():
                    for level in row['levels'].values():
                        if any(surface.get('pid')==controller.pid and
                               surface['namespace']=='wallpaper-lab-background' for surface in level):
                            observed.add(name)
            time.sleep(.025)
        trace = controller.communicate(timeout=10)[1]
        if duplicate:
            trace+=duplicate.communicate(timeout=40)[1]
            assert duplicate.returncode==0,trace
        assert controller.returncode==0,trace
        assert trace.count('desktop renderer ready')==(len(names) if doc['mode']=='single' else 1),trace
        shown = {line.split()[-1] for line in trace.splitlines() if 'startup frame submitted' in line}
        assert shown==expected,(trace,expected)
        assert observed==expected,(observed,expected)
        current = status()
        assert current['alive']
        nodes = list(current['outputs'].values()) if 'outputs' in current else [current]
        assert len(nodes)==(len(names) if doc['mode']=='single' else 1)
        for node in nodes:
            proc = Path('/proc',str(node['pid']))
            assert (proc/'exe').resolve()==app and (proc/'stat').read_text().rsplit(')',1)[1].split()[19]==node['start']
        assert settings.read_bytes()==original
        print(doc['mode'], 'cached surfaces', sorted(observed),'renderers',len(nodes),flush=True)

    def verify_cache():
        result = {}
        for screen in screens:
            name = screen['name']
            file = folder/(name+'.bin')
            data = file.read_bytes()
            version,w,h,length,size=struct.unpack('=5I',data[:20])
            assert version==3 and size<=4*1024*1024 and len(data)==20+length+size
            key=json.loads(data[20:20+length])
            project=doc['monitor_wallpapers'][name] if doc['mode']=='single' else doc['path']
            assert (key['project'],key['mode'],key['connector'])==(project,doc['mode'],name)
            assert (file.stat().st_mode & 0o777)==0o600
            with Image.open(io.BytesIO(data[20+length:])) as image:
                assert image.size==(w,h) and image.format=='JPEG'
                center=image.getpixel((w//2,h//2))
                result[name]=center
                if project!=wide:
                    expected=(150,55,35) if project==other else (36,92,128)
                    assert max(abs(a-b) for a,b in zip(center,expected))<15,(center,expected)
            if (screen['width'],screen['height']) in [(1920,1080),(2560,1440)]:
                assert (w,h)==(screen['width'],screen['height'])
        print('JPEG centre colours',result,flush=True)
        if doc['mode']=='span' and len(names)==2 and screens[0]['rect'][0]!=screens[1]['rect'][0]:
            assert result[names[0]][2]>result[names[0]][0] and result[names[1]][2]<result[names[1]][0]
        return {name:(folder/(name+'.bin')).read_bytes() for name in names}

    for mode in ('single','mirror','span'):
        doc.update(mode=mode,path=wide if mode=='span' else selected)
        settings.write_text(json.dumps(doc))
        original=settings.read_bytes()
        restore(set())
        assert not legacy.exists()
        cold=verify_cache()
        run('--stop')
        restore(set(names))
        assert cold==verify_cache()
        first=status()
        run('--session-start')
        assert status()==first
        run('--stop')
    damaged=folder/(names[0]+'.bin')
    damaged.write_bytes(damaged.read_bytes()[:32])
    restore(set(names[1:]))
    verify_cache()
    run('--stop')
    run('--autostart','off')
    assert not list(folder.glob('*.bin'))
    print('Startup cache resolution, reuse, invalidation and cleanup passed')
    print('Restore, duplicate suppression, disable and settings preservation passed')
finally:
    run('--stop')
    assert before==subprocess.check_output([personal,'--status'])
