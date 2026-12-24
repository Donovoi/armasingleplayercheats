"""Build the small local resource index and verify cross-references. Python 3.10+."""
from pathlib import Path
import re, struct, zipfile, sys, shutil, subprocess
root=Path(__file__).resolve().parents[1]
mod=root/'Mods/OmegaKit'
src=mod/'Scripts/Game'
ids={'':0,'Scripts':0x5BE22D4A02273A1F,'Scripts/Game':0xB92491157EA3E4AD,
     'Particles':0x1A3471E086F90BC1,'Particles/OK_Dawn.ptc':0x19DBAB9CD5444F83,
     'Prefabs':0xC502C0D612FB13CE,
     'Prefabs/Weapons':0x2C3B9D928B8D2D19,
     'Prefabs/Weapons/Core':0xD29A185912D9EBF4,
     'Prefabs/Weapons/Rifles':0x2846E4F6F77233F4,
     'Prefabs/Weapons/Rifles/M14':0x11F8C85B79209B82,
     'Prefabs/Weapons/Core/Handgun_Base.et':0xEE7028E9DF49763A,
     'Prefabs/Weapons/Core/MachineGun_Base.et':0xF54F6C453A8CB478,
     'Prefabs/Weapons/Core/Launcher_Base.et':0x9064206CBDE9CD95,
     'Prefabs/Weapons/Rifles/M14/Rifle_M21_base.et':0x3FB5275A6505B323,
     'Configs':0xD4880364FF9B45A2,'Configs/System':0x0B6E41B384604038,
     'Configs/System/chimeraInputCommon.conf':0x795184CF9AD764DB}
sight=root/'Mods/OmegaSight'
optic_path='Prefabs/Weapons/Launchers/FGM148_Javelin/Optic_Javelin/Optic_Javelin_base.et'
sight_ids={'':0,'Scripts':ids['Scripts'],'Scripts/Game':ids['Scripts/Game'],'Prefabs':ids['Prefabs'],'Prefabs/Weapons':ids['Prefabs/Weapons'],
    'Prefabs/Weapons/Launchers':0x711526B816BB401A,
    'Prefabs/Weapons/Launchers/FGM148_Javelin':0x711526B816BB402B,
    'Prefabs/Weapons/Launchers/FGM148_Javelin/Optic_Javelin':0x711526B816BB402C,
    'Prefabs/Weapons/Ammo':0x711526B816BB4030,
    'Prefabs/Weapons/Ammo/WCS':0x711526B816BB4031,
    'Prefabs/Weapons/Launchers/FGM148_Javelin/Launcher_FGM148_Javelin.et':0x246737687711A367,
    'Prefabs/Weapons/Ammo/WCS/Ammo_Missile_FGM148.et':0x550AEC277DBCCB33,
    optic_path:0x09D1A9DFB1455DEA}

def build_index(mod, ids):
    names=['']+sorted((p.relative_to(mod).as_posix() for p in mod.rglob('*') if p.is_dir() and p.name!='.Data' or p.suffix in ('.conf','.c','.et','.ptc','.terr','.ent','.layer') or p.name=='AtlasChart.edds'),key=str.lower)
    binary=bytearray(struct.pack('<II',0,len(names)))
    for n in names:
        path=(n+'\0').encode()
        mode=5 if (mod/n).is_dir() else 4 if n.endswith(('.c','.layer')) else 6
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
    return rdb

rdb=build_index(mod,ids)
build_index(sight,sight_ids)
campaign=root/'Mods/OmegaCampaign'
campaign_ids={'':0,'Scripts':ids['Scripts'],'Scripts/Game':ids['Scripts/Game'],'Prefabs':ids['Prefabs'],
              'Prefabs/Characters':0x711526B816BB4032,'Prefabs/Characters/Core':0x711526B816BB4033,
              'Prefabs/Characters/Core/Character_Base.et':0x37578B1666981FCE}
campaign_ids.update({'Prefabs/Weapons':ids['Prefabs/Weapons'],
                     'Prefabs/Weapons/Launchers':sight_ids['Prefabs/Weapons/Launchers'],
                     'Prefabs/Weapons/Launchers/RPG7':0x711526B816BB4034,
                     'Prefabs/Weapons/Launchers/RPG7/Launcher_RPG7_pgo7_rhs.et':0xD6BC90F8AE0AB8EF,
                     'Prefabs/Weapons/Launchers/RPG7/Launcher_RPG7_1pn93.et':0x958E88913CBDD0BF})
