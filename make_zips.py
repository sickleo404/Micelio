from pathlib import Path
import zipfile, shutil, hashlib
dist=Path('dist')
out=Path('download')
out.mkdir(exist_ok=True)
def pack(name,base,paths,target=None):
    f=out/f'Micelio-4.2.0-{name}.zip'
    files=[p for p in paths if p.is_file()]
    with zipfile.ZipFile(f,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=9,allowZip64=False) as archive:
        for path in sorted(files):
            z=zipfile.ZipInfo.from_file(path,path.relative_to(base).as_posix())
            z.create_system=0
            z.external_attr=0x20
            archive.writestr(z,path.read_bytes(),compress_type=zipfile.ZIP_DEFLATED,compresslevel=9)
    with zipfile.ZipFile(f,'r') as archive:
        assert archive.testzip() is None
        for path in files:
            assert archive.read(path.relative_to(base).as_posix())==path.read_bytes()
        if target: archive.extractall(target)
    for folder in (Path('.'),Path('shared/downloads')):
        folder.mkdir(exist_ok=True,parents=True)
        shutil.copyfile(f,folder/f.name)
    print(f,f.stat().st_size,len(files),hashlib.sha256(f.read_bytes()).hexdigest())
app=list(dist.rglob('*'))
pack('Windows',dist,[p for p in app if 'Micelio.vst3' not in p.parts],'build/app40')
pack('Windows-VST3',dist,app,'build/bundle40')
source=[Path(p) for p in ['build-mp3.sh','build/lame.tgz','BUILD.md','build.sh','USER-GUIDE.txt','make_zips.py']]+list(Path('pluginterfaces').rglob('*'))+list(Path('src').rglob('*'))+[p for p in app if p.suffix not in ['.exe','.vst3','.dll']]
pack('Sources',Path('.'),source,'build/sources40')
(out/'SHA256-4.2.0.txt').write_text(''.join(hashlib.sha256(f.read_bytes()).hexdigest()+'  '+f.name+'\n' for f in sorted(out.glob('Micelio-4.2.0-*.zip'))))
shutil.copyfile(dist/'USER-GUIDE.txt',out/'Guide-4.2.0.txt')
