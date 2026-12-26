"""Regressions for the packaged browser dependency and its default security policy."""
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1] / 'vendor/engine'
browser = root / 'src/WallpaperEngine/WebBrowser/CEF'
flags = (browser / 'BrowserApp.cpp').read_text()
for flag in ('disable-web-security', 'allow-file-access-from-files', 'disable-site-isolation-trials',
             'remote-allow-origins', 'IsolateOrigins', 'site-per-process', 'no-sandbox'):
    assert flag not in flags, flag
assert re.search(r'SHA256=[a-f0-9]{64}', (root / 'CMakeModules/DownloadCEF.cmake').read_text())
print('CEF isolation defaults and pinned Linux dependency passed')