build_index(campaign,campaign_ids)
barrett=root/'Mods/OmegaBarrett'
barrett_ids={k:ids[k] for k in ('','Prefabs','Prefabs/Weapons','Prefabs/Weapons/Rifles','Prefabs/Weapons/Rifles/M14')}
barrett_ids['Prefabs/Weapons/Rifles/M14/Rifle_BaconBarrettM82.et']=0xC323203FE8ABF5CC
build_index(barrett,barrett_ids)
flight=root/'Mods/OmegaFlight'
flight_ids={k:ids[k] for k in ('','Scripts','Scripts/Game','Prefabs')}
flight_ids.update({'Prefabs/F35':0x33E1B865D947DF85,
                   'Prefabs/F35/F35 Lighting ll.et':0x56B604EE4DC3274D})
flight_ids.update({'Missions':0x34CC4294D4DEBEAD,
                   'Missions/OmegaSkywatch.conf':0x72EF9596CA7BD820})
build_index(flight,flight_ids)
aircrew=root/'Mods/OmegaAirCrew'
build_index(aircrew,{k:ids[k] for k in ('','Scripts','Scripts/Game')})
rescue=root/'Mods/OmegaRescue'
build_index(rescue,{k:ids[k] for k in ('','Scripts','Scripts/Game')})
atlas=root/'Mods/OmegaAtlas'
atlas_ids={'':0,'Missions':flight_ids['Missions'],'Worlds':0x72EF9596CA7BD823,
           'Worlds/Atlas':0x72EF9596CA7BD827,'Missions/OmegaEarth.conf':0x72EF9596CA7BD822,
           'Worlds/OmegaEarth.ent':0x72EF9596CA7BD824,'Worlds/Atlas/Atlas.terr':0x72EF9596CA7BD825,
           'Worlds/AtlasChart.edds':0x72EF9596CA7BD826}
build_index(atlas,atlas_ids)

# The terrain streamer opens .Data directly, outside the resource index.
# Verify the shared vertices along every tile boundary and at the date line.
def check_atlas():
    folder=atlas/'Worlds/Atlas'
    header=(folder/'Atlas.terr').read_bytes()
    assert struct.unpack_from('<4I3f',header,header.index(b'HEAD')+8)==(2049,1025,33,4,32,.0625,-512)
    tiles=folder/'.Data'
    assert len(list(tiles.glob('*.ttile')))==128 and len(list(tiles.glob('*.edds')))==256
    north=[None]*16
    for i in range(128):
        stem=tiles/f'Atlas_{i}'
        tile=stem.with_suffix('.ttile').read_bytes()
        start=tile.index(b'HGHT')+8
        assert struct.unpack_from('>I',tile,start-4)[0]==129*129*2
        rows=[tile[j:j+258] for j in range(start,start+129*258,258)]
        x=i%16
        if i>=16: assert rows[0]==north[x], stem
        north[x]=rows[-1]
        west=[row[:2] for row in rows]
        if x==0: first=west
        else: assert west==east, stem
        east=[row[-2:] for row in rows]
        if x==15: assert east==first, stem
        for name in ('_normal.edds','_supertexture.edds'):
            data=Path(str(stem)+name).read_bytes()
            assert data.startswith(b'DDS ') and struct.unpack_from('<2I',data,12)==(256,256), stem
    chart=(atlas/'Worlds/AtlasChart.edds').read_bytes()
    assert struct.unpack_from('<2I',chart,12)==(1024,2048)
check_atlas()
allcode='\n'.join(p.read_text(encoding='utf-8') for p in sorted((root/'Mods').glob('*/Scripts/Game/*.c')))
assert not any(t in allcode for t in ('OKTest','RequestClose(', 'SetActionValue(', 'Rpc(', 'RplRpc('))
assert 'Replication.IsRunning()' in allcode and 'RplMode.None' in allcode
optional=(src/'OK_PackCatalog.c').read_text(encoding='utf-8')
stockcode=allcode.replace(optional,'')
items=re.findall(r'stock.Add\("[^"]+", "(\{[A-F0-9]{16}\}[^"]+\.et)"',stockcode)
assert len(items)==len(set(items)) and len(items)>2000
labels=re.findall(r'stock.Add\("([^"]+)",',stockcode)
assert len(labels)==len(items)==len(set(labels)), 'Expected unique names and valid resource IDs'
pins=re.search(r'array<string> pinned = \{(.+?)\};',allcode)
# Ambient spawns resolve their stock resources by catalog label.
ambient=(src/'OK_StreetLife.c').read_text(encoding='utf8')
for pool in ('persons','models'):
    entries=re.search(r'array<string> '+pool+r'=\{([^}]+)\}',ambient)
    assert entries and set(re.findall(r'"([^"]+)"',entries[1]))<=set(labels),pool
