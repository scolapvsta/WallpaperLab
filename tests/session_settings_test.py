"""Offline checks for opt-in session restore and reversible resource choices."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

app = Path(sys.argv[1]).resolve()

with tempfile.TemporaryDirectory(prefix='wallpaper-lab-session-') as tmp:
    root = Path(tmp)
    home = root / 'test user'
    config = root / 'config'
    library = root / 'library'
    project = library / 'one'
    project.mkdir(parents=True)
    (project / 'project.json').write_text(json.dumps({
        'type': 'web', 'file': 'index.html', 'lab_origin': 'local',
    }))
    (project / 'index.html').write_text('<body>fixture</body>')
    launcher = home / '.local/bin/wallpaper-lab'
    launcher.parent.mkdir(parents=True)
    fake = root / 'hyprctl'
    fake.write_text("""#!/bin/sh
echo '[{"name":"TEST","width":1600,"height":900,"focused":true}]'
""")
    fake.chmod(0o755)
    env = os.environ | dict(HOME=str(home), PATH=str(root)+':'+os.environ['PATH'],
        XDG_CONFIG_HOME=str(config), XDG_STATE_HOME=str(root / 'state'),
        XDG_CACHE_HOME=str(root / 'cache'), XDG_DATA_HOME=str(root / 'data'),
        WALLPAPER_LAB_LIBRARY=str(library))

    def run(*args, ok=True):
        result = subprocess.run([app, *args], env=env, capture_output=True, text=True, timeout=15)
        assert (result.returncode == 0) == ok, (args, result.stderr)
        return result.stdout

    def toggle(action):
        return json.loads(run('--autostart', action))['enabled']

    entry = config / 'autostart/wallpaper-lab.desktop'
    hook = config / 'systemd/user/hyprland-session.target.d/50-wallpaper-lab.conf'
    assert not toggle('repair') and not hook.exists()
    assert not toggle('status')
    run('--session-start')
    run('--autostart', 'on', ok=False)
    assert not entry.exists()
    launcher.symlink_to(app)
    assert toggle('on') and toggle('status')
    assert r'Wants=app-wallpaper\x2dlab@autostart.service' in hook.read_text()
    original = entry.read_bytes()
    assert f'Exec="{launcher}" --session-start\n' in original.decode()
    assert toggle('on') and entry.read_bytes() == original
    if shutil.which('desktop-file-validate'):
        subprocess.run(['desktop-file-validate', entry], check=True, env=env)
    run('--session-start')  # Empty profile must not open a window or start a renderer.
    assert not (root / 'state/wallpaper-lab/running.json').exists()
    assert not toggle('off') and not entry.exists() and not hook.exists()
    assert not toggle('off')
    backups = list((root / 'state/wallpaper-lab/backups').rglob(entry.name))
    assert len(backups) == 1 and backups[0].read_bytes() == original
    entry.write_bytes(original)
    assert toggle('repair') and hook.exists() and entry.read_bytes()==original
    managed=hook.read_bytes()
    hook.write_text('custom')
    run('--autostart','off',ok=False)
    assert hook.read_text()=='custom' and entry.read_bytes()==original
    hook.write_bytes(managed)
    assert not toggle('off')
    legacy = ('[Desktop Entry]\nType=Application\nName=Wallpaper Lab background\n'
              f'Exec="{launcher}" --restore\nTerminal=false\nX-GNOME-Autostart-enabled=true\n')
    for action in ['repair', 'on']:
        entry.write_text(legacy)
        assert toggle(action) and entry.read_bytes() == original and hook.read_bytes() == managed
        assert any(p.read_text() == legacy for p in (root/'state/wallpaper-lab/backups').rglob(entry.name))
        assert not toggle('off')
    for changed in [legacy+'Hidden=true\n', legacy.replace('true','false'),
                    legacy.replace('--restore','--restore --extra'),legacy.replace(str(launcher),'/other')]:
        entry.write_text(changed)
        assert not toggle('repair') and not hook.exists()
        run('--autostart','on',ok=False)
        assert entry.read_text() == changed and not hook.exists()
    entry.write_text(legacy)
    hook.write_text('custom')
    run('--autostart','repair',ok=False)
    assert entry.read_text()==legacy and hook.read_text()=='custom'
    hook.unlink()
    entry.write_text('user-managed')
    assert not toggle('repair') and not hook.exists()
    for action in ['on', 'off']:
        run('--autostart', action, ok=False)
        assert entry.read_text() == 'user-managed'
    entry.unlink()
    entry.symlink_to(backups[0])
    run('--autostart', 'on', ok=False)
    assert entry.is_symlink() and backups[0].read_bytes() == original
    prefs = config / 'wallpaper-lab/settings.json'
    prefs.parent.mkdir(exist_ok=True, parents=True)
    first = json.loads(run('--ui-preferences'))['settings']
    assert first['library_view']==0 and first['disable_audio_processing']
    assert not first['media_metadata'] and not first['web_network']
    assert '--lab-web-network' not in json.loads(run('--plan','one'))
    run('--ui-option','web_network','1')
    run('--ui-option','media_metadata','1')
    web_plan=json.loads(run('--plan','one'))
    assert '--lab-web-network' in web_plan and '--lab-media-metadata' not in web_plan
    for view in (1,2,3,0):
        run('--ui-option','library_view',str(view))
        assert json.loads(prefs.read_text())['library_view']==view
    assert prefs.stat().st_mode & 0o777 == 0o600
    prefs.write_text(json.dumps(dict(fps=90, muted=False, disable_mouse=False,
        disable_parallax=False, disable_particles=False, disable_audio_processing=False)))

    def plan():
        return json.loads(run('--plan', 'one'))

    before = plan()
    assert '--lab-lightweight' not in before and '--lab-scale' not in before
    for key in ['simple_ui', 'lightweight']:
        run('--ui-option', key, '1')
    for scale in [50, 75]:
        run('--ui-option', 'render_scale', str(scale))
        args = plan()
        assert args[args.index('--lab-scale') + 1] == str(scale)
        assert args[args.index('--fps') + 1] == '30'
        assert args[args.index('--volume') + 1] == '100'
        assert {'--lab-lightweight', '--no-audio-processing', '--disable-mouse',
                '--disable-parallax', '--disable-particles'}.issubset(args)
    run('--ui-option', 'render_scale', '0', ok=False)
    assert json.loads(prefs.read_text())['render_scale'] == 75
    run('--ui-option', 'render_scale', '100')
    run('--ui-option', 'lightweight', '0')
    assert plan() == before  # Simple UI alone must not alter rendering.
    run('--ui-option', 'lightweight', '1')
    for target in [5, 10, 15]:
        run('--ui-option', 'fps', str(target))
        args = plan()
        assert args[args.index('--fps') + 1] == str(target)
    def resolution():
        args = plan()
        return args[args.index('--lab-resolution')+1]

    assert resolution() == '1600x900'
    run('--render-resolution', '1280x720')
    assert resolution() == '1280x720'
    run('--render-resolution', '1024x768', 'one')
    assert resolution() == '1024x768'
    run('--render-resolution', '8000x0', 'one', ok=False)
    assert resolution() == '1024x768'
    run('--render-resolution', 'default', 'one')
    assert resolution() == '1280x720'
    run('--render-resolution', 'original')
    assert resolution() == 'original'
    run('--render-resolution', 'auto')
    assert resolution() == '1600x900'
    assert not (root / 'state/wallpaper-lab/running.json').exists()
    print('Opt-in session and resource settings passed')
