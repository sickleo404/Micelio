"""Validate release files from the repository root."""
import hashlib
from pathlib import Path
import re
import sys
import zipfile

tag = sys.argv[1]
if not re.fullmatch(r'v[0-9]+\.[0-9]+(?:\.[0-9]+)?', tag):
    raise SystemExit('Invalid tag')
version = tag[1:]
base = Path('release')
names = [f'Micelio-{version}-{suffix}.zip' for suffix in ('Windows','Windows-VST3','Sources')]
checks = (base/'SHA256.txt').read_text().splitlines()
if len(checks) != 3 or not (base/'NOTE.md').read_text().startswith('## Micelio '+version+' '):
    raise SystemExit('Check version, notes and manifest')
for name in names:
    path = base/name
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    if digest+'  '+name not in checks:
        raise SystemExit('Invalid SHA-256 for '+name)
    with zipfile.ZipFile(path) as z:
        if z.testzip() or len(set(z.namelist())) != len(z.namelist()):
            raise SystemExit('Invalid archive')
        if 'Sources' in name:
            if hashlib.sha256(z.read('build/lame.tgz')).hexdigest() != 'ddfe36cab873794038ae2c1210557ad34857a4b6bdc515785d1da9e175b1da1e':
                raise SystemExit('Incorrect encoder source')
            for file in list(Path('src').glob('*')) + [Path('build.sh'), Path('build-mp3.sh'), Path('make_zips.py')]:
                if file.is_file() and z.read(file.as_posix()) != file.read_bytes():
                    raise SystemExit('Source differs from tag '+str(file))
        else:
            if not z.read('libmp3lame.dll').startswith(b'MZ') or not z.read('Micelio.exe').startswith(b'MZ') or z.read('USER-GUIDE.txt') != Path('USER-GUIDE.txt').read_bytes():
                raise SystemExit('Check executable and guide')
            plugin = 'Micelio.vst3/Contents/x86_64-win/Micelio.vst3'
            if ('VST3' in name) != (plugin in z.namelist()):
                raise SystemExit('Check the package for VST3')
    print(name, digest)