assert pins and set(re.findall('"([^"]+)"',pins[1]))<=set(labels)
assert len(set(n[:18] for n in items))==len(items), 'Duplicate prefab GUID'
art=re.findall(r'"(\{[A-F0-9]{16}\}[^"]+\.edds)"',stockcode)
world=(src/'OK_WorldCatalog.c').read_text(encoding='utf-8')
assert world.count('stock.Add(')==len(art), 'World entry missing a thumbnail'
assert all(n.startswith('{') and 'EditorPreviews/' in n for n in art)
assert stockcode.count('stock.Add("')==len(items)
pack_refs=re.findall(r'stock.Add\("[^"]+", "(\{[A-F0-9]{16}\}[^"]+\.et)"',optional)
assert len(pack_refs)==len(set(pack_refs))==optional.count('stock.Add("')
assert not set(items).intersection(pack_refs)
assert len({ref[:18] for ref in items+pack_refs})==len(items)+len(pack_refs)
assert len({ref[18:].lower() for ref in items+pack_refs})==len(items)+len(pack_refs)
assert all(('preview' in row.lower() or 'thumb' in row.lower()) for row in optional.splitlines() if '.edds"' in row)
# A guide entry can point only at catalogued ammunition, never an arbitrary
# projectile. GUIDs remain stable when players change the active pack set.
guide=(src/'OK_Facts.c').read_text(encoding='utf-8')
guide_rows={}
ammo_ids=set()
weapon_ids=set()
for name in ('OK_Catalog.c','OK_WorldCatalog.c','OK_Additional.c','OK_PackCatalog.c'):
    for line in (src/name).read_text(encoding='utf-8').splitlines():
        if 'stock.Section("' in line: section=line.split('"')[1]
        if 'stock.Add("' not in line: continue
        key=line.split('"{')[1][:16]
        if section in ('Magazines','Belts & boxes','Launcher rounds'): ammo_ids.add(key)
        if section in ('Rifles','Machine guns','Pistols & launchers'): weapon_ids.add(key)
for group,record in re.findall(r'Add\(db,"([A-F0-9]+)","([^"]+)"\);',guide):
    assert len(group)%16==0
    parts=record.split('|')
    assert len(parts) in (3,4) and all(parts),record
    for key in re.findall('[A-F0-9]{16}',group):
        assert key not in guide_rows,key
        guide_rows[key]=parts
        if len(parts)==4:
            ids_for_gun=parts[3].split(',')
            assert key in weapon_ids and set(ids_for_gun)<=ammo_ids,(key,ids_for_gun)
            assert len(ids_for_gun)==len(set(ids_for_gun))
assert set(guide_rows)=={item[1:17] for item in items+pack_refs},'Missing or stale catalog facts'
# Sort fields come from the same guide strings the player sees.
for key in weapon_ids | ammo_ids:
    parts = guide_rows[key][0].split('  /  ')
    assert len(parts) == 2 and all(parts), ('Missing type or calibre', key, parts)
print(f'{len(guide_rows)} guide entries, {sum(len(v)==4 for v in guide_rows.values())} weapons with ammo links.')
packs=(src/'OK_Packs.c').read_text(encoding='utf-8')
ids_enabled=re.findall(r'"([A-F0-9]{16})"',packs.split('ids={')[1].split('}')[0])
assert len(ids_enabled)==len(set(ids_enabled))==optional.count('if (packs.Visible(')
assert all(f'if (packs.Visible({i})) Pack{i}(stock);' in optional for i in range(len(ids_enabled)))
launcher=(root/'Play Omega Kit.cmd').read_text()
resolver=(root/'tools/resolve_mods.ps1').read_text(encoding='ascii')
assert 'tools\\start_game.ps1' in launcher and '-omegaMemory' in (root/'tools/start_game.ps1').read_text()
assert (root/'tools/omega_memory.exe').read_bytes().startswith(b'MZ')
assert 'tools\\resolve_mods.ps1' in launcher and '--stock-maps' in launcher
assert '-omegaHmasRevision 1.0.5' in launcher and '-omegaBwRhs 1' in launcher
# Keep the GitHub quick start and the plain-text Windows copy in sync.
readme=(root/'README.md').read_text(encoding='utf-8')
release=re.search(r'^title (Omega Kit [0-9.]+) - ',launcher,re.M).group(1)
if readme.splitlines()[0]!='# '+release:
    raise SystemExit('Match the README heading to the launcher version.')
for link in re.findall(r'\]\(([^)#]+)',readme):
    if '://' not in link and not (root/link).is_file():
        raise SystemExit('Broken README link: '+link)
