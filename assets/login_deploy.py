"""Export and publish a standalone native login bundle. Never restart a live session."""
from pathlib import Path
import argparse,contextlib,re,fcntl,hashlib,json,os,pwd,shutil,stat,subprocess,sys,tempfile,time

BASE=Path('/usr/local/lib/wallpaper-lab-login')
ADMIN_UID=0
TRUST_ROOT=Path('/')
MANIFEST_LIMIT=16*1024*1024
STATE=Path('/var/lib/wallpaper-lab-login')
CONFIG=Path('/etc/greetd/config.toml')
PAM=Path('/etc/pam.d/greetd')
KEYRING_MODULE=Path('/usr/lib/security/pam_gnome_keyring.so')
ALIAS=Path('/etc/systemd/system/display-manager.service')
RUNTIME_FILES=['wallpaper-lab','liblinux-wallpaperengine-lib.so','libcef.so','libEGL.so','libGLESv2.so','libvk_swiftshader.so','v8_context_snapshot.bin','vk_swiftshader_icd.json','chrome_100_percent.pak','chrome_200_percent.pak','resources.pak','icudtl.dat','login_session.py']
RUNTIME_DIRS=['lib','deps','locales','fonts','licenses','login-assets']

def atomic(path,data,mode=0o644):
    path.parent.mkdir(parents=True,exist_ok=True)
    fd,name=tempfile.mkstemp(dir=path.parent,prefix='.'+path.name+'-')
    temporary=Path(name)
    try:
        with os.fdopen(fd,'wb')as f:
            os.fchmod(fd,mode)
            f.write(data.encode()if isinstance(data,str)else data);f.flush();os.fsync(fd)
        temporary.replace(path)
    finally:temporary.unlink(missing_ok=True)

def trusted_file(path,root):
    """The entire path must be controlled by the system administrator."""
    for entry in [path,*path.parents]:
        info=entry.lstat()
        expected=stat.S_ISREG if entry==path else stat.S_ISDIR
        if not expected(info.st_mode)or info.st_uid!=ADMIN_UID or info.st_mode&0o022:
            raise PermissionError('Untrusted login administrator path: '+str(entry))
        if entry==root:return
    raise PermissionError('Invalid login administrator path')

def admin_file(name):
    path=BASE/'admin'/name
    try:trusted_file(path,TRUST_ROOT)
    except FileNotFoundError:raise ValueError('Missing trusted login component')from None
    return path

def runtime_entries(runtime):
    for name in ['wallpaper-lab','liblinux-wallpaperengine-lib.so','login_session.py']:
        if not(runtime/name).is_file():raise ValueError('Incomplete native login runtime: '+name)
    for name in RUNTIME_FILES:
        if(runtime/name).is_file():yield runtime/name
    for name in RUNTIME_DIRS:
        folder=runtime/name
        if folder.is_dir():
            for child in folder.rglob('*'):
                if '__pycache__'not in child.parts and child.name!='libsteam_api.so'and child.is_file():yield child

def runtime_hashes(runtime):
    return {'runtime/'+str(path.relative_to(runtime)):digest(path) for path in runtime_entries(runtime)}

def verify_runtime(wanted):
    pins=json.loads(admin_file('runtime.json').read_text())
    actual={p:checksum for p,checksum in wanted.items() if p.startswith('runtime/')}
    if not {'runtime/wallpaper-lab','runtime/liblinux-wallpaperengine-lib.so','runtime/login_session.py'}.issubset(actual)or pins!=actual:
        raise ValueError('Unapproved login runtime')

def digest(path):
    with path.open('rb')as file:return hashlib.file_digest(file,'sha256').hexdigest()

def checked_copy(source,destination):
    """Reject special files and escaping symlinks in exported wallpaper projects."""
    source=source.resolve();destination.mkdir(parents=True)
    for entry in source.rglob('*'):
        target=destination/entry.relative_to(source)
        if entry.is_symlink():raise ValueError('Login export does not accept project symlinks: '+str(entry))
        if entry.is_dir():target.mkdir(exist_ok=True)
        elif entry.is_file():shutil.copy2(entry,target)
        else:raise ValueError('Special file in login export: '+str(entry))

