#!/usr/bin/env python3
"""Check the eight separately compiled targets, without loading any ELF."""
from pathlib import Path
import tempfile,subprocess as sp,zipfile,sys,re,hashlib
assert __debug__
here=Path(__file__).resolve().parents[1]
repo=Path(sys.argv[1])
with tempfile.TemporaryDirectory() as td, zipfile.ZipFile(here/'components/outputs.zip') as archive:
    folder=Path(td)
    evidence=folder/'checked'
    evidence.mkdir()
    prefix='native-components/'
    manifest=archive.read(prefix+'OUTPUTS.sha256')
    for line in manifest.decode().splitlines():
        checksum,path=line.split('  ')
        assert re.fullmatch(r'objects/[a-zA-Z0-9._/-]+',path) and '..' not in Path(path).parts
        data=archive.read(prefix+path)
        assert hashlib.sha256(data).hexdigest()==checksum
        name=folder/path
        name.parent.mkdir(parents=True,exist_ok=True)
        name.write_bytes(data)
    sp.run([sys.executable,'-B',repo/'experiments/run002/integration/verify.py',folder,evidence],check=True)
    assert (evidence/'OUTPUTS.sha256').read_bytes()==manifest
    app,=(folder/'objects').rglob('app_server')
    def dis(*cmd):
        return sp.check_output([*cmd,app],text=True)
    instructions=dis('objdump','-dwC','--no-show-raw-insn')
    symbols=dis('nm','-C','--defined-only')
    relocations=dis('readelf','-rWC')
    def edge(caller,target):
        blocks=re.findall(r'^[0-9a-f]+ <([^\n]+)>:\n((?:[^\n]+\n)+)',instructions,re.M)
        body,=[s for name,s in blocks if name.startswith(caller) and 'clone' not in name and '@plt' not in name]
        call,=[r for r in body.splitlines() if '\tcall' in r and '<'+target in r and '@plt>' in r]
        callee=call.split('<',1)[1].split('@plt>')[0]
        address,=[r.split()[0] for r in symbols.splitlines() if r.endswith(' T '+callee)]
        assert any('R_X86_64_JUMP_SLOT' in r and address+' '+callee+' +' in r for r in relocations.splitlines())
        print('LOCAL PLT',caller,call.split(':')[0].strip(),'=>',address,callee)
    for name in ('DrawingEngine::GetSingleClippedFillRect(', 'n150_try_offscreen_solid_fill(', 'DrawingEngine::FillRect('):
        edge('BitmapDrawingEngine::FillRect(',name)
    edge('n150_try_offscreen_solid_fill(', 'n150_render::TiledRenderer::fill(')
    print('APP_SERVER_RENDER_LINKS=PASS STATIC_ONLY')