plain=re.sub(r'^#+ ', '', readme, flags=re.M).replace('**','').replace(chr(96),'')
plain=re.sub(r'\[([^]]+)\]\(([^)]+)\)',r'\1 (\2)',plain).replace('â†’','>').replace('Â·','/')
text_file=root/'Read me.txt'
if '--check' in sys.argv:
    if not text_file.exists() or text_file.read_text(encoding='utf-8')!=plain:
        raise SystemExit('Run python tools/build.py to refresh Read me.txt.')
    # Check the pending change, or the latest commit in a clean checkout.
    if (root/'.git').exists() and shutil.which('git'):
        def git(*args):
            return subprocess.check_output(['git',*args],cwd=root).splitlines()
        changed=git('diff','--name-only','HEAD')+git('ls-files','--others','--exclude-standard')
        if not changed:
            changed=git('diff-tree','--root','--no-commit-id','--name-only','-r','HEAD')
        if changed and b'README.md' not in changed:
            raise SystemExit('Update README.md with this change, then run python tools/build.py.')
else:
    text_file.write_text(plain,encoding='utf-8',newline='\r\n')
if len(readme.split())>300:
    print('Consider moving details out of the quick start and into GUIDE.md.')
assert '72EF9596CA7BD816' in resolver and '629B2BA37EFFD577' in (sight/'addon.gproj').read_text()
assert '72EF9596CA7BD816' in allcode
assert '72EF9596CA7BD817' in resolver and '595F2BF2F44836FB' in (campaign/'addon.gproj').read_text()
assert '$bridges.OmegaFlight' in resolver and '72EF9596CA7BD819' in resolver
assert '6A213917891BFA8E' in resolver
# A patrol may only reference installed assets. The map, preview and game
# systems are resolved from the player's copy, never bundled in the ZIP.
sky=(flight/'Scripts/Game/OK_Skywatch.c').read_text()
header=(flight/'Missions/OmegaSkywatch.conf').read_text()
assert '{72EF9596CA7BD820}Missions/OmegaSkywatch.conf' in sky
assert 'm_iPlayerCount 1' in header and 'm_sName "Skywatch - Everon Air Patrol"' in header
assert '-omegaAtlas 1' in launcher and '72EF9596CA7BD821' in resolver and 'goto globe' not in launcher
assert '-omegaSkywatch' in launcher and '$requested[$acm]' in resolver
objects=re.findall(r'"(\{[0-9A-F]{16}\}[^"]+\.et)"',sky)
atlas_stage=sky.split('protected void StageAtlas()')[1].split('protected void Stage()')[0]
atlas_prefabs=set(re.findall(r'"(\{[0-9A-F]{16}\}[^"]+\.et)"',atlas_stage))
assert objects and set(objects)-atlas_prefabs<=set(items+pack_refs)
assert len(atlas_prefabs)==8 and sky.split('protected void Stage()')[1].count('  Put("')==56
rescue_project=(rescue/'addon.gproj').read_text()
for code in ('72EF9596CA7BD828','72EF9596CA7BD819','6F35B2C0C0F35B01'):
    assert code in rescue_project and code in resolver
flight_project=(flight/'addon.gproj').read_text()
for code in ('72EF9596CA7BD819','72EF9596CA7BD813','6A213917891BFA8E','6A391ACE98228BA0','6A1502DE87DE7924'):
    assert code in flight_project
assert '$bridges.OmegaBarrett' in resolver and '72EF9596CA7BD818' in resolver
assert '5AC2954C784671B3' in (barrett/'addon.gproj').read_text()
assert '$bridges.OmegaCampaign' in resolver and '$bridges.OmegaSight' in resolver
assert len(re.findall(r'"[^"]*"',packs.split('names={')[1].split('}')[0]))==len(ids_enabled)
needs=re.findall(r'"([^"]*)"',packs.split('requirements={')[1].split('}')[0])
assert len(needs)==len(ids_enabled)
base_rows=resolver.split("$base = @'")[1].split("'@")[0].strip().splitlines()
assert base_rows==[code+'|'+deps for code,deps in zip(ids_enabled[:-1],needs)]
for i,code in enumerate(ids_enabled):
    assert f'stock.packIndex={i};' in optional
assert ids_enabled[-1]=='6566A2D70498DA6B'  # Rally content is supplied by the scenario.
# Old profiles store 33 characters. New saves append two independent switches.
assert 'line.Length()!=33 && line.Length()!=35' in allcode
for field,slot in [('freeBuild',33),('fastBuild',34)]:
    assert f'{field}=line.Length()>={slot+1} && line.Substring({slot},1)=="1"' in allcode
    assert f'if ({field}) flags+=' in allcode
