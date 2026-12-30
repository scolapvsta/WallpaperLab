#!/usr/bin/env python3
"""Chromatic Material You palettes, optional component preparation, no desktop changes."""
import argparse,importlib.util,json,os,pathlib,re,subprocess,sys
if any(importlib.util.find_spec(m) is None for m in ('PIL', 'materialyoucolor')):
    print('Palette checks require Pillow and materialyoucolor')
    sys.exit(77)
from PIL import Image

# Caelestia 2.7 rejects the entire scheme if any SchemeColours field is missing.
required = set("""
primaryPaletteKeyColour secondaryPaletteKeyColour tertiaryPaletteKeyColour
neutralPaletteKeyColour neutralVariantPaletteKeyColour errorPaletteKeyColour
background onBackground surface surfaceDim surfaceBright surfaceContainerLowest
surfaceContainerLow surfaceContainer surfaceContainerHigh surfaceContainerHighest
onSurface onSurfaceVariant outline outlineVariant inverseSurface inverseOnSurface
primary onPrimary primaryContainer onPrimaryContainer primaryFixed primaryFixedDim
onPrimaryFixed onPrimaryFixedVariant inversePrimary secondary onSecondary
secondaryContainer onSecondaryContainer secondaryFixed secondaryFixedDim onSecondaryFixed
onSecondaryFixedVariant tertiary onTertiary tertiaryContainer onTertiaryContainer
tertiaryFixed tertiaryFixedDim onTertiaryFixed onTertiaryFixedVariant error onError
errorContainer onErrorContainer success onSuccess successContainer onSuccessContainer
rosewater flamingo pink mauve red maroon peach yellow green teal sky sapphire blue
lavender klink klinkSelection kvisited kvisitedSelection knegative knegativeSelection
kneutral kneutralSelection kpositive kpositiveSelection
""".split()) | {f'term{i}' for i in range(16)}

def check_scheme(palette, variant):
    colours = palette['colours']
    assert not required - colours.keys(), sorted(required - colours.keys())
    assert all(re.fullmatch('[0-9a-fA-F]{6}', value) for value in colours.values())
    assert palette['name'] == 'dynamic'
    assert palette['flavour'] == ('default' if importlib.util.find_spec('caelestia') else variant)
    assert colours['primaryPaletteKeyColour'] == colours['primaryPaletteKeyColor']
    assert colours['success'] != colours['onSuccess']

p=argparse.ArgumentParser();p.add_argument('--helper',type=pathlib.Path,required=True);p.add_argument('--output',type=pathlib.Path,required=True);a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);env=os.environ|{'XDG_DATA_HOME':str(out/'data'),'XDG_STATE_HOME':str(out/'state'),'XDG_CACHE_HOME':str(out/'cache')};results={}
missing = subprocess.run([sys.executable, '-S', str(a.helper.resolve()), '--prepare'],
                         env=env | {'XDG_DATA_HOME':str(out/'missing')}, capture_output=True, text=True, timeout=5)
assert missing.returncode != 0 and 'materialyoucolor' in missing.stderr and 'Pillow' in missing.stderr
assert not (out/'missing/wallpaper-studio/integrations/caelestia').exists()
results['missing_dependencies_leave_no_environment'] = True
for name,color in [('red','#df3455'),('blue','#246dc0')]:Image.new('RGB',(512,288),color).save(out/(name+'.png'))
ready=json.loads(subprocess.check_output([sys.executable,str(a.helper.resolve()),'--prepare'],env=env,text=True));assert pathlib.Path(ready['python']).exists();assert(out/'data/wallpaper-studio/integrations/caelestia/presets.json').is_file()
for mode in ['dark','light']:
 for variant in ['vibrant','tonalspot','expressive','fidelity']:
  palettes=[]
  for name in ['red','blue']:
   palette=json.loads(subprocess.check_output([sys.executable,str(a.helper.resolve()),'--variant',variant,'--mode',mode,str(out/(name+'.png'))],env=env,text=True));assert palette['mode']==mode and palette['variant']==variant;assert len(palette['colours'])>40;surface=palette['colours']['surface'];rgb=[int(surface[n:n+2],16)for n in [0,2,4]];assert max(rgb)-min(rgb)>15;palettes.append(palette)
   check_scheme(palette, variant)
  assert palettes[0]['colours']['primary']!=palettes[1]['colours']['primary'];assert palettes[0]['colours']['surface']!=palettes[1]['colours']['surface'];results[mode+'/'+variant]=True
assert not (out/'state/caelestia').exists();results['prepare_installs_optional_presets_only']=True;(out/'results.json').write_text(json.dumps(results,indent=2));print(json.dumps(results,indent=2))
