#!/usr/bin/env python3
"""Exercise the real controller with isolated XDG directories and a fake daemon."""
import argparse
import json
import os
from pathlib import Path
import signal
import subprocess
import sys
import tempfile
import time

p = argparse.ArgumentParser()
p.add_argument('--app', required=True)
a = p.parse_args()
app = str(Path(a.app).resolve())
with tempfile.TemporaryDirectory(prefix='wallpaper-lab-awww-') as tmp:
    root = Path(tmp)
    env = os.environ.copy()
    env.update(XDG_CONFIG_HOME=str(root/'config'), XDG_STATE_HOME=str(root/'state'),
               XDG_DATA_HOME=str(root/'data'), WALLPAPER_LAB_LIBRARY=str(root/'library'),
               AWWW_TEST_ROOT=tmp, AWWW_TEST_PYTHON=sys.executable, PATH=str(root/'bin')+':'+env['PATH'])
    (root/'bin').mkdir()
    (root/'bin/awww').write_text('''#!/usr/bin/env python3
import json,os,sys
from pathlib import Path
r=Path(os.environ['AWWW_TEST_ROOT']);a=sys.argv[1:];f=r/'daemon.json'
s=json.loads(f.read_text()) if f.exists() else {}
if a[0]=='img':
 if (r/'fail').exists():sys.exit(4)
 for o in a[a.index('--outputs')+1].split(','):s[o]=a[1]
 f.write_text(json.dumps(s));(r/'args.json').write_text(json.dumps(a))
elif a[0]=='query':
 for o,i in s.items():print(f': {o}: 1920x1080, scale: 1, currently displaying: image: {i}')
elif a[0]=='clear':
 for o in a[a.index('--outputs')+1].split(','):s.pop(o,None)
 f.write_text(json.dumps(s))
''')
    (root/'bin/hyprctl').write_text('''#!/usr/bin/env python3
import json,sys
if sys.argv[1]=='cursorpos':print('{"x":123,"y":456}')
elif sys.argv[1]=='monitors':print(json.dumps([{'name':'DP-1','description':'Test monitor','width':1920,'height':1080,'scale':1,'x':0,'y':0,'focused':True}]))
else:print('ok')
''')
    (root/'bin/python3').write_text('''#!/usr/bin/python3
import json,os,sys
from pathlib import Path
if len(sys.argv)>2 and Path(sys.argv[1]).name=='caelestia_cli.py':
 r=Path(os.environ['AWWW_TEST_ROOT']);(r/'palette-source.txt').write_text(sys.argv[2])
 palette={'name':'dynamic','flavour':'hard','mode':'dark','variant':'tonalspot','colours':{'primary':'123456','surface':'112233'}}
 target=Path(os.environ['XDG_STATE_HOME'])/'caelestia/scheme.json';target.parent.mkdir(parents=True,exist_ok=True);target.write_text(json.dumps(palette));print(json.dumps(palette))
else:os.execv(os.environ['AWWW_TEST_PYTHON'],[os.environ['AWWW_TEST_PYTHON']]+sys.argv[1:])
''')
    for file in (root/'bin').iterdir():file.chmod(0o755)
    config = root/'config/wallpaper-lab'
    config.mkdir(parents=True)
    prefs = {'mode':'single','screen':0,'wallpaper_backend':1,'awww_position':0,
             'caelestia_enabled':True,'transition_type':7}
    def save(): (config/'settings.json').write_text(json.dumps(prefs))
    def run(*args, ok=True):
        result=subprocess.run([app,*map(str,args)],env=env,capture_output=True,text=True,timeout=45)
        if ok:assert result.returncode==0,(args,result.stderr)
        return result
    def status():return json.loads(run('--status').stdout)
    def live(pid):
        try:return Path(f'/proc/{pid}/stat').read_text().rsplit(')',1)[1].split()[0]!='Z'
        except FileNotFoundError:return False
    for n in range(2):
        project=root/f'library/image{n}';project.mkdir(parents=True)
        (project/'project.json').write_text(json.dumps({'title':f'Image {n}','type':'web','file':'index.html','lab_origin':'local','lab_media_kind':'image','lab_width':1920,'lab_height':1080}))
        (project/'index.html').write_text('<img src="media.png">')
        (project/'media.png').write_bytes(b'fixture handled by fake daemon')
    native = json.loads(run('--plan', 'image0').stdout)
    assert '--layer' in native and native[native.index('--layer') + 1] == 'background', native
    save()
    assert '--layer' not in json.loads(run('--plan', 'image0').stdout)
    (root/'config/caelestia').mkdir()
    hook='awww img "$WALLPAPER_PATH" --transition-step 2 --transition-type outer --transition-duration 2 --transition-fps 144 --transition-pos $(hyprctl cursorpos | tr -d \' \') --invert-y && printf \'%s\' "$WALLPAPER_PATH"'
    (root/'config/caelestia/cli.json').write_text(json.dumps({'wallpaper':{'postHook':hook}}))
    imported=json.loads(run('--import-awww').stdout)
    saved = json.loads((config/'settings.json').read_text())
    assert not saved['wallpaper_post_hook_enabled'] and saved['wallpaper_post_hook'].strip().startswith('printf')
    assert imported['awww_fps']==144 and imported['awww_duration']==2000
    assert (root/'config/caelestia/cli.json').read_text()==json.dumps({'wallpaper':{'postHook':hook}})
    assert list((root/'state/wallpaper-lab/backups').glob('awww-import-*/settings.json'))
    try:
        run('--apply','image0');first=status();assert first['alive'] and first['backend']=='awww'
        args=json.loads((root/'args.json').read_text())
        assert args[args.index('--transition-pos')+1]=='123,456' and '--invert-y' in args
        assert (root/'palette-source.txt').read_text()==str(root/'library/image0/media.png')
        assert json.loads((root/'state/caelestia/scheme.json').read_text())['variant']=='tonalspot'
        hook_log = root/'state/wallpaper-lab/post-hook.log'
        assert not hook_log.exists(), 'import must not grant execution'
        # Old versions implicitly enabled hooks. Upgrading must require fresh consent.
        saved.pop('wallpaper_post_hook_opt_in_v2')
        saved['wallpaper_post_hook_enabled'] = True
        (config/'settings.json').write_text(json.dumps(saved))
        run('--apply', 'image0')
        assert not hook_log.exists(), 'legacy implicit authorization must not execute'
        assert run('--awww-post-hook', 'status').stdout.strip() == 'off'
        assert run('--awww-post-hook', 'on').stdout.strip() == 'on'
        run('--apply', 'image0')
        assert hook_log.stat().st_mode & 0o777 == 0o600
        assert hook_log.read_text()==str(root/'library/image0/media.png')
        first=status()
        run('--favorite','image0');run('--favorite','image1');run('--next')
        second=status();assert second['alive'] and second['path'].endswith('/image1')
        assert not live(first['pid'])
        (root/'fail').touch();failed=run('--apply','image0',ok=False)
        assert failed.returncode!=0 and status()['pid']==second['pid'] and status()['alive']
        (root/'fail').unlink()
        current=json.loads((config/'settings.json').read_text());current['wallpaper_post_hook']='echo hook-failed >&2; exit 7'
        (config/'settings.json').write_text(json.dumps(current))
        run('--apply','image0');third=status();assert third['alive']
        assert not json.loads((root/'state/wallpaper-lab/post-hook-status.json').read_text())['ok']
        assert 'hook-failed' in (root/'state/wallpaper-lab/post-hook.log').read_text()
        run('--restore');restored=status();assert restored['alive'] and restored['backend']=='awww'
        assert not live(third['pid'])
        run('--stop');assert not live(restored['pid']) and not json.loads((root/'daemon.json').read_text())
        # Forged state must never signal another executable or clear its image.
        other=subprocess.Popen(['sleep','60'],start_new_session=True)
        try:
            started=Path(f'/proc/{other.pid}/stat').read_text().rsplit(')',1)[1].split()[19]
            (root/'daemon.json').write_text(json.dumps({'DP-1':'/foreign.png'}))
            (root/'state/wallpaper-lab/running.json').write_text(json.dumps({'pid':other.pid,'start':started,'backend':'awww','image':'/foreign.png','awww_outputs':'DP-1'}))
            run('--stop');assert other.poll() is None and json.loads((root/'daemon.json').read_text())['DP-1']=='/foreign.png'
        finally:other.terminate();other.wait()
        run('--apply','image0');fourth=status()
        # An external wallpaper change ends only our supervisor, preserving the daemon image.
        (root/'daemon.json').write_text(json.dumps({'DP-1':'/external.png'}))
        time.sleep(1.5);assert not status()['alive'] and not live(fourth['pid'])
        run('--stop');assert json.loads((root/'daemon.json').read_text())['DP-1']=='/external.png'
        assert run('--awww-post-hook', 'off').stdout.strip() == 'off'
        run('--awww-post-hook', 'on')
        run('--import-awww')
        assert not json.loads((config/'settings.json').read_text())['wallpaper_post_hook_enabled']
        # Unsupported import fails atomically.
        before=(config/'settings.json').read_bytes()
        (root/'config/caelestia/cli.json').write_text(json.dumps({'wallpaper':{'postHook':'false'}}))
        assert run('--import-awww',ok=False).returncode!=0
        assert (config/'settings.json').read_bytes()==before
        # Exercise the actual installer handoff without a desktop, package manager or account.
        import runpy
        import shutil
        from unittest.mock import patch
        installer=runpy.run_path(str(Path(__file__).resolve().parents[1]/'scripts/beta-install.py'))
        binary=Path(app)
        data=root/'data';base=data/'wallpaper-lab';launcher=root/'.local/bin/wallpaper-lab'
        env.update(HOME=str(root),XDG_CACHE_HOME=str(root/'cache'))
        def publish(developer):
            stage=base/'stage';stage.mkdir(parents=True)
            shutil.copy2(binary,stage/'wallpaper-lab')
            with patch.dict(os.environ,env):
                installer['publish'](base,launcher,data,stage,'0.30.0-beta.1',b'fixture',developer)
        publish(False)
        app=str(launcher)
        run('--apply','image0');old=status();assert old['alive'] and old['backend']=='awww'
        original_receipt=(base/'installation.json').read_bytes()
        (root/'fail').touch()
        try:
            publish(True)
        except subprocess.CalledProcessError:
            pass
        else:
            raise AssertionError('Failed awww upgrade was published')
        (root/'fail').unlink()
        assert (base/'installation.json').read_bytes()==original_receipt
        assert status()['pid']==old['pid'] and live(old['pid'])
        publish(True)
        replacement=status()
        assert replacement['alive'] and replacement['pid']!=old['pid'] and replacement['path']==old['path']
        for _ in range(100):
            if not live(old['pid']):break
            time.sleep(.02)
        assert not live(old['pid'])
        run('--stop')
        # An old window can still launch the previously installed build after the upgrade.
        previous=Path(json.loads(original_receipt)['runtime'])/'wallpaper-lab'
        subprocess.run([previous,'--apply','image0'],env=env,check=True,capture_output=True,timeout=45)
        try:
            stale=status()
            assert stale['alive'] and stale['backend']=='awww'
            run('--stop')
            assert not live(stale['pid'])
        finally:
            subprocess.run([previous,'--stop'],env=env,capture_output=True,timeout=45)
    finally:run('--stop',ok=False)
print('awww lifecycle: import, handoff, carousel, restore, failed launch, post-hook failure, Stop and unrelated process/image preservation passed')