assert allcode.count('void ResetMouse(bool support=false,bool ground=false)')==2
assert 'super.ResetMouse(support,ground);' in allcode
assert 'flags+=limit.ToString()' in allcode and 'if (line.Length()>=19)' in allcode
assert 'if (line.Length()>=20) lockOn.toggleMode=line.Substring(19,1)' in allcode
assert 'if (lockOn.toggleMode) flags+=' in allcode
assert 'if (line.Length()>=26)' in allcode and 'flags+=lockOn.radiusPercent.ToString(2)' in allcode
assert 'lockOn.rapidFire=line.Substring(28,1)' in allcode and 'if (lockOn.rapidFire) flags+=' in allcode
assert 'field.hideFollowers=line.Substring(30,1)' in allcode and 'if (field.hideFollowers) flags+=' in allcode
assert 'int index=line.Substring(31,1)' in allcode and 'flags+=lockOn.rateIndex.ToString()' in allcode
assert 'lockOn.directAssist=line.Substring(29,1)' in allcode and 'if (lockOn.directAssist) flags+=' in allcode
assert 'if (line.Length()>=28) lockOn.autoFire=line.Substring(27,1)' in allcode and 'if (lockOn.autoFire) flags+=' in allcode
assert 'if (line.Length()>=27)' in allcode and 'flags+=lockOn.part.ToString()' in allcode
assert 'OK_SPACE' in allcode and 'key.Split(" ",words,true)' in allcode
print(f'{len(pack_refs)} optional pack entries.')
if '--validate-game' in sys.argv:
    # Verify the installation supplies every referenced stock prefab and preview.
    # The index has length-prefixed paths and a little-endian 64-bit resource ID.
    game=Path(sys.argv[sys.argv.index('--validate-game')+1])
    db=(game/'addons/data/resourceDatabase.rdb').read_bytes()
    # An additive prefab must reference the same base resource as the installed game.
    overlays={f'{{{guid:016X}}}{n}' for n,guid in (ids|campaign_ids).items() if n.endswith('.et') and '/RPG7/' not in n}
    # The aim checks compare retained game material handles. Validate each
    # resource in the stock index alongside the catalog and previews.
    aim=(src/'OK_HeadLock.c').read_text(encoding='utf-8')
    materials=re.findall(r'"(\{[A-F0-9]{16}\}Common/Materials/Game/[^"]+\.gamemat)"',aim)
    assert materials and len(materials)==len(set(materials))==aim.count('.gamemat"')
    for guid,path in re.findall(r'"\{([0-9A-F]{16})\}([^"]+)"',header):
        name=(path+'\0').encode()
        at=db.find(struct.pack('<I',len(name))+name)
        assert at>=0 and struct.unpack_from('<Q',db,at+4+len(name)+6)[0]==int(guid,16),path
    support=(src/'OK_AirSupport.c').read_text(encoding='utf-8')
    effects=re.findall(r'"\{([A-F0-9]{16})\}((?:Particles|Prefabs)/[^"]+\.(?:et|ptc))"',support)
    assert effects and len(effects)==support.count('.ptc"')+support.count('.et"')
    surfaces=re.findall(r'"\{([A-F0-9]{16})\}(Assets/[^"]+\.emat)"',support)
    assert len(surfaces)==support.count('.emat"')==2
    effects.extend(surfaces)
    burst='Particles/OK_Dawn.ptc'
    effects.remove((f'{ids[burst]:016X}',burst))
    particle=(mod/burst).read_text(encoding='utf-8')
    emitters=re.findall(r'"\{([A-F0-9]{16})\}(Particles/[^"]+\.emat)"',particle)
    assert len(emitters)==particle.count('EmitterDef ')==particle.count('Repeat 0')>0
    effects.extend(set(emitters))
    audio=re.findall(r'"\{([A-F0-9]{16})\}(Sounds/[^"]+\.(?:acp|wav))"',support)
    assert len(audio)==5
    effects.extend((guid,path) for guid,path in audio if path.startswith(('Sounds/RadioProtocol/','Sounds/CinematicScenes/')))
    ground='\n'.join((src/name).read_text(encoding='utf-8') for name in ('OK_Artillery.c','OK_TankSupport.c','OK_AirDefense.c'))
    ground_refs=re.findall(r'"\{([A-F0-9]{16})\}([^"]+)"',ground)
    wcs_ground=[(guid,path) for guid,path in ground_refs if any(tag in path for tag in ('_AA_', 'Trail_IGLA.', '/WCS_'))]
    assert len(wcs_ground)==5 and len(ground_refs)>=17
    effects.extend(ref for ref in ground_refs if ref not in wcs_ground)
    for guid,path in set(effects):
        name=(path+'\0').encode()
        at=db.find(struct.pack('<I',len(name))+name)
        assert at>=0 and struct.unpack_from('<Q',db,at+4+len(name)+6)[0]==int(guid,16),path
    print(f'{len(set(effects))} stock air and ground support resources verified.')
    expected=set(items+art+materials) | overlays | atlas_prefabs
    for match in re.finditer(rb'(?:Prefabs(?:Editable)?|UI/Textures/EditorPreviews|Common/Materials/Game)/[\x20-\x7e]+?\.(?:et|edds|gamemat)\x00',db):
        if struct.unpack_from('<I',db,match.start()-4)[0]!=len(match[0]): continue
        guid=struct.unpack_from('<Q',db,match.end()+6)[0]
        expected.discard('{%016X}'%guid+match[0][:-1].decode())
    if expected: raise SystemExit('Missing or changed resources\n'+'\n'.join(sorted(expected)))
    print(f'Game index matches {len(items)} prefab references, {len(art)} previews and {len(materials)} aim materials.')
