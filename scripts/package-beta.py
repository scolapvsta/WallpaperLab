#!/usr/bin/env python3
"""Build an allowlisted Arch beta installer from build outputs, never personal runtime data."""
import argparse, hashlib, json, os, pathlib, shutil, subprocess, tempfile, zipfile
from release_version import release_version
from release_inputs import check_installed_assets, verify_inputs
from runtime_payload import ROOT, cache_path, stage_runtime

def run(*args): subprocess.run([str(a) for a in args], check=True)
def digest(path): return hashlib.file_digest(path.open('rb'), 'sha256').hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',type=pathlib.Path,default=ROOT/'local/releases');p.add_argument('--app-build',type=pathlib.Path,default=ROOT/'build');p.add_argument('--engine-build',type=pathlib.Path,default=ROOT/'build-engine');p.add_argument('--dependency-libs',type=pathlib.Path,help='Optional extracted Arch library directory for build-host verification only; never packaged.');a=p.parse_args()
 manifest=json.loads((ROOT/'build-manifest.json').read_text());version=release_version(manifest);tag=version;a.output.mkdir(parents=True,exist_ok=True)
 commit=verify_inputs(ROOT,manifest,runtime=True)
 for build,target in [(a.engine_build,'linux-wallpaperengine-lib'),(a.app_build,'wallpaper-lab')]:
  run('cmake','--build',build,'--target',target,'--parallel',os.environ.get('BUILD_JOBS','2'))
 with tempfile.TemporaryDirectory(prefix='wallpaper-lab-package-') as tmp:
  stage=pathlib.Path(tmp);runtime=stage/'runtime'
  stage_runtime(runtime,a.app_build,a.engine_build)
  check_installed_assets(ROOT,runtime)
  env=os.environ|{'LD_LIBRARY_PATH':':'.join([str(runtime),str(runtime/'lib')]+([str(a.dependency_libs.resolve())] if a.dependency_libs else []))}
  for flag,expected in [('--version','Wallpaper Lab '+version),('--build-commit',commit)]:
   actual=subprocess.check_output([str(runtime/'wallpaper-lab'),flag],env=env,text=True,timeout=60).strip()
   if actual!=expected:raise RuntimeError('Build identity mismatch for '+flag+': '+actual)
  shutil.copy2(ROOT/'assets/wallpaper-lab.svg',stage/'wallpaper-lab.svg')
  for name in ['arch-dependencies.json','steam-runtime.json']:shutil.copy2(ROOT/'packaging'/name,stage/name)
  shutil.copy2(ROOT/'scripts/beta-install.py',stage/'beta-install.py')
  shutil.copy2(ROOT/'docs/BETA.md',stage/'BETA.md')
  files={str(f.relative_to(stage)):digest(f) for f in sorted(stage.rglob('*')) if f.is_file()}
  release={'version':version,'release':tag,'platform':'archlinux-x86_64','source_commit':commit,'cef_distribution':cache_path(a.engine_build,'CEF_ROOT').name,'files':files,'build':manifest}
  (stage/'manifest.json').write_text(json.dumps(release,indent=2)+'\n')
  target=a.output/f'Wallpaper-Lab-{tag}-Arch-x86_64.run'
  # zipfile supports a shell preamble; no offset calculations or shell extraction.
  preamble=b'''#!/bin/sh
command -v python3 >/dev/null 2>&1 || { echo "Install Python first: sudo pacman -S python" >&2; exit 1; }
exec python3 -I -c 'import sys,zipfile; z=zipfile.ZipFile(sys.argv[1]); exec(compile(z.read("beta-install.py"), "beta-install.py", "exec"))' "$0" "$@"
'''
  if verify_inputs(ROOT,manifest,runtime=True)!=commit:raise RuntimeError('Checkout changed during packaging.')
  target.write_bytes(preamble)
  with zipfile.ZipFile(target,'a',compression=zipfile.ZIP_DEFLATED,compresslevel=6) as z:
   for file in sorted(stage.rglob('*')):
    if file.is_file():z.write(file,str(file.relative_to(stage)))
  target.chmod(0o755)
  (a.output/'SHA256SUMS').write_text(f'{digest(target)}  {target.name}\n')
  print(f'Installer: {target} ({target.stat().st_size//1024//1024} MiB)')
if __name__=='__main__':main()
