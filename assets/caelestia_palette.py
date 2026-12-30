#!/usr/bin/env python3
"""Optional Material You palette generator. No shell, dotfiles or services installed."""
import argparse, collections, importlib.util, json, os, pathlib, sys


def imports():
    from PIL import Image
    from materialyoucolor.hct import Hct
    from materialyoucolor.score.score import Score
    from materialyoucolor.dynamiccolor.material_dynamic_colors import MaterialDynamicColors
    return Image, Hct, Score, MaterialDynamicColors


def prepare():
    try:
        imports()
    except ImportError:
        raise SystemExit('Install Pillow and materialyoucolor in the selected Python environment before preparing Caelestia.')
    base = pathlib.Path(os.environ.get('XDG_DATA_HOME', pathlib.Path.home() / '.local/share')) / 'wallpaper-studio/integrations/caelestia'
    base.mkdir(parents=True, exist_ok=True)
    presets = {'vibrant': 'Vivace', 'tonalspot': 'Toni morbidi', 'expressive': 'Espressiva', 'fidelity': 'Fedele al wallpaper'}
    (base / 'presets.json').write_text(json.dumps(presets))
    return sys.executable


def complete_shell_colours(colours, dark, Hct):
    # Caelestia 2.7 validates every role before accepting the bar colours.
    # Keep Material's original keys for older readers.
    for role in ('primary', 'secondary', 'tertiary', 'neutral', 'neutralVariant', 'error'):
        colours[role + 'PaletteKeyColour'] = colours[role + 'PaletteKeyColor']

    def accent(hue, tone, chroma=45):
        return f'{Hct.from_hct(hue, chroma, tone).to_int() & 0xffffff:06x}'

    # Keep semantic hues recognizable against both light and dark surfaces.
    hues = {'rosewater': 35, 'flamingo': 10, 'pink': 350, 'mauve': 310,
            'red': 25, 'maroon': 15, 'peach': 55, 'yellow': 95, 'green': 145,
            'teal': 180, 'sky': 210, 'sapphire': 235, 'blue': 265, 'lavender': 290}
    for name, hue in hues.items():
        colours[name] = accent(hue, 80 if dark else 40)
    for name, tone in zip(('success', 'onSuccess', 'successContainer', 'onSuccessContainer'),
                          (80, 20, 30, 90) if dark else (40, 100, 90, 10)):
        colours[name] = accent(hues['green'], tone, 30)

    for i, name in enumerate(('red', 'green', 'yellow', 'blue', 'mauve', 'teal'), 1):
        colours[f'term{i}'] = colours[name]
        colours[f'term{i+8}'] = accent(hues[name], 90 if dark else 30)
    colours.update(term0=colours['surface'], term7=colours['onSurfaceVariant'],
                   term8=colours['outline'], term15=colours['onSurface'])
    for key, name in [('klink', 'blue'), ('kvisited', 'mauve'), ('knegative', 'red'),
                      ('kneutral', 'peach'), ('kpositive', 'green')]:
        colours[key] = colours[name]
        colours[key + 'Selection'] = accent(hues[name], 20 if dark else 95)


def palette(file, variant, mode, tint):
    Image, Hct, Score, MaterialDynamicColors = imports()
    from materialyoucolor.scheme.scheme_vibrant import SchemeVibrant
    from materialyoucolor.scheme.scheme_tonal_spot import SchemeTonalSpot
    from materialyoucolor.scheme.scheme_expressive import SchemeExpressive
    from materialyoucolor.scheme.scheme_fidelity import SchemeFidelity
    with Image.open(file) as source:
        source = source.convert('RGB')
        source.thumbnail((96, 96))
        pixels = source.get_flattened_data() if hasattr(source, 'get_flattened_data') else source.getdata()
        colors = collections.Counter((255 << 24) | (r << 16) | (g << 8) | b for r, g, b in pixels)
    seed = Score.score(colors)[0]
    hct = Hct.from_int(seed)
    # Auto mode is driven by the wallpaper, not the app's UI theme.
    if mode == 'auto':
        mean = sum((.2126*((c>>16)&255)+.7152*((c>>8)&255)+.0722*(c&255))*n for c,n in colors.items()) / sum(colors.values())
        mode = 'light' if mean > 155 else 'dark'
    generator = {'vibrant': SchemeVibrant, 'tonalspot': SchemeTonalSpot, 'expressive': SchemeExpressive, 'fidelity': SchemeFidelity}[variant]
    scheme = generator(hct, mode == 'dark', 0.0)
    dynamic = MaterialDynamicColors()
    roles = dynamic.all_colors if hasattr(dynamic, 'all_colors') else [v for v in vars(MaterialDynamicColors).values() if hasattr(v, 'get_hct')]
    colours = {role.name: f'{role.get_hct(scheme).to_int() & 0xffffff:06x}' for role in roles}
    # Caelestia uses these neutral surfaces for its bars. A restrained chromatic
    # wash makes the wallpaper hue visible while retaining light/dark contrast.
    seed_rgb = [(seed >> shift) & 255 for shift in (16, 8, 0)]
    for name in list(colours):
        if name.startswith('surface') or name == 'background':
            rgb = [int(colours[name][x:x+2], 16) for x in (0, 2, 4)]
            colours[name] = ''.join(f'{round(v*(1-tint)+s*tint):02x}' for v,s in zip(rgb,seed_rgb))
    aliases = {'base':'surface','mantle':'surfaceContainerLow','crust':'surfaceContainerLowest','text':'onSurface','subtext1':'onSurfaceVariant','subtext0':'outline','surface0':'surfaceContainer','surface1':'surfaceContainerHigh','surface2':'surfaceContainerHighest','overlay0':'outlineVariant','overlay1':'outline','overlay2':'onSurfaceVariant'}
    for name, role in aliases.items():
        if role in colours: colours[name] = colours[role]
    complete_shell_colours(colours, mode == 'dark', Hct)
    # The legacy Python CLI stores the variant separately from the flavour.
    flavour = 'default' if importlib.util.find_spec('caelestia') else variant
    return {'name':'dynamic','flavour':flavour,'mode':mode,'variant':variant,'colours':colours}


if __name__ == '__main__':
    p = argparse.ArgumentParser()
    p.add_argument('--prepare', action='store_true')
    p.add_argument('--check', action='store_true')
    p.add_argument('--variant', choices=['vibrant','tonalspot','expressive','fidelity'], default='vibrant')
    p.add_argument('--mode', choices=['auto','dark','light'], default='auto')
    p.add_argument('--tint', type=float, default=.18)
    p.add_argument('image', nargs='?')
    a = p.parse_args()
    if a.prepare: print(json.dumps({'python':prepare()}))
    elif a.check: imports();print('ready')
    elif a.image: print(json.dumps(palette(a.image,a.variant,a.mode,max(0,min(.3,a.tint)))))
    else: p.error('image is required')
