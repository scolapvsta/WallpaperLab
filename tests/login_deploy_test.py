"""Exercise publication and rollback without changing the host display manager."""
from pathlib import Path
import contextlib,stat,hashlib,importlib.util,io,json,os,socket,subprocess,sys,tempfile,unittest
from unittest.mock import patch
ROOT=Path(__file__).resolve().parents[1]
def module(name,path):
    spec=importlib.util.spec_from_file_location(name,path);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);return m
d=module('deploy',ROOT/'assets/login_deploy.py');s=module('session',ROOT/'assets/login_session.py')
class LoginDeployment(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory(prefix='login-tests-');self.root=Path(self.temp.name)
    def tearDown(self):self.temp.cleanup()
    def test_copy_boundaries(self):
        source=self.root/'source';source.mkdir();(source/'file').write_text('safe');hashes={'file':hashlib.sha256(b'safe').hexdigest()}
        d.copy_manifest(source,self.root/'valid',hashes);self.assertEqual((self.root/'valid/file').read_text(),'safe')
        for mapping in [{'../escape':hashes['file']},{'/escape':hashes['file']},{'file':'0'*64},{'file/child':hashes['file']}]:
            with self.assertRaises((ValueError,OSError)):d.copy_manifest(source,self.root/'bad',mapping)
            self.assertFalse((self.root/'bad').exists())
        (source/'link').symlink_to(source/'file')
        with self.assertRaises(OSError):d.copy_manifest(source,self.root/'bad',{'link':hashes['file']})
        (source/'directory').symlink_to(source,target_is_directory=True)
        with self.assertRaises(OSError):d.copy_manifest(source,self.root/'bad',{'directory/file':hashes['file']})
        parent=self.root/'parent-link';parent.symlink_to(source,target_is_directory=True)
        with self.assertRaises(OSError):d.copy_manifest(parent,self.root/'bad',hashes)
        with self.assertRaises(FileExistsError):d.copy_manifest(source,self.root/'valid',hashes)
        self.assertEqual((self.root/'valid/file').read_text(),'safe')
        os.mkfifo(source/'pipe')
        with self.assertRaises(ValueError):d.copy_manifest(source,self.root/'bad',{'pipe':hashes['file']})
    def test_trust_boundary(self):
        helper=self.root/'helper';helper.touch()
        with patch.object(d,'ADMIN_UID',os.getuid()):
            d.trusted_file(helper,self.root)
            helper.chmod(0o664)
            with self.assertRaises(PermissionError):d.trusted_file(helper,self.root)
            helper.chmod(0o644)
            link=self.root/'link';link.symlink_to(helper)
            with self.assertRaises(PermissionError):d.trusted_file(link,self.root)
            self.root.chmod(0o777)
            with self.assertRaises(PermissionError):d.trusted_file(helper,self.root)
    def test_only_installed_helper_can_administer(self):
        for command in [['rollback'],['install',str(self.root),'deadbeef']]:
            result=subprocess.run([sys.executable,'-I',d.__file__,*command],capture_output=True,text=True)
            self.assertNotEqual(result.returncode,0)
            self.assertFalse(json.loads(result.stdout)['ok'])
    def test_preflight(self):
        with patch.object(d.shutil,'which',side_effect=lambda name,**kwargs:None if name in ('greetd','agreety') else name):
            with self.assertRaisesRegex(ValueError,'greetd, agreety'):d.check_dependencies()
        with patch.object(d.shutil,'which',return_value='/usr/bin/tool'),patch.object(d.pwd,'getpwnam',side_effect=KeyError):
            with self.assertRaisesRegex(ValueError,'greeter'):d.check_dependencies()
    def test_publication_and_rollback(self):
        runtime=self.root/'runtime';runtime.mkdir()
        for name in ['wallpaper-lab','liblinux-wallpaperengine-lib.so','login_session.py','login_deploy.py']:(runtime/name).write_text('fixture')
        project=self.root/'project';project.mkdir();(project/'project.json').write_text('{"type":"video","file":"image.ppm"}');(project/'image.ppm').write_text('fixture')
        profiles=self.root/'profiles.json';profiles.write_text(json.dumps({str(project):{'position':{'x':.4,'y':0,'zoom':1},'image':{'brightness':.2}}}))
        font=self.root/'font';font.write_text('font fixture')
        file=self.root/'login.json';file.write_text(json.dumps({'renderer':str(runtime/'wallpaper-lab'),'project':str(project),'source':str(project),'assets':str(project),'profile_file':str(profiles),'font':'Example','widgets':{'clock':{'font':'Clock font'},'date':{'font':'Date font'}},'profiles':{str(project):{'x':.4}},'owner':os.getpid(),'prepared_wallpapers':{'DP-2':{'source':str(project),'project':str(project),'assets':str(project),'profile_file':str(profiles),'image_profile':{'brightness':.2}}}}))
        base=self.root/'system';config=self.root/'greetd/config.toml';alias=self.root/'display-manager.service';alias.symlink_to('/usr/lib/systemd/system/sddm.service');config.parent.mkdir();config.write_text('old config')
        pam=self.root/'greetd-pam';pam.write_text('auth include system-login\nsession include system-login\n');original_pam=pam.read_bytes();module=self.root/'pam_gnome_keyring.so';module.touch()
        with patch.multiple(d,BASE=base,STATE=self.root/'state',CONFIG=config,ALIAS=alias,PAM=pam,KEYRING_MODULE=module),patch.object(d.subprocess,'check_output',return_value=str(font)),contextlib.redirect_stdout(io.StringIO()):
            admin=base/'admin';admin.mkdir(parents=True)
            (admin/'login_deploy.py').write_text('fixture')
            (admin/'runtime.json').write_text(json.dumps(d.runtime_hashes(runtime)))
            prepared=d.prepare(file);package=Path(prepared['package']);manifest=json.loads((package/'manifest.json').read_text());bundle=package/'bundle';doc=json.loads((bundle/'login.json').read_text())
            self.assertNotIn('owner',doc);self.assertEqual(doc['source'],str(base/'releases'/manifest['release']/'project'));self.assertEqual(doc['profiles'][doc['source']],{'x':.4});self.assertTrue((bundle/'font.ttf').exists());self.assertEqual(len(doc['font_files']),2);self.assertTrue(all((bundle/Path(f).name).exists()for f in doc['font_files']));self.assertFalse((bundle/'runtime/sddm-assets').exists());record=doc['prepared_wallpapers']['DP-2'];self.assertEqual(record['source'],str(base/'releases'/manifest['release']/'project-0'));self.assertTrue((bundle/'project-0/project.json').exists());self.assertEqual(json.loads((bundle/'profile-0.json').read_text())[record['source']]['image']['brightness'],.2);self.assertEqual(doc['wallpapers']['DP-2'],record['source'])
            calls=[]
            def run(args,**kwargs):
                calls.append(args)
                if 'enable' in args:
                    alias.unlink(missing_ok=True);alias.symlink_to('/usr/lib/systemd/system/greetd.service')
                return subprocess.CompletedProcess(args,0)
            with patch.multiple(d,ADMIN_UID=os.getuid(),TRUST_ROOT=self.root),patch.object(d.os,'geteuid',return_value=0),patch.object(d.pwd,'getpwnam',return_value=type('User',(),{'pw_uid':os.getuid(),'pw_gid':os.getgid()})()),patch.object(d.shutil,'which',side_effect=lambda x,**kwargs:'/usr/bin/'+x),patch.object(d.subprocess,'run',side_effect=run):
                self.assertEqual(prepared['count'],len(manifest['files']))
                self.assertEqual(prepared['bytes'],sum((bundle/k).stat().st_size for k in manifest['files']))
                self.assertEqual(stat.S_IMODE(package.stat().st_mode),0o700)
                self.assertFalse((bundle/'runtime/login_deploy.py').exists())
                d.verify_runtime(manifest['files'])
                with patch.dict(os.environ,PKEXEC_UID=str(os.getuid()+1)):
                    with self.assertRaises(PermissionError):d.read_manifest(package,prepared['sha256'])
                def publish():
                    return d.install(package,prepared['sha256'])
                with self.assertRaises(ValueError):d.install(package,'f'*64)
                original=(package/'manifest.json').read_bytes()
                (package/'manifest.json').unlink();(package/'manifest.json').symlink_to(file)
                with self.assertRaises(OSError):publish()
                (package/'manifest.json').unlink()
                malicious=manifest['files'].copy()
                malicious['runtime/login_session.py']='a'*64
                (package/'manifest.json').write_text(json.dumps(manifest|{'files':malicious}))
                with self.assertRaisesRegex(ValueError,'runtime'):d.install(package,d.digest(package/'manifest.json'))
                (package/'manifest.json').write_bytes(original)
                self.assertEqual(config.read_text(),'old config')
                self.assertFalse((base/'installed.json').exists())
                publish();installed=json.loads((base/'installed.json').read_text());self.assertIn('greeter',config.read_text());self.assertTrue((Path(installed['bundle'])/'assets').is_dir());self.assertEqual(calls[0],['/usr/bin/systemctl','enable','--force','greetd.service']);self.assertNotIn('--now',str(calls));self.assertIn('session optional pam_gnome_keyring.so auto_start',pam.read_text())
                target=Path(installed['bundle'])
                self.assertEqual(stat.S_IMODE(target.stat().st_mode),0o750)
                self.assertEqual(stat.S_IMODE((target/'login.json').stat().st_mode),0o640)
                self.assertEqual(stat.S_IMODE((target/'runtime/wallpaper-lab').stat().st_mode),0o750)
                self.assertEqual(stat.S_IMODE((base/'installed.json').stat().st_mode),0o600)
                self.assertIn('python3 -I ',config.read_text())
                before=config.read_bytes();config.write_text('external change')
                with self.assertRaisesRegex(ValueError,'configuration changed'):d.rollback()
                config.write_bytes(before)
                alias.unlink();alias.symlink_to('/usr/lib/systemd/system/sddm.service')
                with self.assertRaisesRegex(ValueError,'display manager'):d.rollback()
                alias.unlink();alias.symlink_to('/usr/lib/systemd/system/greetd.service')
                second=self.root/'second';second.mkdir();(second/'input.json').write_bytes(file.read_bytes());published=d.prepare(second/'input.json');d.install(Path(published['package']),published['sha256']);updated=json.loads((base/'installed.json').read_text());self.assertEqual(updated['backup'],installed['backup']);self.assertNotEqual(updated['bundle'],installed['bundle'])
                self.assertEqual(pam.read_text().count('auth optional pam_gnome_keyring.so'),1);applied=pam.read_bytes();pam.write_bytes(applied+b'# external edit\n');
                with self.assertRaises(ValueError):d.rollback()
                self.assertTrue((base/'installed.json').exists());pam.write_bytes(applied);d.rollback();self.assertEqual(config.read_text(),'old config');self.assertEqual(os.readlink(alias),'/usr/lib/systemd/system/sddm.service');self.assertFalse((base/'installed.json').exists());self.assertEqual(pam.read_bytes(),original_pam)
                third=self.root/'third';third.mkdir();(third/'input.json').write_bytes(file.read_bytes());retry=d.prepare(third/'input.json')
                write=d.atomic
                def fail_receipt(path,*args,**kwargs):
                    if path==base/'installed.json':raise OSError('receipt failure')
                    return write(path,*args,**kwargs)
                with patch.object(d,'atomic',side_effect=fail_receipt):
                    with self.assertRaisesRegex(OSError,'receipt failure'):d.install(Path(retry['package']),retry['sha256'])
                self.assertEqual(config.read_text(),'old config');self.assertEqual(pam.read_bytes(),original_pam)
                self.assertFalse((base/'installed.json').exists());self.assertFalse((base/'current').is_symlink())
                self.assertEqual(os.readlink(alias),'/usr/lib/systemd/system/sddm.service')
    def test_compositor_geometry(self):
        bundle=self.root/'bundle';bundle.mkdir();(bundle/'login.json').write_text(json.dumps({'monitors':[{'name':'DP-1','width':2560,'height':1440,'refreshRate':144.00301,'x':1920,'y':0,'scale':1,'transform':0}]}))
        text=s.compositor_config(bundle,'/usr/bin/example');self.assertIn('2560x1440@144.003',text);self.assertIn('xwayland={enabled=false}',text);self.assertIn('hyprland.start',text);self.assertIn('1920x0',text);self.assertIn('enforce_permissions=true',text);self.assertIn('"screencopy", "deny"',text)
        (bundle/'login.json').write_text(json.dumps({'monitors':[{'name':'DP-1','width':-1,'height':1,'x':0,'y':0}]}))
        with self.assertRaises(ValueError):s.compositor_config(bundle,'example')
    def test_preferred_login_monitor(self):
        monitor=dict(width=1920,height=1080,x=0,y=0)
        doc=dict(monitors=[monitor|dict(name='DP-1'),monitor|dict(name='DP-2',x=1920)],ui_outputs='primary',ui_primary='DP-2')
        def config():
            (self.root/'login.json').write_text(json.dumps(doc))
            return s.compositor_config(self.root,'example')
        text=config()
        self.assertIn('default_monitor="DP-2"',text)
        self.assertLess(text.index('output="DP-2"'),text.index('output="DP-1"'))
        doc['ui_primary']='disconnected'
        self.assertNotIn('default_monitor',config())
        doc.update(ui_primary='DP-1',ui_outputs='all')
        self.assertNotIn('default_monitor',config())
    def test_greeter_release(self):
        ready=self.root/'ready'
        for message,expected in [(b'S',True),(b'?',False),(b'',False)]:
            receiver,sender=socket.socketpair()
            with receiver,sender,patch.object(s,'report_layers') as layers:
                fd=sender.fileno()
                code=f'import os;print("WALLPAPER_LAB_LOGIN_STARTED");os.write({fd},{message!r})'
                with subprocess.Popen([sys.executable,'-c',code],pass_fds=(fd,),stdout=subprocess.DEVNULL) as child:
                    sender.close()
                    self.assertEqual(s.await_release(child,receiver,ready),expected)
                    self.assertEqual(layers.called,ready.exists())
            ready.touch()
    def test_display_recovery(self):
        monitor=dict(width=1920,height=1080,refreshRate=144,x=0,y=0)
        doc={'monitors':[monitor|dict(name='DP-1'),monitor|dict(name='DP-2',x=1920)]}
        def attempt(states,timeout=3):
            commands=[];clock=[0.]
            def probe(*args,timeout):
                if args[0]=='eval':
                    commands.append(args[1])
                    return 'ok'
                self.assertEqual(args,('-j','monitors','all'))
                state=states.pop(0) if len(states)>1 else states[0]
                rows=[monitor|dict(name='DP-1',dpmsStatus=True)]
                if state!='missing':
                    rows.append(monitor|dict(name='DP-2',dpmsStatus=state!='asleep',disabled=state=='disabled'))
                return json.dumps(rows)
            def sleep(t):clock[0]+=t
            with patch.object(s.time,'monotonic',side_effect=lambda:clock[0]),patch.object(s.time,'sleep',side_effect=sleep),patch.object(s,'hypr_query',side_effect=probe),patch.object(s.syslog,'syslog'):
                s.settle_displays(doc,timeout)
            self.assertLessEqual(clock[0],timeout)
            return commands,clock[0]
        commands,delay=attempt(['on'])
        self.assertEqual(commands,[]);self.assertLess(delay,.03)
        commands,delay=attempt(['missing','missing','on'])
        self.assertEqual(commands,[]);self.assertLess(delay,.65)
        commands,delay=attempt(['asleep','asleep','on'])
        self.assertEqual(len(commands),1)
        self.assertIn('action="enable",monitor="DP-2"',commands[0])
        commands,delay=attempt(['disabled']*7+['on'])
        self.assertEqual(len(commands),1)
        self.assertIn('output="DP-2",disabled=false,mode="preferred",position="1920x0"',commands[0])
        commands,delay=attempt(['missing'])
        self.assertEqual(len(commands),1);self.assertAlmostEqual(delay,3.)
        commands,delay=attempt(['asleep'])
        self.assertEqual(len(commands),2)
        self.assertNotIn('DP-1',str(commands))
        with self.assertRaises(ValueError):s.monitor_rule(monitor|dict(name='invalid"output'))
    def test_missing_panorama_rescan(self):
        for name,state in [('card1-DP-1','connected'),('card1-DP-2','disconnected')]:
            path=self.root/name;path.mkdir();(path/'status').write_text(state+'\n')
        kernel=s.connector_states(self.root)
        self.assertEqual(kernel,{'DP-1':'connected','DP-2':'disconnected'})
        missing={'DP-1':'on','DP-2':'missing'}
        self.assertFalse(s.needs_rescan(missing,{},kernel))
        self.assertTrue(s.needs_rescan(missing,{'DP-2':'connected'},kernel))
        self.assertFalse(s.needs_rescan({'DP-1':'missing'},kernel,kernel))
        self.assertFalse(s.needs_rescan({'DP-1':'asleep','DP-2':'on'},kernel,kernel))
        doc=dict(mode='span',outputs=['DP-1','DP-2'])
        with patch.dict(os.environ,{'WALLPAPER_LAB_RESCAN':'0','WALLPAPER_LAB_CONNECTED':'DP-1'}),patch.object(s,'settle_displays',return_value=missing),patch.object(s,'connector_states',return_value={'DP-2':'connected'}),patch.object(s,'hypr_query') as query,patch.object(s.syslog,'syslog'):
            self.assertTrue(s.prepare_displays(doc|dict(mode='mirror'),self.root))
            self.assertFalse(s.prepare_displays(doc,self.root))
            self.assertTrue((self.root/'rescan').exists())
            os.environ['WALLPAPER_LAB_RESCAN']='1'
            self.assertTrue(s.prepare_displays(doc,self.root))
            query.assert_called_once_with('eval','hl.dispatch(hl.dsp.exit())',timeout=.5)
    def test_rescan_before_renderer_only(self):
        cache=self.root/'wallpaper-lab-login'
        (self.root/'login.json').write_text('{}')
        attempts=[]
        def command(work,config):
            attempts.append(work)
            script="""import os
from pathlib import Path
cache=Path(os.environ['XDG_RUNTIME_DIR'])/'wallpaper-lab-login'
if os.environ['WALLPAPER_LAB_RESCAN']=='0':
    (cache/'rescan').touch()
else:
    assert not (cache/'rescan').exists()
    (cache/'ready').touch()
    (cache/'session-started').touch()
"""
            return [sys.executable,'-c',script]
        with patch.dict(os.environ,{'XDG_RUNTIME_DIR':str(self.root),'GREETD_SOCK':'fixture'}),patch.object(s.sys,'argv',['session',str(self.root)]),patch.object(s,'compositor_command',side_effect=command),patch.object(s.syslog,'syslog'),patch.object(s.os,'execvp',side_effect=AssertionError('unexpected fallback')):
            self.assertEqual(s.main(),0)
        self.assertEqual(len(attempts),2)
        self.assertFalse((cache/'rescan').exists())
    def test_greeter_diagnostics(self):
        layer=dict(namespace='wallpaper-lab-login',pid=98)
        data={'DP-1':{'levels':{'3':[layer]}},'DP-2':{'levels':{'3':[layer|dict(pid=99)]}}}
        with patch.object(s,'hypr_query',return_value=json.dumps(data)),patch.object(s.syslog,'syslog')as log:
            s.report_layers(98)
            log.assert_called_once_with('Wallpaper Lab: greeter wallpaper layers ["DP-1"]')
        with patch.object(s,'hypr_query',return_value='no reply'),patch.object(s.syslog,'syslog'):
            self.assertEqual(s.monitor_states(),{})
            s.report_layers(98)
    def test_private_bus(self):
        config=self.root/'hyprland.lua'
        command=s.compositor_command(self.root,config)
        self.assertIn('--config-file='+str(self.root/'greeter-bus.conf'),command)
        self.assertNotIn('servicedir',(self.root/'greeter-bus.conf').read_text())
        self.assertEqual(command[-4:],['start-hyprland','--','--config',str(config)])
    def test_greeter_isolation(self):
        drm=self.root/'drm';devices=self.root/'devices'
        devices.mkdir();(devices/'card1').touch()
        (drm/'card0').mkdir(parents=True);(drm/'card1/device').mkdir(parents=True)
        (drm/'card1/device/driver').symlink_to(self.root/'i915')
        panel=drm/'card1-eDP-1/status';panel.parent.mkdir();panel.write_text('connected')
        monitor=drm/'card0-DP-1/status';monitor.parent.mkdir();monitor.write_text('disconnected')
        self.assertEqual(s.panel_device(drm,devices),str(devices/'card1'))
        monitor.write_text('connected')
        self.assertIsNone(s.panel_device(drm,devices))
        panel.write_text('disconnected')
        self.assertIsNone(s.panel_device(drm,devices))
        with patch.dict(os.environ,{'WAYLAND_DISPLAY':'other','GREETD_SOCK':'test'},clear=True),patch.object(s,'panel_device',return_value='/dev/dri/card1'):
            env=s.greeter_environment(self.root,self.root)
            self.assertEqual(env['HYPRLAND_NO_SD_TARGET'],'1')
            self.assertEqual(env['XDG_SESSION_TYPE'],'wayland')
            self.assertNotIn('WAYLAND_DISPLAY',env)
            self.assertEqual(env['GREETD_SOCK'],'test')
            self.assertNotIn('AQ_DRM_DEVICES',os.environ)
    def test_pid_guard(self):
        child=subprocess.Popen(['/usr/bin/sleep','20'])
        try:
            identity=s.process_identity(child.pid)
            with self.assertRaises(ValueError):s.stop_child(child,('wrong',identity[1]))
            self.assertIsNone(child.poll());s.stop_child(child,identity);self.assertIsNotNone(child.poll())
        finally:
            if child.poll()is None:child.terminate();child.wait()
if __name__=='__main__':unittest.main()
