"""Opt-in real pointer/keyboard regression, always in a separate Xvfb server."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

from renderer_readiness_media import child


def check(app, root):
    env = os.environ.copy()
    config = root / 'config/wallpaper-lab'
    config.mkdir(parents=True)
    env.update({f'XDG_{key}_HOME': str(root / key.lower()) for key in ('CONFIG', 'STATE', 'CACHE', 'DATA')})
    env.update(HOME=str(root), WALLPAPER_LAB_UI_STATE=str(root / 'ui'),
               WALLPAPER_LAB_LIBRARY=str(root / 'library'), WALLPAPER_LAB_UI_READ_ONLY='1')
    # Exercise shortcut persistence without touching a compositor or real launcher.
    (root / '.local/bin').mkdir(parents=True)
    (root / '.local/bin/wallpaper-lab').touch()
    (config.parent / 'hypr').mkdir()
    (config.parent / 'hypr/hyprland.lua').touch()
    (config / 'shortcut.json').write_text(json.dumps(dict(combo='CTRL+Tab',enabled=True)))
    fake=root / '.local/bin/hyprctl'
    fake.write_text("""#!/usr/bin/env python3
import json, os, sys
from pathlib import Path
cfg = Path(os.environ['XDG_CONFIG_HOME'])/'wallpaper-lab/shortcut.lua'
if sys.argv[1]=='systeminfo': print('configProvider: lua')
elif sys.argv[1]=='binds':
    combo=cfg.read_text().split('hl.bind("')[1].split('"')[0] if cfg.exists() else 'CTRL+Tab'
    *mods,key=combo.split('+')
    bits={'SUPER':64, 'CTRL':4, 'ALT':8, 'SHIFT':1}
    name='Wallpaper Lab carousel'
    binds=[dict(key=key, modmask=sum(bits[m] for m in mods), description=name)]
    for mod in mods:
        for side in ['_L','_R']:
            button=('Control' if mod=='CTRL' else mod.title())+side
            binds.append(dict(key=button, description=name+' release '+button, release=True, non_consuming=True))
    print(json.dumps(binds))
