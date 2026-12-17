"""Dedicated greetd compositor session with bounded startup and native fallback."""
from pathlib import Path
import json,os,re,signal,subprocess,sys,syslog,tempfile,time


def monitor_rule(screen,preferred=False):
    name=screen.get('name','')
    if not isinstance(name,str) or not re.fullmatch(r"[A-Za-z0-9_.-]{1,128}",name):raise ValueError("Invalid saved monitor name")
    width,height=int(screen['width']),int(screen['height']);x,y=int(screen['x']),int(screen['y']);scale=float(screen.get('scale',1));transform=int(screen.get('transform',0))
    if not(0<width<=32768 and 0<height<=32768 and .25<=scale<=8 and 0<=transform<=7):raise ValueError('Invalid saved monitor geometry')
    rate=float(screen.get('refreshRate',0))
    mode=f'{width}x{height}'
    if 1<=rate<=1000:mode+=f'@{rate:.3f}'
    if preferred:mode="preferred"
    return 'hl.monitor({output=%s,disabled=false,mode=%s,position=%s,scale=%s,transform=%d})'%(json.dumps(name),json.dumps(mode),json.dumps(f'{x}x{y}'),scale,transform)


def compositor_config(bundle,inside_command):
    d=json.loads((bundle/'login.json').read_text())
    lines=['hl.monitor({output="",mode="preferred",position="auto",scale=1})',
           'hl.config({ animations={enabled=false}, xwayland={enabled=false}, misc={disable_hyprland_logo=true,disable_splash_rendering=true,mouse_move_enables_dpms=true,key_press_enables_dpms=true}, ecosystem={enforce_permissions=true} })',
           'hl.permission(".*", "screencopy", "deny")','hl.permission(".*", "plugin", "deny")']
    for screen in d.get('monitors',[]):lines.append(monitor_rule(screen))
    lines.append('hl.on("hyprland.start",function() hl.exec_cmd('+json.dumps(inside_command)+') end)')
    return '\n'.join(lines)+'\n'


def panel_device(drm=Path('/sys/class/drm'),devices=Path('/dev/dri')):
    """Avoid waking an unused second GPU in a panel-only laptop greeter."""
    try:
        cards=[p.name for p in drm.glob('card*') if re.fullmatch(r'card[0-9]+',p.name)]
        if len(cards)<2:return None
        connected=[]
        for path in drm.glob('card*-*/status'):
            status=path.read_text().strip()
            if status=='connected':connected.append(path.parent.name)
            elif status!='disconnected':return None
        if len(connected)!=1 or not re.fullmatch(r'card[0-9]+-eDP-[0-9]+',connected[0]):return None
        card=connected[0].split('-')[0]
        if (drm/card/'device/driver').resolve().name not in ('i915','xe','amdgpu'):return None
        device=devices/card
        return str(device) if device.exists() else None
    except OSError:return None


def compositor_command(work,config):
    # This private bus has no service directories. Portal and file-manager
    # activation belong to the desktop and can outlive the greeter compositor.
    bus=work/'greeter-bus.conf'
    bus.write_text("""<busconfig>
  <type>session</type><listen>unix:tmpdir=/tmp</listen><auth>EXTERNAL</auth>
  <policy context="default">
    <allow send_destination="*"/><allow receive_sender="*"/><allow own="*"/>
  </policy>
</busconfig>
""")
    return ['dbus-run-session','--config-file='+str(bus),'--','start-hyprland','--','--config',str(config)]


def greeter_environment(work,state):
    # This private compositor should not start a normal user's desktop services.
    env=os.environ|{'XDG_CONFIG_HOME':str(work/'config'),'XDG_CACHE_HOME':str(state/'cache'),
        'XDG_STATE_HOME':str(state/'state'),'WALLPAPER_LAB_LOGIN_STATE':str(state),
        'XDG_SESSION_TYPE':'wayland','HYPRLAND_NO_SD_VARS':'1','HYPRLAND_NO_SD_TARGET':'1',
        'HYPRLAND_NO_SD_NOTIFY':'1'}
    for key in ['WAYLAND_DISPLAY','DISPLAY','HYPRLAND_INSTANCE_SIGNATURE','DBUS_SESSION_BUS_ADDRESS','LD_PRELOAD','LD_LIBRARY_PATH']:env.pop(key,None)
    panel=panel_device()
    if panel:env.setdefault('AQ_DRM_DEVICES',panel)
    return env


