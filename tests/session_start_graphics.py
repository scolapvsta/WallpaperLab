"""Opt-in XDG session restore using one synthetic wallpaper and an isolated HOME."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import time
from PIL import Image

parser = argparse.ArgumentParser()
parser.add_argument('--app',type=Path,required=True)
parser.add_argument('--output',type=Path,required=True)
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
    output = next(iter(json.loads(run('--display-layout'))['renderer']))
    picture = root/'sample.png'
    Image.new('RGB',(960,540),(36,92,128)).save(picture)
    selected = json.loads(run('--import',picture))[0]
    doc = json.loads(settings.read_text()) if settings.exists() else {}
    doc.update(path=selected,mode='single',screen=0,monitor_wallpapers={output:selected},
               lightweight=True,fps=90,render_scale=50,muted=True,theme_scoped_v3=True)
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
    run('--session-start')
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
    assert not json.loads(run('--autostart','off'))['enabled']
    assert status()['pid']==first['pid']
    run('--stop')
    run('--session-start')
    assert not status()['alive']
    print('Restore, duplicate suppression, disable and settings preservation passed')
finally:
    run('--stop')
    assert before==subprocess.check_output([personal,'--status'])
