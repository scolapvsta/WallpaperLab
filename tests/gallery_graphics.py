"""Opt-in native gallery regression. Only uses synthetic, isolated catalogs."""
import argparse
import json
import os
import re
from pathlib import Path
import subprocess
import tempfile
import time

from PIL import Image, ImageStat


def exercise(app, output, total, language, design, palette, density, view=0, font=None):
    case = output / f"{total}-{language}-{palette}-{view}"
    case.mkdir()
    library = case / "library"
    library.mkdir()
    config = case / "config/wallpaper-lab"
    config.mkdir(parents=True)
    (config / "settings.json").write_text(json.dumps({
        "general_font_enabled": font is not None, "font_family": font or "",
        "theme_scoped_v3": True, "language": language, "ui_design": design,
        "ui_theme": palette, "default_palette": palette if not design else 14,
        "library_view": view, "layout_density": density, "reduce_motion": True, "page_size": 100,
        "caelestia_enabled": False, "simple_ui": total == 1,
    }))
    titles = ["A", "Alba sulle Dolomiti · Val di Funes — edizione panoramica 5120 × 1440",
              "京都の雨と灯り", "غروب الشمس فوق البحر", "Światła nad Wisłą"]
    for index in range(total):
        project = library / str(index + 1000)
        project.mkdir()
        (project / "index.html").write_text("<body></body>")
        (project / "project.json").write_text(json.dumps({
            "title": titles[index] if index < len(titles) else f"Winter panorama {index}",
            "type": "web", "file": "index.html", "preview": "preview.png",
        }))
        if index < len(titles) and index != 2:
            size = (96, 180) if index % 2 else (384, 90)
            Image.new("RGB", size, (50 + index * 35, 92, 130)).save(project / "preview.png")
    env = os.environ | {f"XDG_{key}_HOME": str(case / key.lower())
                        for key in ("CONFIG", "STATE", "CACHE", "DATA")}
    env.update(WALLPAPER_LAB_LIBRARY=str(library), WALLPAPER_LAB_UI_HIDDEN="1",
               WALLPAPER_LAB_UI_READ_ONLY="1", WALLPAPER_LAB_UI_STATE=str(case / "ui"),
               WALLPAPER_LAB_UI_CAPTURE=str(case))
    with (case / "selector.log").open("w") as log:
        proc = subprocess.Popen([app], env=env, stdout=log, stderr=log)
        try:
            deadline = time.monotonic() + 30
            while not list(case.glob("locale-*.png")):
                assert proc.poll() is None and time.monotonic() < deadline, case
                time.sleep(.1)
            time.sleep(.25)
            state = json.loads((case / "ui").read_text())
            geometry = json.loads((case / "ui.geometry").read_text())
            style = json.loads((case / "ui.style").read_text())
            assert (style["design"], style["theme"]) == (design, palette), style
            if font is not None:
                assert geometry["effective_font"] == (font or 'Sans'), (font, geometry["effective_font"])
            assert geometry["library_total"] == total and state["results"] == min(total, 100)
            with Image.open(next(case.glob("locale-*.png"))) as shot:
                assert max(ImageStat.Stat(shot).stddev) > 5
                assert geometry["library_view"] == view
                if view and total:
                    assert 0 <= state['selection'] < total and not state['detail']
                    ax, ay = geometry['library_apply']
                    assert 0 < ax < shot.width and 0 < ay < shot.height
                    x,y,w,h = geometry['library_hero']
                    if view == 1:
                        assert w == 0 and h == 0
                    else:
                        assert w > 300 and h > 90 and x+w <= shot.width and y+h < ay
                    card = geometry['library_cards'][state['selection']]
                    assert card[2] > 120 and card[3] > 40 and card[1]+card[3] < ay
                    if view == 2:
                        assert card[1] > y+h
                    if view == 3:
                        assert card[0]+card[2] < x
                first_row = [] if view else geometry["library_cards"][:min(total, geometry["columns"])]
                right = 0
                for x, y, w, h in first_row:
                    assert right < x and x + w <= shot.width and y + h < shot.height
                    assert abs(h - .64 * w) < 1 and w >= 210
                    right = x + w
            assert not (case / "state/wallpaper-lab/running.json").exists()
        finally:
            if proc.poll() is None:
                proc.terminate()
            proc.wait(timeout=10)
    print("PASS", case.name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--app", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--matrix",action="store_true",help="Rotate all palettes, locales and installed menu fonts")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    folder = Path(tempfile.mkdtemp(dir=args.output.resolve(), prefix="gallery-"))
    if args.matrix:
        env = os.environ | {f'XDG_{key}_HOME': str(folder / key) for key in ('CONFIG','STATE','CACHE','DATA')}
        env.update(HOME=str(folder), WALLPAPER_LAB_LIBRARY=str(folder/'empty'))
        (folder/'empty').mkdir()
        fonts = json.loads(subprocess.check_output([args.app.resolve(),'--ui-preferences'],env=env))['fonts']
        source = Path(__file__).resolve().parents[1]/'src'
        locales = json.loads('['+(source/'i18n.cpp').read_text().split('codes[]={')[1].split('}')[0]+']')
        palettes = [int(x) for x in re.findall(r'^ \{"[^"]+",.*?,(\d)\},?$',(source/'theme_catalog.h').read_text(),re.M)]
        assert len(palettes)==38 and len(locales)==22 and fonts[0]=='Default'
        for n in range(max(len(palettes),len(fonts),len(locales))):
            palette=n%len(palettes)
            exercise(args.app.resolve(),folder,8,locales[n%len(locales)],palettes[palette],palette,
                     n%3,n%4,'' if not n%len(fonts) else fonts[n%len(fonts)])
        print(f'{len(palettes)} palettes, {len(locales)} locales, {len(fonts)} menu fonts')
    for params in [(0, "it", 0, 14, 0), (1, "en", 0, 28, 1), (5, "de", 1, 0, 2),
                   (8, "ar", 2, 3, 0), (8, "ja", 3, 17, 1), (1000, "it", 0, 14, 2),
                   (8, "it", 0, 14, 0, 1), (8, "it", 0, 14, 0, 2), (8, "it", 0, 14, 0, 3),
                   (0, "ar", 1, 0, 2, 1), (1, "ko", 2, 3, 0, 2), (1000, "ur", 3, 17, 1, 3)]:
        exercise(args.app.resolve(), folder, *params)
