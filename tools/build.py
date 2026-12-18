"""Build the small local resource index and verify cross-references. Python 3.10+."""
from pathlib import Path
import re, struct, zipfile, sys
root=Path(__file__).resolve().parents[1]
mod=root/'Mods/OmegaKit'
src=mod/'Scripts/Game'
ids={'':0,'Scripts':0x5BE22D4A02273A1F,'Scripts/Game':0xB92491157EA3E4AD,
     'Configs':0xD4880364FF9B45A2,'Configs/System':0x0B6E41B384604038,
     'Configs/System/chimeraInputCommon.conf':0x795184CF9AD764DB}
names=['']+sorted((p.relative_to(mod).as_posix() for p in mod.rglob('*') if p.is_dir() or p.suffix in ('.conf','.c')),key=str.lower)
binary=bytearray(struct.pack('<II',0,len(names)))
for n in names:
    path=(n+'\0').encode()
    mode=5 if (mod/n).is_dir() else 4 if n.endswith('.c') else 6
    binary+=struct.pack('<I',len(path))+path+struct.pack('<IHQ',mode,0,0 if mode==4 else ids[n])
    if mode==6:
        meta=(mod/(n+'.meta')).read_bytes()
        assert ('{%016X}'%ids[n]).encode() in meta
        binary+=struct.pack('<II',1797552000,len(meta))
size=len(binary)+24
rdb=b'FORM'+struct.pack('>I',size-8)+b'RDBC'+struct.pack('<IQ',7,size)+binary
if '--check' in sys.argv:
    assert (mod/'resourceDatabase.rdb').read_bytes()==rdb, 'Rebuild resourceDatabase.rdb'
else:
    (mod/'resourceDatabase.rdb').write_bytes(rdb)
allcode='\n'.join(p.read_text(encoding='utf-8') for p in sorted(src.glob('*.c')))
assert not any(t in allcode for t in ('OKTest','RequestClose(', 'SetActionValue(', 'Rpc(', 'RplRpc('))
assert 'Replication.IsRunning()' in allcode and 'RplMode.None' in allcode
items=re.findall(r'stock.Add\("[^"]+", "(\{[A-F0-9]{16}\}[^"]+\.et)"',allcode)
assert len(items)==len(set(items)) and len(items)>2000
labels=re.findall(r'stock.Add\("([^"]+)",',allcode)
assert len(labels)==len(items)==len(set(labels)), 'Expected unique names and valid resource IDs'
pins=re.search(r'array<string> pinned = \{(.+?)\};',allcode)
assert pins and set(re.findall('"([^"]+)"',pins[1]))<=set(labels)
assert len(set(n[:18] for n in items))==len(items), 'Duplicate prefab GUID'
art=re.findall(r'"(\{[A-F0-9]{16}\}[^"]+\.edds)"',allcode)
world=(src/'OK_WorldCatalog.c').read_text(encoding='utf-8')
assert world.count('stock.Add(')==len(art), 'World entry missing a thumbnail'
assert all(n.startswith('{') and 'EditorPreviews/' in n for n in art)
assert allcode.count('stock.Add("')==len(items)
if '--validate-game' in sys.argv:
    # Verify the installation supplies every referenced stock prefab and preview.
    # The index has length-prefixed paths and a little-endian 64-bit resource ID.
    game=Path(sys.argv[sys.argv.index('--validate-game')+1])
    db=(game/'addons/data/resourceDatabase.rdb').read_bytes()
    expected=set(items+art)
    for match in re.finditer(rb'(?:Prefabs(?:Editable)?|UI/Textures/EditorPreviews)/[\x20-\x7e]+?\.(?:et|edds)\x00',db):
        if struct.unpack_from('<I',db,match.start()-4)[0]!=len(match[0]): continue
        guid=struct.unpack_from('<Q',db,match.end()+6)[0]
        expected.discard('{%016X}'%guid+match[0][:-1].decode())
    if expected: raise SystemExit('Missing or changed resources\n'+'\n'.join(sorted(expected)))
    print(f'Game index matches {len(items)} prefab references and {len(art)} preview references.')
conf=(mod/'Configs/System/chimeraInputCommon.conf').read_text()
bindings=set(re.findall(r'Action (OK_\w+) \{',conf))
mouse_actions=set(re.findall(r'GetActionTriggered\("(OK_Mouse\d+)"\)',allcode))
assert mouse_actions=={'OK_Mouse4','OK_Mouse5'}
for number in (4,5):
    block=conf.split(f'ActionContext OK_Side{number}Context {{',1)[1].split('ActionContext ',1)[0]
    assert f'Action OK_Mouse{number} {{' in block and f'Input "mouse:button{number-1}"' in block
    assert f'ActivateContext("OK_Side{number}Context")' in allcode
assert bindings==mouse_actions | set(re.findall(r'bindings.Insert\(KeyCode\.\w+, "(OK_\w+)"',allcode))
print(f'{len(items)} unique entries, {len(bindings)} bindings, {len(rdb)} bytes in index.')
if '--zip' in sys.argv:
    dest=Path(sys.argv[sys.argv.index('--zip')+1])
    with zipfile.ZipFile(dest,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as archive:
        for f in [root/'Play Omega Kit.cmd',root/'Read me.txt',*sorted(mod.rglob('*'))]:
            if f.is_file() and f.suffix in {'.cmd','.txt','.gproj','.meta','.conf','.c','.rdb'}: archive.write(f,'Omega Kit 2/'+f.relative_to(root).as_posix())
    with zipfile.ZipFile(dest) as archive: assert archive.testzip() is None