def rewrite(value,mappings):
    if isinstance(value,dict):return {k:rewrite(v,mappings)for k,v in value.items()}
    if isinstance(value,list):return [rewrite(v,mappings)for v in value]
    if isinstance(value,str):
        for source,target in mappings:
            if value==str(source)or value.startswith(str(source)+'/'):return str(target)+value[len(str(source)):]
    return value

@contextlib.contextmanager
def stage_directory(source):
    if not source.is_absolute()or '..'in source.parts:raise ValueError('Invalid package path')
    root=os.open('/',os.O_RDONLY|os.O_DIRECTORY)
    try:
        for part in source.parts[1:]:
            child=os.open(part,os.O_RDONLY|os.O_DIRECTORY|os.O_NOFOLLOW,dir_fd=root)
            os.close(root);root=child
    except BaseException:
        os.close(root);raise
    try:yield root
    finally:os.close(root)

def check_source(fd):
    info=os.fstat(fd)
    if not stat.S_ISREG(info.st_mode):raise ValueError('Special file in package')
    if info.st_uid!=int(os.environ.get('PKEXEC_UID',os.getuid())):raise PermissionError('Wrong package owner')

def read_manifest(package,expected):
    with stage_directory(package)as root:
        fd=os.open('manifest.json',os.O_RDONLY|os.O_NOFOLLOW|os.O_NONBLOCK,dir_fd=root)
        with os.fdopen(fd,'rb')as f:
            check_source(fd);data=f.read(MANIFEST_LIMIT+1)
    if len(data)>MANIFEST_LIMIT or hashlib.sha256(data).hexdigest()!=expected:raise ValueError('Login manifest changed')
    manifest=json.loads(data)
    if manifest.get('schema')!=2 or not re.fullmatch('[0-9]{1,24}',manifest['release']):raise ValueError('Invalid login manifest')
    wanted=manifest['files']
    if not isinstance(wanted,dict)or not {'project/project.json','login.json','fallback/project.json','fallback.json','wallpaper_profiles.json','settings.json'}.issubset(wanted):raise ValueError('Incomplete login package')
    verify_runtime(wanted)
    for name in wanted:
        if not re.fullmatch(r'(?:runtime|project(?:-[0-9]+)?|assets|fallback)/.+|(?:widget-font-[0-9]+|font)\.ttf|(?:login|settings|wallpaper_profiles|fallback|profile-[0-9]+)\.json',name):raise ValueError('Unexpected login package file')
    return manifest

def copy_manifest(source,target,wanted,group=None,remaining=None):
    """No privileged traversal through user-controlled symlinks or special files."""
    if not isinstance(wanted,dict)or not wanted:raise ValueError('Empty login package')
    with stage_directory(source)as root:
        target.mkdir(mode=0o700)
        try:
            copy_files(root,target,wanted,remaining)
            (target/'assets').mkdir(exist_ok=True)
            if group is not None:
                for p in target.rglob('*'):
                    os.chown(p,-1,group);p.chmod(0o750 if p.is_dir()or p==target/'runtime/wallpaper-lab'else 0o640)
                os.chown(target,-1,group);target.chmod(0o750)
        except BaseException:
            shutil.rmtree(target);raise

def copy_files(root,target,wanted,remaining):
    for relative,digest in wanted.items():
        parts=relative.split('/')
        if any(p in ('','.', '..')for p in parts)or not isinstance(digest,str)or len(digest)!=64:raise ValueError('Unsafe package path')
        directory=os.dup(root)
        try:
            for part in parts[:-1]:
                child=os.open(part,os.O_RDONLY|os.O_DIRECTORY|os.O_NOFOLLOW,dir_fd=directory)
                os.close(directory);directory=child
            fd=os.open(parts[-1],os.O_RDONLY|os.O_NOFOLLOW|os.O_NONBLOCK,dir_fd=directory)
            with os.fdopen(fd,'rb')as incoming:
                check_source(fd)
                destination=target.joinpath(*parts);destination.parent.mkdir(parents=True,exist_ok=True)
                checksum=hashlib.sha256()
                with destination.open('xb')as outgoing:
                    while chunk:=incoming.read(1024*1024):
                        if remaining is not None:
                            remaining-=len(chunk)
                            if remaining<0:raise ValueError('Login package size changed')
                        checksum.update(chunk);outgoing.write(chunk)
                if checksum.hexdigest()!=digest:raise ValueError('Login package checksum changed')
        finally:os.close(directory)
    if remaining:raise ValueError('Login package size changed')