if '--validate-packs' in sys.argv:
    if '--validate-game' not in sys.argv: raise SystemExit('Pass --validate-game as well')
    folder=Path(sys.argv[sys.argv.index('--validate-packs')+1])
    installed_only='--installed-only' in sys.argv
    if not folder.is_dir(): raise SystemExit('Missing Workshop directory')
    checked_packs=set()
    skipped_packs=set()
    for i,code in enumerate(ids_enabled):
        addon=game/'addons/rally' if i==len(ids_enabled)-1 else next(folder.glob('*_'+code),None)
        if not addon and installed_only:
            skipped_packs.add(code)
            continue
        if not addon: raise SystemExit('Pack not installed: '+code)
        if i!=len(ids_enabled)-1: checked_packs.add(code)
        db=(addon/'resourceDatabase.rdb').read_bytes()
        chunk=re.split(r'\n static void Pack\d+\(',optional.split(' static void Pack'+str(i)+'(OK_Stock stock)')[1],maxsplit=1)[0]
        expected=re.findall(r'"\{([A-F0-9]{16})\}([^"]+\.(?:edds|et))"',chunk)
        assert expected
        if code=='6F35B2C0C0F35B01':
            seat=re.findall(r'"\{([0-9A-F]{16})\}([^"]+EjectSeat\.et)"',(rescue/'Scripts/Game/OK_Rescue.c').read_text())
            assert len(seat)==1
            expected.extend(seat)
            expected.extend((guid,path) for guid,path in audio if path.startswith('Sounds/COC_F35/'))
        if code=='6A213917891BFA8E':
            expected.extend((guid,path) for guid,path in audio if path.startswith('Sounds/Vehicles/'))
            assert all((f'{guid:016X}',path) in expected for path,guid in flight_ids.items() if path.endswith('.et'))
        if code=='595F2BF2F44836FB':
            expected.extend((f'{guid:016X}',path) for path,guid in campaign_ids.items() if path.endswith('.et'))
        if code=='5AC2954C784671B3':
            expected.extend((f'{guid:016X}',path) for path,guid in barrett_ids.items() if path.endswith('.et'))
        if code=='629B2BA37EFFD577':
            expected.extend((f'{guid:016X}',path) for path,guid in sight_ids.items() if path.endswith('.et'))
            expected.extend(wcs_ground)
        for guid,path in expected:
            # Some mod variants share a stock role preview.
            if path.endswith('.edds') and '{'+guid+'}'+path in art: continue
            token=path.encode()+b'\0'
            pos=db.find(struct.pack('<I',len(token))+token)
            assert pos>=0 and struct.unpack_from('<Q',db,pos+4+len(token)+6)[0]==int(guid,16),path
        print(f'{addon.name}: {len(expected)} references verified.')
# The optional lists contain Workshop IDs and resource references only.
retired = {'6B2AD6725E657A37', 'A392BDBB82E3211F', '6AEB2761B0E507BD', '5EE2A8E344EB84B6',
           '632C2B734029A75B', '6088438E8ED8BB2A', '6B21542902D66761', '6B2154031EDEB5E5', '6B130C7A1D0FCE0D'}
assert all(key in resolver and key in packs for key in retired)
workshop={}
for row in (root/'Workshop/OmegaWorkshop.txt').read_text(encoding='utf-8').splitlines():
    key,label,needs_line,source=row.split('|')
    assert key not in workshop and key not in ids_enabled and label and source
    assert not re.search(r'(?<![a-z0-9])(?:work[ _-]*in[ _-]*progress|w[. _-]*i[. _-]*p)(?![a-z0-9])', label, re.I), label
    assert retired.isdisjoint([key, *needs_line.split()]), row
    for value in [key,*needs_line.split()]:
        assert re.fullmatch('[A-F0-9]{16}',value) and not value.startswith('72EF9596CA7BD8')
    assert key not in needs_line.split()
    workshop[key]=[]
assert '689EDED542F881AF' in workshop
# The launcher and F8 use the same preset membership and WCS dependency flags.
catalog = set(ids_enabled[:-1]) | set(workshop)
sets = {code: set() for code in 'MRBVC'}
space_core, listed, gear = set(), set(), set()
for row in (root/'Workshop/OmegaSets342.txt').read_text(encoding='ascii').splitlines():
    key, flags, dependency = row.split('|')
    assert key in catalog and key not in listed and dependency in ('-', 'WCS'), row
    if flags.endswith('G'):
        gear.add(key)
        flags = flags[:-1]
    assert flags == (''.join(code for code in sets if code in flags) or '-'), row
    listed.add(key)
    if dependency == 'WCS':
        space_core.add(key)
    for code in sets:
        if code in flags:
            sets[code].add(key)