elif sys.argv[1] in ('reload','eval'): print('ok')
else: print('[]')
""")
    fake.chmod(0o755)
    env['PATH']=str(fake.parent)+os.pathsep+env['PATH']
    for i in range(10):
        project = root / 'library' / str(1000+i)
        project.mkdir(parents=True)
        (project / 'index.html').write_text('<p>Fixture</p>')
        (project / 'project.json').write_text(json.dumps({
            'type':'web', 'file':'index.html', 'title':f'Wallpaper {i}'}))
    settings = config / 'settings.json'
    settings.write_text(json.dumps(dict(language='it', reduce_motion=True, caelestia_enabled=False)))

    def read(name='ui.geometry'):
        return json.loads((root / name).read_text())

    def wait_for(predicate):
        deadline = time.monotonic()+8
        while time.monotonic()<deadline:
            assert proc.poll() is None, root
            try:
                if predicate():
                    return
            except (FileNotFoundError, json.JSONDecodeError):
                pass
            time.sleep(.04)
        geometry=read()
        raise AssertionError((root,read('ui'),geometry['library_view'],geometry['mouse'],
                              geometry['header']['settings'],read('ui.style')))

    def event(*args):
        return subprocess.check_output(['xdotool',*map(str,args)], text=True, timeout=5).strip()

    def click(point,button=1):
        # Wait for the selector to observe the new position. Keep the actual
        # press/release together, even on a slow software-rendered display.
        target=list(map(round,point))
        event('mousemove','--window',window,*target)
        wait_for(lambda: read()['mouse']==target)
        event('click',button)

    with child([app,'--appearance-settings'],env,root/'selector.log') as proc:
        wait_for(lambda: read()['view_buttons'][1][0]>0)
        window=event('search','--pid',proc.pid,'--name','Wallpaper Lab').splitlines()[-1]
        event('windowfocus','--sync',window)
        desktop=list(map(int,event('getdisplaygeometry').split()))
        frame=dict(line.split('=',1) for line in event('getwindowgeometry','--shell',window).splitlines())
        assert int(frame['X'])+int(frame['WIDTH'])<=desktop[0],(frame,desktop)
        assert int(frame['Y'])+int(frame['HEIGHT'])<=desktop[1],(frame,desktop)
        print('PASS initial window fits',desktop,flush=True)
        for view in (1,2,3):
            click(read()['view_buttons'][view])
            wait_for(lambda: read()['library_view']==view)
            assert json.loads(settings.read_text())['library_view']==view
            event('key','Escape')
            wait_for(lambda: not read('ui')['settings'])
            for n in (1,0,1,0):
                x,y,w,h=read()['library_cards'][n]
                click((x+w/2,y+h/2))
                wait_for(lambda: read('ui')['selection']==n)
                assert not read('ui')['detail']
            click((x+w/2,y+h/2),3)
            wait_for(lambda: read('ui')['detail'])
            event('key','Escape')
            wait_for(lambda: not read('ui')['detail'])
            assert not (root/'state/wallpaper-lab/running.json').exists()
            print('PASS selection, right-click, Escape, persistence',view,flush=True)
            if view!=3:
                click(read()['header']['settings'])
                wait_for(lambda: read('ui')['settings'])
        event('windowsize',window,1000,720)
        wait_for(lambda: 0<read()['library_apply'][0]<1000)
        event('key','Left')
        wait_for(lambda: read('ui')['selection']==9)
        click(read()['header']['settings'])
        wait_for(lambda: read('ui')['settings'])
        event('key','--delay','0','ctrl+f')
        time.sleep(.25)
        event('type','--delay',60,'Cinema')
        wait_for(lambda: read()['settings_tabs'][4]==[0,0] and read()['settings_tabs'][3][0]>0)
        event('key','Escape')
        wait_for(lambda: read()['settings_tabs'][4][0]>0)
        print('PASS small window, arrows, localized settings search and reset',flush=True)
        click(read()['settings_tabs'][2])
        wait_for(lambda: read('ui.style')['settings_tab']==2 and read()['shortcut'][0]>0)

        def record(keys, expected, virtual=False):
            click(read()['shortcut'])
            wait_for(lambda: read('ui')['recording'])
            if virtual:
                click(read()['shortcut_super'])
            event('key','--delay','0',keys)
            wait_for(lambda: not read('ui')['recording'])
            assert read('config/wallpaper-lab/shortcut.json')=={'combo':expected,'enabled':True},keys
            print('PASS carousel',keys,expected,flush=True)

        record('Super_L+Tab','SUPER+Tab')
        record('Super_R+Shift_L+F7','SUPER+SHIFT+F7')
        record('Super_L+Alt_L+w','SUPER+ALT+W')
        record('ctrl+Tab','CTRL+Tab')
        record('Escape','CTRL+Tab',True)
        record('Tab','SUPER+Tab',True)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--app',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args()
    args.output.mkdir(parents=True,exist_ok=True)
    root=Path(tempfile.mkdtemp(dir=args.output.resolve(),prefix='input-'))
    env={k:v for k,v in os.environ.items() if not k.startswith('WALLPAPER_LAB_') and k not in
         ('DISPLAY','WAYLAND_DISPLAY','HYPRLAND_INSTANCE_SIGNATURE','SWAYSOCK','XAUTHORITY')}
    env.update(XDG_SESSION_TYPE='x11',LIBGL_ALWAYS_SOFTWARE='1')
    # Let Xvfb reserve its own display atomically when the wrapper supports it.
    help_text=subprocess.check_output(['xvfb-run','--help'],text=True,stderr=subprocess.STDOUT)
    display='--auto-display' if '--auto-display' in help_text else '-a'
    subprocess.run(['xvfb-run',display,'-s','-screen 0 1280x800x24',sys.executable,'-B','-c',
                    'import sys;from pathlib import Path;from library_input import check;check(*map(Path,sys.argv[1:]))',
                    args.app.resolve(),root],cwd=Path(__file__).parent,env=env,check=True)
