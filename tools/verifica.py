"""Controlli prima di creare una release. Eseguire dalla radice del progetto."""
import hashlib
from pathlib import Path
import re
import sys
import zipfile

tag = sys.argv[1]
if not re.fullmatch(r'v[0-9]+\.[0-9]+(?:\.[0-9]+)?', tag):
    raise SystemExit('Tag non valido')
version = tag[1:]
base = Path('release')
names = [f'Micelio-{version}-{suffix}.zip' for suffix in ('Windows','Windows-VST3','Sorgenti')]
checks = (base/'SHA256.txt').read_text().splitlines()
if len(checks) != 3 or not (base/'NOTE.md').read_text().startswith('## Micelio '+version+' '):
    raise SystemExit('Controlla versione, note e manifest')
for name in names:
    path = base/name
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    if digest+'  '+name not in checks:
        raise SystemExit('SHA-256 errato per '+name)
    with zipfile.ZipFile(path) as z:
        if z.testzip() or len(set(z.namelist())) != len(z.namelist()):
            raise SystemExit('Archivio non valido')
        if 'Sorgenti' in name:
            for file in list(Path('src').glob('*')) + [Path('build.sh'), Path('make_zips.py')]:
                if file.is_file() and z.read(file.as_posix()) != file.read_bytes():
                    raise SystemExit('Sorgente diverso dal tag '+str(file))
        else:
            if not z.read('Micelio.exe').startswith(b'MZ') or z.read('LEGGIMI.txt') != Path('LEGGIMI.txt').read_bytes():
                raise SystemExit('Controlla EXE e guida')
            plugin = 'Micelio.vst3/Contents/x86_64-win/Micelio.vst3'
            if ('VST3' in name) != (plugin in z.namelist()):
                raise SystemExit('Controlla il pacchetto VST3')
    print(name, digest)
