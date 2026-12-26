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
    pixels = os.environ.get('LAB_INPUT_PIXELS')
    if pixels:
        from PIL import Image, ImageChops, ImageDraw, ImageGrab
    for i in range(10):
        project = root / 'library' / str(1000+i)
        project.mkdir(parents=True)
        (project / 'index.html').write_text('<p>Fixture</p>')
        (project / 'project.json').write_text(json.dumps({
            'type':'web', 'file':'index.html', 'title':f'Wallpaper {i}'}))
        if pixels and i==0:
            image=Image.new('RGB',(480,280),(16,44,62))
            draw=ImageDraw.Draw(image)
            for column in range(10):
                x,y=25+column*44,18+column*17
                draw.ellipse((x,y,x+85,y+82),fill=(28+column*22,200,158))
            image.save(project/'preview.png')
            doc=json.loads((project/'project.json').read_text())
            doc['preview']='preview.png'
            (project/'project.json').write_text(json.dumps(doc))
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
        try:
            wait_for(lambda: read()['mouse']==target)
        except AssertionError as error:
            raise AssertionError(('unreachable pointer target',target,read()['mouse'],frame)) from error
        event('click',button)

    with child([app,'--appearance-settings'],env,root/'selector.log') as proc:
        wait_for(lambda: read()['view_buttons'][1][0]>0)
        window=event('search','--pid',proc.pid,'--name','Wallpaper Lab').splitlines()[-1]
        event('windowfocus','--sync',window)
        desktop=list(map(int,event('getdisplaygeometry').split()))
        frame=dict(line.split('=',1) for line in event('getwindowgeometry','--shell',window).splitlines())
        assert int(frame['X'])+int(frame['WIDTH'])<=desktop[0],(frame,desktop)
        assert int(frame['Y'])+int(frame['HEIGHT'])<=desktop[1],(frame,desktop)
        print('PASS initial window fits',desktop,frame,flush=True)
        # Some Xvfb wrappers report a taller root than the pointer can reach.
        # Check the app's initial bounds above, then keep the interaction
        # fixture inside the requested 1280 x 800 screen on every runner.
        event('windowmove',window,0,0)
        if int(frame['HEIGHT'])>736:
            previous=read()['view_buttons'][1]
            event('windowsize',window,int(frame['WIDTH']),736)
            wait_for(lambda: read()['view_buttons'][1][1]<previous[1])

        def capture(name):
            # Opt-in and confined to this private X server and synthetic catalog.
            if os.environ.get('LAB_INPUT_SCREENSHOTS'):
                subprocess.run(['import','-window',window,str(root/(name+'.png'))],check=True,timeout=10)

        click(read()['view_buttons'][1])
        wait_for(lambda: read()['feedback']['undo']==2 and read()['feedback']['button'][0]>0)
        assert not read()['feedback']['motion']
        capture('appearance')
        click(read()['feedback']['button'])
        wait_for(lambda: read()['library_view']==0 and not read()['feedback']['undo'])
        assert json.loads(settings.read_text())['library_view']==0
        print('PASS reduced motion and undo in settings',flush=True)
        for enabled in (True,False):
            click(read()['general_font_check'])
            wait_for(lambda: read()['general_font_enabled']==enabled)
        print('PASS general font switch',flush=True)
        for view in (1,2,3):
            click(read()['view_buttons'][view])
            wait_for(lambda: read()['library_view']==view)
            assert json.loads(settings.read_text())['library_view']==view
            event('key','Escape')
            wait_for(lambda: not read('ui')['settings'])
            if view==1:
                x,y,w,h=read()['library_cards'][0]
                star=(x+w-24,y+24)
                event('mousemove','--window',window,*map(round,star))
                wait_for(lambda: read()['feedback']['hint'])
                capture('hint')
                click(star)
                wait_for(lambda: read()['feedback']['undo']==1)
                carousel=config/'carousel.json'
                assert len(json.loads(carousel.read_text()))==1
                capture('favorite')
                event('key','ctrl+z')
                wait_for(lambda: not read()['feedback']['undo'])
                assert json.loads(carousel.read_text())==[]
                click(star)
                wait_for(lambda: read()['feedback']['undo']==1)
                external=[str(root/'library'/'1001')]
                carousel.write_text(json.dumps(external))
                event('key','ctrl+z')
                wait_for(lambda: read()['feedback']['error'])
                assert json.loads(carousel.read_text())==external
                capture('conflict')
                print('PASS delayed hint, cover star, Ctrl+Z and conflict handling',flush=True)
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
        click(read()['settings_tabs'][4])
        wait_for(lambda: read('ui.style')['settings_tab']==4 and '41' in read()['choices'])
        toggle=read()['choices']['41']['control']
        click(toggle)
        wait_for(lambda: read()['choices']['41']['value']==0)
        capture('general')
        click(read()['settings_tabs'][3])
        wait_for(lambda: read('ui.style')['settings_tab']==3)
        click(read()['view_buttons'][1])
        wait_for(lambda: read()['library_view']==1)
        event('key','Escape')
        wait_for(lambda: not read('ui')['settings'])
        def fully_visible(index):
            card=read()['library_cards'][index]
            return card[1]>=164 and card[1]+card[3]<read()['library_apply'][1]-20
        wait_for(lambda: fully_visible(9))
        favorites=read()['header']['favorites']
        assert 0<favorites[0]<1000
        click(favorites)
        wait_for(lambda: read('ui')['results']==1)
        click(favorites)
        wait_for(lambda: read('ui')['results']==10 and fully_visible(0))
        print('PASS small-window favorites and selection reveal across views',flush=True)
        click(read()['header']['filter'])
        wait_for(lambda: read()['filter_width']>0 and '51' in read()['choices'])
        panel=read()
        for field in ('58','51','52'):
            center,y=panel['choices'][field]['control']
            assert abs(center-panel['filter_width']/2)<1 and 164<y<678
        click(panel['choices']['51']['control'])
        wait_for(lambda: read()['choice_open']==51)
        event('key','Escape')
        wait_for(lambda: read()['choice_open']<0)
        click(read()['header']['filter'])
        wait_for(lambda: not read()['filter_width'])
        print('PASS stacked filter labels and dropdown at minimum window size',flush=True)
        if pixels:
            def move(px,py):
                event('mousemove','--window',window,px,py)
            move(80,40)
            wait_for(lambda: read()['mouse']==[80,40])
            frame=dict(line.split('=',1) for line in event('getwindowgeometry','--shell',window).splitlines())
            x,y,w,h=read()['library_cards'][0]
            left,top=int(frame['X'])+int(x),int(frame['Y'])+int(y)
            def sample():
                return ImageGrab.grab(bbox=(left+30,top+42,left+160,top+122),xdisplay=os.environ['DISPLAY'])
            time.sleep(.6)
            before=sample()
            for duration in (.04,.09,.16):
                move(110,245)
                time.sleep(duration)
                move(80,40)
                time.sleep(.025)
            move(110,245)
            wait_for(lambda: read()['mouse']==[110,245])
            # The input poll can publish fresh coordinates before the first
            # animated frame. Let the 160 ms track run before checking rest.
            time.sleep(.22)
            wait_for(lambda: not read()['feedback']['motion'])
            assert ImageChops.difference(before,sample()).getbbox()
            assert [x,y,w,h]==read()['library_cards'][0]
            capture('zoom')
            move(80,40)
            wait_for(lambda: read()['mouse']==[80,40])
            # The input poll can publish fresh coordinates before the first
            # animated frame. Let the 160 ms track run before checking rest.
            time.sleep(.22)
            wait_for(lambda: not read()['feedback']['motion'])
            assert not ImageChops.difference(before,sample()).getbbox()
            print('PASS interrupted hover, fixed card bounds and pixel restoration',flush=True)
        click(read()['header']['settings'])
        wait_for(lambda: read('ui')['settings'])
        click(read()['settings_tabs'][4])
        wait_for(lambda: read('ui.style')['settings_tab']==4)
        click(toggle)
        wait_for(lambda: read()['choices']['41']['value']==1 and not read()['feedback']['motion'])
        assert json.loads(settings.read_text())['reduce_motion']
        print('PASS live motion preference and settled control state',flush=True)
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
    parser.add_argument('--pixels',action='store_true',help='Check animated artwork using Pillow with XCB')
    parser.add_argument('--screenshots',action='store_true',help='Save private Xvfb captures using ImageMagick')
    args=parser.parse_args()
    args.output.mkdir(parents=True,exist_ok=True)
    root=Path(tempfile.mkdtemp(dir=args.output.resolve(),prefix='input-'))
    env={k:v for k,v in os.environ.items() if not k.startswith('WALLPAPER_LAB_') and k not in
         ('DISPLAY','WAYLAND_DISPLAY','HYPRLAND_INSTANCE_SIGNATURE','SWAYSOCK','XAUTHORITY')}
    env.update(XDG_SESSION_TYPE='x11',LIBGL_ALWAYS_SOFTWARE='1')
    if args.pixels:
        env['LAB_INPUT_PIXELS']='1'
    if args.screenshots:
        env['LAB_INPUT_SCREENSHOTS']='1'
    # Let Xvfb reserve its own display atomically when the wrapper supports it.
    help_text=subprocess.check_output(['xvfb-run','--help'],text=True,stderr=subprocess.STDOUT)
    display='--auto-display' if '--auto-display' in help_text else '-a'
    subprocess.run(['xvfb-run',display,'-s','-screen 0 1280x800x24',sys.executable,'-B','-c',
                    'import sys;from pathlib import Path;from library_input import check;check(*map(Path,sys.argv[1:]))',
                    args.app.resolve(),root],cwd=Path(__file__).parent,env=env,check=True)