def process_identity(pid):
    proc=Path('/proc',str(pid))
    return ((proc/'stat').read_text().rsplit(')',1)[1].split()[19],str((proc/'exe').resolve()))

def stop_child(child,identity,group=False):
    if child.poll()is not None:return
    def owned():
        try:return process_identity(child.pid)==identity
        except OSError:return False
    try:fd=os.pidfd_open(child.pid)
    except ProcessLookupError:return
    try:
        if not owned():raise ValueError('Login renderer identity changed')
        def send(sig):
            if group and os.getpgid(child.pid)==child.pid:os.killpg(child.pid,sig)
            else:signal.pidfd_send_signal(fd,sig)
        send(signal.SIGTERM)
        try:child.wait(timeout=5)
        except subprocess.TimeoutExpired:
            if owned():send(signal.SIGKILL)
            child.wait(timeout=5)
    finally:os.close(fd)


def hypr_query(*args,timeout=.4):
    try:
        result=subprocess.run(['hyprctl',*args],capture_output=True,text=True,timeout=timeout,check=True)
        return result.stdout
    except (OSError,subprocess.SubprocessError,UnicodeError):
        return ''


def monitor_states(timeout=.4):
    try:
        rows=json.loads(hypr_query('-j','monitors','all',timeout=timeout))
    except ValueError:return {}
    if not isinstance(rows,list):return {}
    states={}
    for row in rows:
        if not isinstance(row,dict) or not isinstance(row.get('name'),str):continue
        if row.get('disabled') or not row.get('width') or not row.get('height'):
            state='disabled'
        elif not row.get('dpmsStatus',True):state='asleep'
        else:state='on'
        states[row['name']]=state
    return states


def settle_displays(document,timeout=3.0):
    """Run only in the private greeter, before the renderer chooses its span."""
    expected={m['name']:m for m in document.get('monitors',[])
              if isinstance(m.get('name'),str) and re.fullmatch(r'[A-Za-z0-9_.-]{1,128}',m['name'])}
    if not expected:return
    start=time.monotonic()
    deadline=start+timeout
    previous=None
    woke=set()
    retried=set()
    while (remaining:=deadline-time.monotonic())>0:
        states=monitor_states(min(.4,remaining))
        current={name:states.get(name,'missing') for name in expected}
        if current!=previous:
            syslog.syslog('Wallpaper Lab: greeter displays '+json.dumps(current,sort_keys=True))
        # Two observations avoid taking a transient one-output layout as final.
        if current==previous and all(state=='on' for state in current.values()):return
        previous=current
        for name,state in current.items():
            remaining=deadline-time.monotonic()
            if remaining<=0:break
            if state=='asleep' and name not in woke:
                action='wake'
                woke.add(name)
                command='hl.dispatch(hl.dsp.dpms({action="enable",monitor='+json.dumps(name)+'}))'
            elif state!='on' and time.monotonic()-start>=.65 and name not in retried:
                # A saved high refresh mode may not be available at cold boot.
                # Reapply only this connector, preserving position and scale.
                action='preferred mode'
                retried.add(name)
                command=monitor_rule(expected[name],preferred=True)
            else:continue
            reply=hypr_query('eval',command,timeout=min(.4,remaining))
            result='requested' if reply.strip()=='ok' else 'unconfirmed'
            syslog.syslog(f'Wallpaper Lab: greeter {name} {action} {result}')
        time.sleep(max(0,min(.12,deadline-time.monotonic())))
    syslog.syslog('Wallpaper Lab: greeter display wait expired, using available outputs')


def report_layers(pid):
    # The private compositor and its transient logs disappear after login.
    # Record only connector names, never a screenshot, field value or path.
    try:
        layers=json.loads(hypr_query('-j','layers'))
        names=sorted(name for name,output in layers.items()
                     if any(layer.get('namespace')=='wallpaper-lab-login' and layer.get('pid')==pid
                            for level in output['levels'].values() for layer in level))
        syslog.syslog('Wallpaper Lab: greeter wallpaper layers '+json.dumps(names))
    except (ValueError,TypeError,KeyError,AttributeError):
        syslog.syslog('Wallpaper Lab: greeter wallpaper layers unavailable')


