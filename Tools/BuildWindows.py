"""Prepare a fresh Shipping project, cook it and check the archived build.

Run with Python 3.10+ on a Windows build host with Unreal 5.8 and MSVC.
Every invocation uses a new folder. Existing saves and assets are never edited.
"""
from pathlib import Path
import argparse, os, shutil, struct, subprocess, tempfile, zlib

def png_chunk(key, data):
    return struct.pack('>I',len(data))+key+data+struct.pack('>I',zlib.crc32(key+data))

def export_map(source, dest):
    dim=4096 if source.stem.startswith(('Dune','Mesa')) else 2048
    raw=zlib.decompress(source.read_bytes())
    if len(raw)!=dim*dim*4: raise ValueError('Invalid map '+str(source))
    # Unreal texture source is BGRA8. Preserve all channels, including opacity.
    rgba=bytearray(raw)
    rgba[::4],rgba[2::4]=raw[2::4],raw[::4]
    stride=dim*4
    payload=b''.join(b'\x00'+rgba[i:i+stride] for i in range(0,len(raw),stride))
    header=struct.pack('>IIBBBBB',dim,dim,8,6,0,0,0)
    dest.write_bytes(b'\x89PNG\r\n\x1a\n'+png_chunk(b'IHDR',header)+png_chunk(b'IDAT',zlib.compress(payload,1))+png_chunk(b'IEND',b''))

MAPS=('Dune','DuneN','Mesa','MesaN','Alloy','AlloyN','Enamel','EnamelN','Plume')
SURFACES=['T_'+name for name in MAPS]+['M_DW'+str(i) for i in range(10)]

def require_asset(path):
    with path.open('rb') as f:
        if path.stat().st_size<256 or f.read(42).startswith(b'version https://git-lfs.github.com/spec/'):
            raise RuntimeError(f'Missing asset data for {path}. Run git lfs pull.')
    return path

def prepare(folder, regenerate=False):
    source=Path(__file__).resolve().parents[1]
    project=folder/'Dustwake'
    for part in ('Config','Content/Circuit','Tools/Maps','Docs','Content/Surfaces'):
        (project/part).mkdir(parents=True)
    shutil.copytree(source/'Source',project/'Source')
    for part in ('Dustwake.uproject','Tools/Materials.py','Config/DefaultGame.ini','Config/DefaultGameUserSettings.ini','CREDITS.md','Docs/Playing.md'):
        shutil.copy2(source/part,project/part)
    ini=Path('Config/DefaultEngine.ini')
    if 'SecurityToken=' in (source/ini).read_text():
        raise RuntimeError('Remove local file-server credentials from Config/DefaultEngine.ini before building.')
    shutil.copy2(source/ini,project/ini)
    for name in ['Caldera.bin','Ignition.wav','Afterburn.wav']+[f'Tour{i:02d}.dwpreview' for i in range(10)]:
        shutil.copy2(require_asset(source/'Content/Circuit'/name),project/'Content/Circuit')
    if regenerate:
        for name in MAPS:
            export_map(require_asset(source/'Content/Circuit'/(name+'.dwmap')),project/'Tools/Maps'/('T_'+name+'.png'))
    else:
        for name in SURFACES:
            asset=require_asset(source/'Content/Surfaces'/(name+'.uasset'))
            shutil.copy2(asset,project/'Content/Surfaces')
    return project

def build(folder, project, engine):
    uproject=project/'Dustwake.uproject'
    batch=engine/'Build/BatchFiles'
    def run(*args):
        subprocess.run(list(map(str,args)),cwd=project,check=True)
    run(batch/'Build.bat','DustwakeEditor','Win64','Development','-Project='+str(uproject),'-WaitMutex','-NoHotReloadFromIDE')
    if (project/'Tools/Maps/T_Plume.png').is_file():
        run(engine/'Binaries/Win64/UnrealEditor-Cmd.exe',uproject,'-run=pythonscript','-script='+str(project/'Tools/Materials.py'),
            '-unattended','-nop4','-nosplash','-nullrhi','-nosound','-stdout','-abslog='+str(folder/'Import.log'))
    for name in SURFACES:
        require_asset(project/'Content/Surfaces'/(name+'.uasset'))
    run(batch/'RunUAT.bat','BuildCookRun','-project='+str(uproject),'-nop4','-utf8output','-installed','-platform=Win64',
        '-clientconfig=Shipping','-unattended','-build','-cook','-map=/Engine/Maps/Entry','-stage','-pak','-prereqs','-archive',
        '-archivedirectory='+str(folder/'Archive'))
    dist=folder/'Archive/Windows'
    exe=dist/'Dustwake.exe'
    if not exe.is_file() or not (dist/'Dustwake/Binaries/Win64/Dustwake-Win64-Shipping.exe').is_file():
        raise RuntimeError('Missing Windows executable')
    if sum(p.stat().st_size for p in (dist/'Dustwake/Content/Paks').glob('*') if p.suffix in ('.pak','.ucas'))<150_000_000:
        raise RuntimeError('No complete content container')
    shutil.copy2(project/'CREDITS.md',dist)
    shutil.copy2(project/'Docs/Playing.md',dist/'README.md')
    print('Archive ready for gameplay verification',exe)

if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--output',type=Path,required=True)
    cli.add_argument('--regenerate-surfaces',action='store_true',help='Rebuild the Unreal assets from authoring maps in the isolated copy.')
    cli.add_argument('--prepare-only',action='store_true')
    opts=cli.parse_args()
    opts.output.mkdir(exist_ok=True,parents=True)
    folder=Path(tempfile.mkdtemp(prefix='DW-',dir=opts.output.resolve()))
    print('Clean project at',folder,flush=True)
    project=prepare(folder,opts.regenerate_surfaces)
    if not opts.prepare_only:
        build(folder,project,Path(os.environ.get('DUSTWAKE_UE',r'C:\Program Files\Epic Games\UE_5.8'))/'Engine')