assert listed == catalog
assert len(space_core)==12
assert sets['C'] == set((root/'Workshop/OmegaTested333.txt').read_text(encoding='ascii').splitlines())
assert sets['C'] <= sets['R'] and set(ids_enabled[:-1]) <= sets['C']
assert sets['M'] - sets['B'] == sets['M'] & space_core
assert sets['B'] - sets['M'] == {'6BB5803AA1E87B9F'}
assert sets['V'] - sets['M'] == {'C0CD1A05D1E5A11E'}
assert sets['R'] - sets['M'] == {'59D64ADD6FC59CBF','5C822ED58257DD56','5B2E2C68B6C88874','5C424C45BB14BC8A'}
for code, selected in sets.items():
    assert '60CC94C046837439' in selected and '6AE154B835197EE7' not in selected
    assert not ('6BB5803AA1E87B9F' in selected and selected & space_core)
    for row in (root/'Workshop/OmegaWorkshop.txt').read_text(encoding='utf-8').splitlines():
        key, _, deps, _ = row.split('|')
        if key in selected:
            assert (set(deps.split()) & catalog) <= selected, (code, key, deps)
assert 'OmegaSets342.txt' in launcher and 'OmegaSets342.txt' in packs
print('Verified presets', {code:len(ids) for code,ids in sets.items()})
for row in (root/'Workshop/OmegaWorkshopItems.txt').read_text(encoding='utf-8').splitlines():
    key,kind,category,name,prefab,image=row.split('|')
    assert key in workshop and name and category and 0<=int(kind)<=10
    for resource,ext in ((prefab,'.et'),(image,'.edds')):
        if resource=='-' and ext=='.edds': continue
        assert re.match(r'^\{[A-F0-9]{16}\}',resource) and resource.endswith(ext)
        assert not any(x in resource for x in ('..',':',chr(92)))
        workshop[key].append(resource)
# G filters a saved selection. It is not a standalone set, since the B-2 and WCS vehicles conflict.
gear_expected = set(ids_enabled[:-1]) | {key for key in workshop if workshop[key]} | {'689EDED542F881AF'}
dependencies = {k: set(d.split()) & catalog for k, _, d, _ in
                (row.split('|') for row in (root/'Workshop/OmegaWorkshop.txt').read_text(encoding='utf-8').splitlines())}
pending = list(gear_expected)
while pending:
    missing = dependencies.get(pending.pop(), set()) - gear_expected
    gear_expected.update(missing)
    pending.extend(missing)
assert gear == gear_expected, gear ^ gear_expected
assert '-omegaPackFilter %OMEGA_FILTER%' in launcher and 'omegaPackFilter' in packs
assert '--no-commotio' not in launcher and 'OmegaSkipCommotio.txt' not in resolver + packs
for filename in ('OmegaModStatus.txt','OmegaStockMaps.txt'):
    assert filename in resolver and filename in packs
if '--validate-packs' in sys.argv:
    for key,resources in workshop.items():
        match=list(folder.glob('*_'+key))
        if not match and installed_only:
            skipped_packs.add(key)
            continue
        assert len(match)==1, key
        checked_packs.add(key)
        if not resources: continue
        db=(match[0]/'resourceDatabase.rdb').read_bytes()
        for resource in resources:
            token=resource[18:].encode()+b'\0'
            pos=db.find(struct.pack('<I',len(token))+token)
            assert pos>=0 and struct.unpack_from('<Q',db,pos+10+len(token))[0]==int(resource[1:17],16),resource
    assert checked_packs and checked_packs | skipped_packs == catalog
    print(f'{len(checked_packs)} installed catalog packs checked, {len(skipped_packs)} absent.')
print(f'{len(workshop)} Workshop choices and {sum(map(len,workshop.values()))} optional references.')
conf=(mod/'Configs/System/chimeraInputCommon.conf').read_text()
bindings=set(re.findall(r'Action (OK_\w+) \{',conf))
mouse_actions=set(re.findall(r'GetActionTriggered\("(OK_Mouse\d+)"\)',allcode))
assert mouse_actions=={'OK_Mouse4','OK_Mouse5'}
for number in (4,5):
    block=conf.split(f'ActionContext OK_Side{number}Context {{',1)[1].split('ActionContext ',1)[0]
    assert f'Action OK_Mouse{number} {{' in block and f'Input "mouse:button{number-1}"' in block
    assert f'ActivateContext("OK_Side{number}Context")' in allcode