def inside(bundle):
    runtime=bundle/'runtime';env=os.environ.copy();env['LD_LIBRARY_PATH']=':'.join(str(runtime/p)for p in ['.','lib','deps'])
    state=Path(os.environ.get('WALLPAPER_LAB_LOGIN_STATE','/var/lib/wallpaper-lab-login'));env['WALLPAPER_LAB_LOGIN_STATE']=str(state)
    cache=Path(os.environ['XDG_RUNTIME_DIR'])/'wallpaper-lab-login';cache.mkdir(mode=0o700,exist_ok=True)
    success=False
    settle_displays(json.loads((bundle/'login.json').read_text()))
    for name in ['login.json','fallback.json']:
        ready=cache/'ready';ready.unlink(missing_ok=True)
        with(cache/'renderer.log').open('w')as log:
            child=subprocess.Popen([str(runtime/'wallpaper-lab'),'--login-greeter',str(bundle/name),'--outputs',str(ready)],env=env,stdout=log,stderr=log)
            try:identity=process_identity(child.pid)
            except OSError:
                child.wait();continue
            try:
                deadline=time.monotonic()+30
                while child.poll()is None and not ready.exists()and time.monotonic()<deadline:time.sleep(.1)
                if not ready.exists():continue
                report_layers(child.pid)
                # Drawing failures and crashes fall back, not a silent background-only greeter.
                child.wait()
                if child.returncode==0 and 'WALLPAPER_LAB_LOGIN_STARTED' in (cache/'renderer.log').read_text():success=True;break
            finally:stop_child(child,identity)
    marker=cache/('session-started'if success else'failed');marker.touch(mode=0o600)
    if success:syslog.syslog('Wallpaper Lab: authenticated, releasing greeter compositor')
    # End only this private compositor. greetd starts the authenticated session afterwards.
    subprocess.run(['hyprctl','eval','hl.dispatch(hl.dsp.exit())'],check=False,stdout=subprocess.DEVNULL)
    return 0 if success else 1


def main():
    if len(sys.argv)==3 and sys.argv[1]=='--inside':return inside(Path(sys.argv[2]).resolve())
    if len(sys.argv)!=2 or not os.getenv('GREETD_SOCK'):raise ValueError('This session must be launched by greetd')
    bundle=Path(sys.argv[1]).resolve();state=Path('/var/lib/wallpaper-lab-login')
    with tempfile.TemporaryDirectory(prefix='wallpaper-lab-greeter-',dir=os.environ['XDG_RUNTIME_DIR'])as directory:
        work=Path(directory);config=work/'hyprland.lua'
        # Installed bundle paths contain only a fixed prefix and a numeric release identifier.
        command='/usr/bin/python3 '+str(bundle/'runtime/login_session.py')+' --inside '+str(bundle)
        config.write_text(compositor_config(bundle,command))
        env=greeter_environment(work,state)
        cache=Path(os.environ['XDG_RUNTIME_DIR'])/'wallpaper-lab-login';cache.mkdir(mode=0o700,exist_ok=True)
        for name in ['session-started','failed','ready']:(cache/name).unlink(missing_ok=True)
        with(cache/'compositor.log').open('w')as log:
            child=subprocess.Popen(compositor_command(work,config),env=env,stdout=log,stderr=log,start_new_session=True)
            try:identity=process_identity(child.pid)
            except OSError:identity=None
            if identity:
                try:
                    deadline=time.monotonic()+75
                    while child.poll()is None and not(cache/'ready').exists()and time.monotonic()<deadline:time.sleep(.1)
                    if(cache/'ready').exists():child.wait()
                finally:stop_child(child,identity,group=True)
        marker=cache/'session-started'
        if marker.exists():
            marker.unlink()
            syslog.syslog('Wallpaper Lab: greeter released, starting desktop session')
            return 0
    # If graphics cannot start, keep login possible on the allocated VT.
    os.execvp('agreety',['agreety','--cmd','/usr/bin/start-hyprland'])

if __name__=='__main__':sys.exit(main())