def prepare(file,verify=False):
    document=json.loads(file.read_text());runtime=Path(document['renderer']).resolve().parent
    destination=file.parent/'publication';destination.mkdir(mode=0o700)
    release=str(time.time_ns());system=BASE/'releases'/release
    staged=destination/'bundle';staged.mkdir(mode=0o700)
    for path in runtime_entries(runtime):
        target=staged/'runtime'/path.relative_to(runtime)
        target.parent.mkdir(parents=True,exist_ok=True)
        shutil.copyfile(path,target)
    project=Path(document['project']).resolve();assets=Path(document['assets']).resolve()
    checked_copy(project,staged/'project')
    # Local images/videos do not need the Steam asset tree.
    if assets==project:(staged/'assets').mkdir()
    else:checked_copy(assets,staged/'assets')
    profiles=json.loads(Path(document['profile_file']).read_text())
    profile=profiles.get(document['source'],{})
    mappings=[(project,system/'project'),(Path(document['source']).resolve(),system/'project'),(assets,system/'assets'),(runtime,system/'runtime')]
    for path in (staged/'project').rglob('*.json'):
        try:value=json.loads(path.read_text())
        except(UnicodeError,ValueError):continue
        path.write_text(json.dumps(rewrite(value,mappings),indent=2)+'\n')
    profile=rewrite(profile,mappings)
    # File properties outside the selected project must be deliberately imported first.
    for value in profile.get('properties',{}).values():
        if isinstance(value,str)and value.startswith('/')and not value.startswith(str(system)+'/'):
            raise ValueError('Import external scene property files into the project before publishing')
    # Each independent output gets its own project and profile; repeated source
    # projects may still have different placement or colour settings.
    independent={}
    for index,(output,record) in enumerate(document.get('prepared_wallpapers',{}).items()):
        folder='project-'+str(index);chosen=Path(record['project']).resolve();checked_copy(chosen,staged/folder)
        specific=[(chosen,system/folder),(Path(record['source']).resolve(),system/folder),(assets,system/'assets'),(runtime,system/'runtime')]
        for path in (staged/folder).rglob('*.json'):
            try:value=json.loads(path.read_text())
            except(UnicodeError,ValueError):continue
            path.write_text(json.dumps(rewrite(value,specific),indent=2)+'\n')
        selected=json.loads(Path(record['profile_file']).read_text()).get(record['source'],{})
        selected=rewrite(selected,specific)
        for value in selected.get('properties',{}).values():
            if isinstance(value,str)and value.startswith('/')and not value.startswith(str(system)+'/'):raise ValueError('Import external scene property files into the project before publishing')
        profile_name='profile-'+str(index)+'.json';(staged/profile_name).write_text(json.dumps({str(system/folder):selected},indent=2)+'\n')
        independent[output]=record|dict(project=str(system/folder),source=str(system/folder),assets=str(system/'assets'),profile_file=str(system/profile_name))
    original=document['source'];document=rewrite(document,mappings);document.pop('owner',None)
    document.update(renderer=str(system/'runtime/wallpaper-lab'),project=str(system/'project'),assets=str(system/'assets'),profile_file=str(system/'wallpaper_profiles.json'),source=str(system/'project'))
    # Draft-only project maps contain unrelated library paths and creator settings.
    for key in ['project_profiles','variants','resolutions']:document.pop(key,None)
    document['profiles']={str(system/'project'):document.get('profiles',{}).get(original,{})}
    document['prepared_wallpapers']=independent
    document['wallpapers']={output:record['source']for output,record in independent.items()}
    document['output_profiles']={}
    bundled={'Oxanium':'oxanium/Oxanium[wght].ttf','Orbitron':'orbitron/Orbitron[wght].ttf','Rajdhani':'rajdhani/Rajdhani-SemiBold.ttf','Silkscreen':'silkscreen/Silkscreen-Regular.ttf'}
    candidate=runtime/'fonts'/bundled.get(document['font'],'missing')
    font=str(candidate)if candidate.is_file()else subprocess.check_output(['fc-match','-f','%{file}',document['font']],text=True).strip()
    if font and Path(font).is_file():
        shutil.copy2(font,staged/'font.ttf');document['font_file']=str(system/'font.ttf')
    document['font_files']=[]
    families={w.get('font','')for w in document.get('widgets',{}).values()}-{''}
    for index,family in enumerate(sorted(families)):
        selected=runtime/'fonts'/bundled.get(family,'missing')
        path=str(selected)if selected.is_file()else subprocess.check_output(['fc-match','-f','%{file}',family],text=True).strip()
        if path and Path(path).is_file():
            name='widget-font-'+str(index)+'.ttf';shutil.copy2(path,staged/name);document['font_files'].append(str(system/name))
    (staged/'login.json').write_text(json.dumps(document,indent=2)+'\n')
    (staged/'wallpaper_profiles.json').write_text(json.dumps({str(system/'project'):profile},indent=2)+'\n')
    (staged/'settings.json').write_text(json.dumps({'muted':document.get('muted',True)})+'\n')
    # A solid native image remains usable if the chosen project fails at boot.
    fallback=staged/'fallback';fallback.mkdir();(fallback/'background.ppm').write_bytes(b'P6\n2 2\n255\n'+bytes([13,20,31])*4)
    (fallback/'project.json').write_text(json.dumps({'type':'video','file':'background.ppm','title':'Wallpaper Lab'}))
    safe=document|dict(project=str(system/'fallback'),assets=str(system/'assets'),title='Wallpaper Lab',mode='mirror',prepared_wallpapers={})
    (staged/'fallback.json').write_text(json.dumps(safe,indent=2)+'\n')
    hashes={str(p.relative_to(staged)):digest(p)for p in sorted(staged.rglob('*'))if p.is_file()}
    if verify:verify_runtime(hashes)
    size=sum((staged/path).stat().st_size for path in hashes)
    manifest={'schema':2,'bytes':size,'release':release,'files':hashes,'required_packages':['greetd','greetd-agreety','hyprland','polkit','dbus']}
    (destination/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
    result={'ok':True,'package':str(destination),'sha256':digest(destination/'manifest.json'),'count':len(hashes),'bytes':size}
    print(json.dumps(result));return result

def check_dependencies():
    # Preflight uses the same system search path as the privileged installation.
    commands=['greetd','agreety','Hyprland','start-hyprland','hyprctl','dbus-run-session','pkexec']
    missing=[name for name in commands if not shutil.which(name,path=os.defpath)]
    if missing:raise ValueError('Missing login commands: '+', '.join(missing))
    try:return pwd.getpwnam('greeter')
    except KeyError:raise ValueError('Missing greetd system user: greeter')from None

def backup_path(record):
    path=Path(record['backup'])
    if path.parent!=BASE/'backups'or not re.fullmatch('[0-9]{1,24}',path.name):raise ValueError('Unknown login backup')
    trusted_file(path/'state.json',TRUST_ROOT)
    return path

def active_installation():
    receipt=BASE/'installed.json'
    if not receipt.exists():return None
    trusted_file(receipt,TRUST_ROOT)
    record=json.loads(receipt.read_text())
    if not CONFIG.is_file()or digest(CONFIG)!=record.get('config_sha256'):raise ValueError('Login configuration changed outside Wallpaper Lab')
    if not ALIAS.is_symlink()or Path(os.readlink(ALIAS)).name!='greetd.service' or os.readlink(ALIAS)!=record.get('alias',os.readlink(ALIAS)):
        raise ValueError('System display manager changed outside Wallpaper Lab')
    if not (BASE/'current').is_symlink()or os.readlink(BASE/'current')!=record['bundle']:raise ValueError('Login release changed outside Wallpaper Lab')
    path=backup_path(record)
    pam_hash=path/'greetd-pam.applied.sha256'
    if pam_hash.exists()and(not PAM.is_file()or digest(PAM)!=pam_hash.read_text()):raise ValueError('PAM configuration changed outside Wallpaper Lab')
    return path

def install(package,expected):
    if os.geteuid()!=0:raise PermissionError('System login installation requires administrator authentication')
    manifest=read_manifest(package,expected);release=manifest['release']
    greeter=check_dependencies()
    if not isinstance(manifest['bytes'],int)or not 0<manifest['bytes']<shutil.disk_usage(BASE).free:
        raise ValueError('Not enough disk space for login package')
    with(BASE/'publication.lock').open('w')as lock:
        fcntl.flock(lock,fcntl.LOCK_EX)
        for path in [PAM,CONFIG]:
            if path.is_symlink()or(path.exists()and not path.is_file()):raise ValueError('Unsupported system configuration path')
        if ALIAS.exists()and not ALIAS.is_symlink():raise ValueError('Unsupported display manager alias')
        original=active_installation()
        backup=BASE/'backups'/release
        original_backup=str(original or backup)
        installed=BASE/'installed.json'
        previous={'display_manager':os.readlink(ALIAS)if ALIAS.is_symlink()else None,'current':os.readlink(BASE/'current')if(BASE/'current').is_symlink()else None,'had_config':CONFIG.exists(),'had_installed':installed.exists()}
        target=BASE/'releases'/release
        target.parent.mkdir(mode=0o700,exist_ok=True)
        os.chown(target.parent,-1,greeter.pw_gid);target.parent.chmod(0o750)
        copy_manifest(package/'bundle',target,manifest['files'],greeter.pw_gid,manifest['bytes'])
        backup.parent.mkdir(mode=0o700,exist_ok=True);backup.parent.chmod(0o700);backup.mkdir(mode=0o700)
        if CONFIG.exists():shutil.copy2(CONFIG,backup/'greetd-config.toml')
        if installed.exists():shutil.copy2(installed,backup/'installed.json')
        atomic(backup/'state.json',json.dumps(previous,indent=2)+'\n',0o600)
        STATE.mkdir(mode=0o700,parents=True,exist_ok=True)
        if STATE.is_symlink():raise ValueError('Invalid login state directory')
        os.chown(STATE,greeter.pw_uid,greeter.pw_gid);STATE.chmod(0o700)
        command='/usr/bin/python3 -I '+str(target/'runtime/login_session.py')+' '+str(target)
        config='[terminal]\nvt = 1\n\n[default_session]\ncommand = '+json.dumps(command)+'\nuser = "greeter"\n'
        # Keep keyring unlock in PAM. The application never handles keyring secrets.
        pam_original=PAM.read_bytes()if PAM.is_file()else None
        pam_updated=pam_original
        if pam_original is not None and KEYRING_MODULE.is_file():
            lines=pam_original.decode().splitlines();active=[line for line in lines if line.strip()and not line.lstrip().startswith('#')]
            additions=[]
            if not any(line.lstrip('-').split()[0]=='auth'and 'pam_gnome_keyring.so'in line for line in active):additions.append('auth optional pam_gnome_keyring.so')
            if not any(line.lstrip('-').split()[0]=='session'and 'pam_gnome_keyring.so'in line for line in active):additions.append('session optional pam_gnome_keyring.so auto_start')
            if additions:pam_updated=pam_original.rstrip()+b'\n\n# Wallpaper Lab: unlock the login keyring through PAM.\n'+('\n'.join(additions)+'\n').encode()
        try:
            if pam_updated!=pam_original:
                for snapshot in {backup,Path(original_backup)}:
                    shutil.copy2(PAM,snapshot/'greetd-pam.original')
                    atomic(snapshot/'greetd-pam.applied.sha256',hashlib.sha256(pam_updated).hexdigest(),0o600)
                atomic(PAM,pam_updated,stat.S_IMODE(PAM.stat().st_mode))
            atomic(CONFIG,config,0o600)
            new=BASE/'current.new';new.unlink(missing_ok=True);new.symlink_to(target);new.replace(BASE/'current')
            # Enable for the next boot only. Never stop the active display manager.
            subprocess.run(['/usr/bin/systemctl','enable','--force','greetd.service'],check=True,capture_output=True)
            if not ALIAS.is_symlink()or Path(os.readlink(ALIAS)).name!='greetd.service':raise ValueError('Unexpected display manager alias')
            receipt={'release':release,'backup':original_backup,'previous':str(backup),'bundle':str(target),'config_sha256':hashlib.sha256(config.encode()).hexdigest(),'alias':os.readlink(ALIAS)}
            atomic(installed,json.dumps(receipt,indent=2)+'\n',0o600)
        except BaseException:
            restore(backup)
            if original and pam_updated!=pam_original:
                for name in ['greetd-pam.original','greetd-pam.applied.sha256']:(original/name).unlink(missing_ok=True)
            shutil.rmtree(target)
            raise
    print(json.dumps({'ok':True,'installed':str(target),'backup':original_backup,'next_boot':True}))

def restore(backup):
    previous=json.loads((backup/'state.json').read_text())
    pam_backup=backup/'greetd-pam.original';pam_hash=backup/'greetd-pam.applied.sha256'
    if pam_backup.exists():
        if pam_hash.exists()and PAM.read_bytes()!=pam_backup.read_bytes()and digest(PAM)!=pam_hash.read_text():raise ValueError('PAM configuration changed outside Wallpaper Lab; restore it manually')
        atomic(PAM,pam_backup.read_bytes(),stat.S_IMODE(pam_backup.stat().st_mode))
    if previous['had_config']:atomic(CONFIG,(backup/'greetd-config.toml').read_bytes(),stat.S_IMODE((backup/'greetd-config.toml').stat().st_mode))
    else:CONFIG.unlink(missing_ok=True)
    current=BASE/'current';current.unlink(missing_ok=True)
    if previous['current']:current.symlink_to(previous['current'])
    if previous.get('had_installed'):atomic(BASE/'installed.json',(backup/'installed.json').read_bytes(),0o600)
    else:(BASE/'installed.json').unlink(missing_ok=True)
    alias=ALIAS;alias.unlink(missing_ok=True)
    if previous['display_manager']:alias.symlink_to(previous['display_manager'])
    subprocess.run(['/usr/bin/systemctl','daemon-reload'],check=True)

def rollback():
    if os.geteuid()!=0:raise PermissionError('Rollback requires administrator authentication')
    with(BASE/'publication.lock').open('w')as lock:
        fcntl.flock(lock,fcntl.LOCK_EX)
        path=active_installation()
        if not path:raise ValueError('No installed Wallpaper Lab login')
        restore(path)
    print(json.dumps({'ok':True,'restored':str(path)}))

def main():
    os.umask(0o077)
    parser=argparse.ArgumentParser(description=__doc__)
    actions=parser.add_subparsers(dest='action',required=True)
    for action in ['check','admin-manifest','rollback']:actions.add_parser(action)
    actions.add_parser('prepare').add_argument('path',type=Path)
    install_args=actions.add_parser('install')
    install_args.add_argument('path',type=Path);install_args.add_argument('sha256')
    args=parser.parse_args()
    if args.action in ('install','rollback'):
        if not sys.flags.isolated or Path(__file__)!=admin_file('login_deploy.py'):raise PermissionError('Use the trusted login administrator helper')
        if args.action=='rollback':rollback()
        else:install(args.path,args.sha256)
    elif args.action=='admin-manifest':
        print(json.dumps(runtime_hashes(Path(__file__).parent),indent=2,sort_keys=True))
    elif args.action=='check':
        check_dependencies();admin_file('login_deploy.py');admin_file('runtime.json')
        print(json.dumps({'ok':True}))
    else:prepare(args.path,verify=True)
if __name__=='__main__':
    try:main()
    except Exception as e:print(json.dumps({'ok':False,'error':str(e)}));sys.exit(1)