walk_keys={'OK_SpeedUp': 'keyboard:KC_EQUALS', 'OK_SpeedDown': 'keyboard:KC_MINUS', 'OK_PadUp': 'keyboard:KC_ADD', 'OK_PadDown': 'keyboard:KC_SUBTRACT'}
flight_keys={'OK_Eject':'keyboard:KC_END','OK_Airbrake':'keyboard:KC_Z', 'OK_HelmetNight':'keyboard:KC_N', 'OK_HelmetView':'keyboard:KC_F11',
             'OK_VisionNext':'keyboard:KC_PRIOR', 'OK_VisionPrev':'keyboard:KC_NEXT',
             'OK_HelmetMouse':'mouse:button1', 'OK_AutoPilot':'keyboard:KC_F5',
             'OK_PilotFire':'mouse:button0', 'OK_PilotNext':'keyboard:KC_V'}
track_keys={'OK_Designation':'keyboard:KC_F10', 'OK_Recenter':'keyboard:KC_DELETE'}
helmet_keys={'OK_HelmetSteer':'keyboard:KC_LMENU',
             'OK_PitchUp':'keyboard:KC_S', 'OK_PitchDown':'keyboard:KC_W',
             'OK_RollLeft':'keyboard:KC_A', 'OK_RollRight':'keyboard:KC_D',
             'OK_YawLeft':'keyboard:KC_Q', 'OK_YawRight':'keyboard:KC_E',
             'OK_HeadX':'mouse:x_rel', 'OK_HeadY':'mouse:y_rel'}
for context,controls in [('OK_WalkContext',walk_keys),('OK_FlightContext',flight_keys),('OK_TrackContext',track_keys),('OK_HelmetContext',helmet_keys)]:
    block=conf.split(f'ActionContext {context} {{',1)[1].split('ActionContext ',1)[0]
    assert f'ActivateContext("{context}")' in allcode
    for action,source in controls.items():
        entry=block.split(f'Action {action} {{',1)[1].split('Action ',1)[0]
        assert f'Input "{source}"' in entry and f'"{action}"' in allcode
assert bindings==mouse_actions | set(walk_keys) | set(flight_keys) | set(track_keys) | set(helmet_keys) | set(re.findall(r'bindings.Insert\(KeyCode\.\w+, "(OK_\w+)"',allcode))
print(f'{len(items)} unique entries, {len(bindings)} bindings, {len(rdb)} bytes in index.')
if '--zip' in sys.argv:
    dest=Path(sys.argv[sys.argv.index('--zip')+1])
    with zipfile.ZipFile(dest,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as archive:
        for doc in ('README.md','GUIDE.md','Controls.txt','TESTING.md'):
            archive.write(root/doc,release+'/'+doc)
        for index in ('OmegaWorkshop.txt','OmegaWorkshopItems.txt','OmegaSets342.txt'):
            archive.write(root/'Workshop'/index, release+'/Workshop/'+index)
        for script in ('omega_gpt.py', 'resolve_mods.ps1', 'start_game.ps1', 'omega_memory.cpp', 'omega_memory.exe',
                       'omega_report.py', 'omega_dashboard.py', 'omega_log.py'):
            archive.write(root/'tools'/script,release+'/tools/'+script)
        assets=[root/'Earth/SOURCES.txt']
        for asset in assets:
            archive.write(asset,release+'/Earth/'+asset.name)
        for f in [root/'Play Omega Kit.cmd',root/'Read me.txt',*sorted(mod.rglob('*')),*sorted(sight.rglob('*')),*sorted(campaign.rglob('*')),*sorted(barrett.rglob('*')),*sorted(flight.rglob('*')),*sorted(rescue.rglob('*')),*sorted(aircrew.rglob('*')),*sorted(atlas.rglob('*'))]:
            if f.is_file() and f.suffix in {'.cmd','.txt','.gproj','.meta','.ptc','.conf','.et','.c','.rdb','.ent','.layer','.terr','.ttile','.edds'}: archive.write(f,release+'/'+f.relative_to(root).as_posix())
    with zipfile.ZipFile(dest) as archive:
        assert archive.testzip() is None
        assert archive.read(release+'/tools/resolve_mods.ps1')==(root/'tools/resolve_mods.ps1').read_bytes()
        for f in (atlas/'Worlds/Atlas/.Data').iterdir():
            if f.suffix in ('.ttile','.edds'):
                assert archive.read(release+'/'+f.relative_to(root).as_posix())==f.read_bytes()
        for asset in assets:
            assert archive.read(release+'/Earth/'+asset.name)==asset.read_bytes()
        for addon in (mod,sight,campaign,barrett,flight,rescue,aircrew,atlas):
            assert release+f'/Mods/{addon.name}/resourceDatabase.rdb' in archive.namelist()
