"""Exercise direct startup and optional Windows launcher switches without opening Arma or accessing a player's saves."""
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
KIT = "72EF9596CA7BD813"
FLIGHT = "72EF9596CA7BD819"
ATLAS = "72EF9596CA7BD821"
ACM = "6A213917891BFA8E"
AIRCRAFT = {ACM, FLIGHT, "6A1502DE87DE7924", "6A391ACE98228BA0"}
RESOLVER = ROOT / "tools/resolve_mods.ps1"
DRIFTUSY = "6F35B2C0C0F35B01"
RESCUE = "72EF9596CA7BD828"
RIS = "5ABD0CB57F7E9EB1"
BARRETT = "5AC2954C784671B3"
PATCH = "72EF9596CA7BD818"
DARC = "689EDED542F881AF"
CORE = "631EE12D448D7FCC"
BRIDGE = "72EF9596CA7BD829"
MATTOCK = "5B3ED33ADA805340"
COMMOTIO = ("6B21542902D66761", "6B2154031EDEB5E5", "6B130C7A1D0FCE0D")
RETIRED = COMMOTIO + ("5A78300A9F2D7A65", "6BB5803AA1E87B9F", "6522EAB7461F248C", "5614E482BF83E310", "67D80D968268D1D7")
INDEX = b"FORM" + struct.pack(">I", 24) + b"RDBC" + struct.pack("<IQII", 7, 32, 0, 0)


def run(home, mode, root=ROOT, *, try_all=False, inspect=False, stock_maps=False, gear_only=False):
    switches = {1: [], 2: ["--skywatch"], 3: ["--atlas"], 4: ["--recover"], 5: ["--gear"], 6: ["--stock-maps"]}
    args = ["--try-all"] if try_all else switches[mode]
    result = subprocess.run(
        [os.environ["COMSPEC"], "/d", "/c", "call", "Play Omega Kit.cmd", "--check", *args],
        cwd=root, env=dict(os.environ, USERPROFILE=str(home)),
        capture_output=True, text=True, timeout=45, check=True,
    )
    assert not result.stderr, result.stderr
    values = dict(line.split("=", 1) for line in result.stdout.splitlines() if "=" in line)
    ids = values["ADDONS"].split(",")
    assert len(ids) == len(set(ids)), ids
    assert ("-omegaSkywatch " in values["EXTRA"]) == (mode in (2, 3))
    assert ("-omegaAtlas 1" in values["EXTRA"]) == (mode == 3)
    if mode == 5 or gear_only:
        assert values["EXTRA"] == "-omegaPackFilter G"
    elif mode == 6 or stock_maps:
        assert values["EXTRA"].endswith("-omegaPackFilter S")
    elif mode in (1, 4):
        assert values["EXTRA"] == ""
    else:
        assert "-omegaPackFilter" not in values["EXTRA"]
    if inspect:
        def rows(tag):
            return [line[len(tag):] for line in result.stdout.splitlines() if line.startswith(tag)]
        return ids, rows("STATUS="), rows("PATCH=")
    return set(ids)


def test(home):
    games = home / "Documents/My Games"
    choices = games / "ArmaReforger-OmegaKit/profile/OmegaKitMods.txt"
    choices.parent.mkdir(parents=True)
    def install(key):
        folder = games / "ArmaReforger-OmegaKit-Packs/addons" / f"Pack_{key}"
        folder.mkdir(parents=True)
        (folder / "addon.gproj").write_text(f'GameProject {{\n GUID "{key}"\n}}\n', encoding="ascii")
        (folder / "resourceDatabase.rdb").write_bytes(INDEX)
        return folder

    for key in (ACM, DRIFTUSY, "6A1502DE87DE7924", "6A391ACE98228BA0", RIS, BARRETT):
        install(key)
    assert run(home, 1) == {KIT}
    assert run(home, 2) == {KIT, *AIRCRAFT}
    assert not choices.exists()
    for enabled in ([], [RIS, BARRETT], [ACM, RIS, BARRETT], [DRIFTUSY], [DRIFTUSY, ACM]):
        choices.write_text("".join(key + "\n" for key in enabled), encoding="ascii")
        original = choices.read_bytes()
        expected = {KIT, *enabled}
        if BARRETT in enabled:
            expected.add(PATCH)
        if ACM in enabled:
            expected |= AIRCRAFT
        rescue = {RESCUE} if DRIFTUSY in enabled else set()
        if ACM in enabled:
            expected |= rescue
        assert run(home, 1) == expected
        assert run(home, 2) == expected | AIRCRAFT | rescue
        assert run(home, 3) == expected | AIRCRAFT | {ATLAS} | rescue
        assert run(home, 4) == {KIT}
        assert choices.read_bytes() == original

    manifest = choices.with_name("OmegaWorkshop.txt")
    extra = "AD1234567890BEEF"
    other = "AD1234567890FEED"
    missing = "AD1234567890DEAD"
    install(extra)
    install(other)
    install(DARC)
    manifest.write_text(
        f"{extra}|Label & (test) %PATH% !||Animals\n"
        f"{extra}|Duplicate||Misc\n"
        f"{RIS}|Already in catalog||Weapons\n"
        f"{other}|Missing dependency|{missing}|Scenarios\n"
        f"{DARC}|AI helicopter crew|{CORE}|Air support\n"
        "1234567890ABCDEF & echo INVALID=1|Bad entry||Misc\n", encoding="utf-8",
    )
    choices.write_text(f"{RIS}\n", encoding="ascii")
    assert run(home, 1) == {KIT, RIS}
    choices.write_text(f"{RIS}\n{extra}\n{other}\n{DARC}\n1234567890ABCDEF & echo INVALID=1\n", encoding="ascii")
    assert run(home, 1) == {KIT, RIS, extra}
    core = install(CORE)
    fixture = home / "launcher"
    bridge = fixture / "Mods/OmegaAirCrew"
    bridge.mkdir(parents=True)
    (fixture / "tools").mkdir()
    shutil.copy(RESOLVER, fixture / "tools")
    shutil.copyfile(ROOT / "Play Omega Kit.cmd", fixture / "Play Omega Kit.cmd")
    assert run(home, 1, fixture) == {KIT, RIS, extra}
    (bridge / "addon.gproj").touch()
    (bridge / "resourceDatabase.rdb").touch()
    assert run(home, 1, fixture) == {KIT, RIS, extra, DARC, CORE, BRIDGE}
    (core / "addon.gproj").write_text(f'GUID "{RIS}"', encoding="ascii")
    assert run(home, 1, fixture) == {KIT, RIS, extra}
    # Legacy projects use a creator-chosen file name. A folder can contain
    # only one project, matched to the directory ID by its internal GUID.
    classic = install(MATTOCK)
    legacy = classic / "TFMattockWeapons.gproj"
    (classic / "addon.gproj").rename(legacy)
    optional = classic.parent / f"Pack_{extra}"
    odd_name = optional / "Legacy (a) & echo DO_NOT_RUN.gproj"
    (optional / "addon.gproj").rename(odd_name)
    choices.write_text(f"{RIS}\n{MATTOCK}\n{extra}\n", encoding="ascii")
    assert run(home, 1) == {KIT, RIS, MATTOCK, extra}
    for folder in (classic, optional):
        (folder / "addon.gproj").write_text("GameProject {}", encoding="ascii")
    assert run(home, 1) == {KIT, RIS}
    for folder in (classic, optional):
        (folder / "addon.gproj").unlink()
    legacy.write_text(f'GUID "{RIS}"', encoding="ascii")
    odd_name.write_text(f'GUID "{extra}"\n GUID "{other}"', encoding="ascii")
    assert run(home, 1) == {KIT, RIS}

    # Simulate a larger optional menu. The launcher must keep stable saved
    # selections even when their index is above one hundred.
    many = [f"BD{i:014X}" for i in range(135)]
    for key in many:
        install(key)
    manifest.write_text("".join(f"{key}|Sample||Other\n" for key in many), encoding="ascii")
    choices.write_text("\n".join([RIS, *many]), encoding="ascii")
    assert run(home, 1) == {KIT, RIS, *many}
    old = choices.read_bytes(), manifest.read_bytes()
    assert run(home, 4) == {KIT}
    assert old == (choices.read_bytes(), manifest.read_bytes())
    manifest.unlink()
    assert run(home, 1) == {KIT, RIS}

    # Two Workshop projects share a mount name. Filter only the selected
    # rows, keep the original choices, and let the user try all explicitly.
    copy, duplicate = "60CC94C046837439", "6AE154B835197EE7"
    for key in (copy, duplicate):
        install(key)
    manifest.write_text(f"{copy}|Copy||GM\n{duplicate}|Copy 2||GM\n", encoding="ascii")
    choices.write_text(f"{RIS}\n{copy}\n{duplicate}\n", encoding="ascii")
    original = choices.read_bytes()
    assert run(home, 1) == {KIT, RIS, copy}
    assert run(home, 1, try_all=True) == {KIT, RIS, copy, duplicate}
    assert run(home, 4) == {KIT}
    assert choices.read_bytes() == original
    choices.write_text(f"{duplicate}\n", encoding="ascii")
    assert run(home, 1) == {KIT, duplicate}

    # Stale profiles can still select retired mods or packs requiring an old dependency.
    retired = ("6B2AD6725E657A37", "A392BDBB82E3211F", "6AEB2761B0E507BD", "5EE2A8E344EB84B6",
               "632C2B734029A75B", "6088438E8ED8BB2A", *RETIRED)
    for key in retired:
        install(key)
    manifest.write_text("".join(f"{key}|Old title||Misc\n" for key in retired)
                        + f"{other}|Needs a retired pack|{retired[-1]}|Misc\n", encoding="ascii")
    choices.write_text("\n".join([RIS, other, *retired]) + "\n", encoding="ascii")
    original = choices.read_bytes()
    assert run(home, 1) == run(home, 1, try_all=True) == {KIT, RIS}
    assert choices.read_bytes() == original


def test_metadata(home):
    """Read the graph from projects, Workshop revisions and catalog requirements."""
    saves = home / "Documents/My Games/ArmaReforger-OmegaKit"
    packs = saves.with_name(saves.name + "-Packs") / "addons"
    choices = saves / "profile/OmegaKitMods.txt"
    choices.parent.mkdir(parents=True)
    manifest = choices.with_name("OmegaWorkshop.txt")
    status = choices.with_name("OmegaModStatus.txt")

    def install(key, *deps, where=packs):
        folder = where / f"Pack_{key}"
        folder.mkdir(parents=True, exist_ok=True)
        body = " ".join(f'"{dep}"' for dep in deps)
        (folder / "addon.gproj").write_text(
            f'GameProject {{\n GUID "{key}"\n Dependencies {{ {body} }}\n}}\n', encoding="ascii")
        (folder / "resourceDatabase.rdb").write_bytes(INDEX)
        return folder

    def revision(key, version, *dependencies, damaged=False):
        data = {"id": key, "revision": {"version": version, "corrupted": damaged, "dependencies": [
            {"assetId": dep, "version": ver} for dep, ver in dependencies
        ]}}
        path = packs / f"Pack_{key}/ServerData.json"
        path.write_text(json.dumps(data), encoding="ascii")
        return path

    def select(*keys):
        choices.write_text("\n".join(keys) + "\n", encoding="ascii")

    top, middle, map_id, missing, invalid, unknown, custom = (f"EA{i:014X}" for i in range(7))
    bw, rhs = "607890C143259412", "595F2BF2F44836FB"
    copy, duplicate = "60CC94C046837439", "6AE154B835197EE7"
    manifest.write_text(
        f"{map_id}|Map||Terrains\n{top}|Custom||Gear\n{invalid}|Invalid||Gear\n"
        f"{custom}|Another|{duplicate}|Other\n{copy}|First||Other\n{duplicate}|Second||Other\n"
        f"{bw}|BW||Gear\n", encoding="ascii")
    install(top, middle, "58D0FB3206B6F859", "")
    install(middle)
    install(RIS)
    install(BARRETT)
    install(map_id)
    install(unknown)
    install(invalid, KIT)
    revision(middle, "1.2.5", (BARRETT, "2.2"), (map_id, "1.0.0"))
    revision(BARRETT, "2.1", damaged=True)
    select(top, top, unknown, KIT, invalid, map_id)
    ids, rows, patches = run(home, 1, inspect=True)
    assert ids == [KIT, map_id, RIS, BARRETT, middle, top, PATCH], ids
    assert rows[0] == "SUMMARY|2|3" and not patches
    assert set(rows[1:]) == {
        f"{unknown}|Unknown|{unknown}", f"{invalid}|Invalid|{invalid}",
        f"{BARRETT}|Integrity|{BARRETT}", f"{middle}|Version|{BARRETT}|2.1|2.2",
        f"{RIS}|Dependency|{BARRETT}", f"{BARRETT}|Dependency|{middle}", f"{middle}|Dependency|{top}",
    }
    assert not status.exists()
    # Omitting optional terrains cannot strand another chosen pack.
    stock, rows, _ = run(home, 6, inspect=True)
    assert set(stock) == set(ids) and rows[0] == "SUMMARY|1|4"
    assert f"{map_id}|Dependency|{middle}" in rows
    select(map_id, RIS)
    pref = choices.with_name("OmegaStockMaps.txt")
    pref.write_text("1\n", encoding="ascii")
    ids, rows, _ = run(home, 1, stock_maps=True, inspect=True)
    assert ids == [KIT, RIS] and rows == ["SUMMARY|1|0", f"{map_id}|Map|{map_id}"]
    assert run(home, 4) == {KIT}
    assert run(home, 1, try_all=True) == {KIT, RIS, map_id}
    saved = choices.read_bytes()
    pref.write_text("G\n", encoding="ascii")
    assert run(home, 1, gear_only=True, inspect=True) == run(home, 5, inspect=True)
    assert run(home, 6) == {KIT, RIS}
    assert run(home, 4) == {KIT}
    assert run(home, 1, try_all=True) == {KIT, RIS, map_id}
    assert choices.read_bytes() == saved and pref.read_bytes().strip() == b"G"
    pref.write_text("unknown\n", encoding="ascii")
    assert run(home, 1) == {KIT, RIS, map_id}
    pref.write_text("0\n", encoding="ascii")
    assert run(home, 1) == {KIT, RIS, map_id}
    # Old profiles can still have retired projects installed, listed and selected.
    with manifest.open("a", encoding="ascii") as out:
        for key in RETIRED:
            install(key)
            out.write(f"{key}|Old pack||Other\n")
    select(map_id, RIS, *RETIRED)
    saved = choices.read_bytes()
    setting = choices.with_name("OmegaSkipCommotio.txt")
    setting.write_text("0\n", encoding="ascii")
    ids, rows, _ = run(home, 1, inspect=True)
    assert set(ids) == {KIT, RIS, map_id} and {f"{k}|Retired|{k}" for k in RETIRED} == set(rows[1:])
    assert run(home, 6) == {KIT, RIS}
    assert run(home, 1, try_all=True) == {KIT, RIS, map_id}
    install(map_id, RETIRED[-1])
    ids, rows, _ = run(home, 1, inspect=True)
    assert ids == [KIT, RIS] and f"{map_id}|Retired|{RETIRED[-1]}" in rows
    assert run(home, 1, try_all=True) == {KIT, RIS}
    install(map_id)
    assert choices.read_bytes() == saved and setting.read_text() == "0\n"
    # A single failed branch must not mount its partial dependencies or patch.
    select(top, RIS)
    revision(middle, "1.0", (BARRETT, "2.1"), (missing, "1.0"))
    ids, rows, _ = run(home, 1, inspect=True)
    assert ids == [KIT, RIS] and rows == ["SUMMARY|1|0", f"{top}|Missing|{missing}"]
    revision(middle, "1.0", (top, "2.1"))
    ids, rows, _ = run(home, 1, inspect=True)
    assert ids == [KIT, RIS] and rows == ["SUMMARY|1|0", f"{top}|Cycle|{top}"]
    bad = revision(middle, "1.0", ("not an ID", "3.0"))
    for data in (bad.read_text(), '{"id":"x","revision":{}}', '{"id":'):
        bad.write_text(data, encoding="ascii")
        ids, rows, _ = run(home, 1, inspect=True)
        assert ids == [KIT, RIS] and rows == ["SUMMARY|1|0", f"{top}|Invalid|{middle}"]
    bad.unlink()
    index = packs / f"Pack_{middle}/resourceDatabase.rdb"
    for broken in (b"", INDEX[:-1], b"NOPE" + INDEX[4:]):
        index.write_bytes(broken)
        ids, rows, _ = run(home, 1, inspect=True)
        assert ids == [KIT, RIS] and rows == ["SUMMARY|1|0", f"{top}|Invalid|{middle}"]
    index.write_bytes(INDEX)
    install(middle, where=saves / "addons")
    ids, rows, _ = run(home, 1, inspect=True)
    assert ids == [KIT, RIS] and rows == ["SUMMARY|1|0", f"{top}|Duplicate|{middle}"]

    # Inactive or absent copies don't hold working packs. Indirect copies do.
    install(custom)
    install(duplicate)
    select(copy, custom)
    assert run(home, 1) == {KIT, custom, duplicate}
    install(copy)
    ids, rows, _ = run(home, 1, inspect=True)
    assert ids == [KIT, copy] and rows == ["SUMMARY|1|0", f"{custom}|Conflict|{duplicate}"]
    assert run(home, 1, try_all=True) == {KIT, copy, custom, duplicate}
    # Apply build-specific fixes only to complete, mounted version pairs.
    select(bw, rhs)
    for key in (bw, rhs, "1337C0DE5DABBEEF"):
        install(key)
    revision(bw, "3.0.0")
    revision(rhs, "0.17.5335")
    ids, rows, patches = run(home, 1, inspect=True)
    assert not patches and rhs not in ids and "72EF9596CA7BD817" not in ids
    install("BADC0DEDABBEDA5E")
    ids, rows, patches = run(home, 1, inspect=True)
    assert patches == ["BWRHS"] and rhs in ids and "72EF9596CA7BD817" in ids
    revision(rhs, "0.17.5335 & echo BAD")
    revision(bw, "3.0.1")
    ids, rows, patches = run(home, 1, inspect=True)
    assert not patches and not status.exists()
    # Exercise status writing directly in a scratch profile, without Arma.
    env = dict(os.environ, USERPROFILE=str(home), SAVES=str(saves), PACKS=str(packs),
               CHOICES=str(choices), WORKSHOP=str(manifest), TESTED=str(ROOT / "Workshop/OmegaSets342.txt"))
    for key in ("CHECK", "PATROL", "ATLAS", "RECOVERY", "OMEGA_FILTER", "OMEGA_ALL"):
        env.pop(key, None)
    before = choices.read_bytes()
    result = subprocess.run(["powershell.exe", "-NoLogo", "-NoProfile", "-NonInteractive", "-File", str(RESOLVER)],
                            cwd=ROOT, env=env, text=True, capture_output=True, timeout=45, check=True)
    assert result.stdout.splitlines() == ["ADDONS=" + ",".join(ids)]
    assert status.read_text(encoding="ascii").splitlines() == rows and choices.read_bytes() == before


def test_presets(home):
    """Exercise real membership and dependency lists with empty local stand-ins."""
    games = home / "Documents/My Games"
    choices = games / "ArmaReforger-OmegaKit/profile/OmegaKitMods.txt"
    choices.parent.mkdir(parents=True)
    workshop = ROOT / "Workshop"
    shutil.copyfile(workshop / "OmegaWorkshop.txt", choices.with_name("OmegaWorkshop.txt"))
    rows = [row.split("|") for row in (workshop / "OmegaSets342.txt").read_text().splitlines()]
    catalog = {row[0] for row in rows}
    keys = set(catalog)
    for row in (workshop / "OmegaWorkshop.txt").read_text().splitlines():
        keys.update(row.split("|")[2].split())
    # Include transitive dependencies of the original catalog and DarcChopper.
    launcher = (ROOT / "Play Omega Kit.cmd").read_text()
    assert not re.search(r"(?im)^\s*choice\b", launcher), "Unexpected startup prompt"
    base = RESOLVER.read_text().split("$base = @'")[1].split("'@")[0]
    keys.update(re.findall(r'[A-F0-9]{16}', base))
    keys.add(CORE)
    for key in keys:
        folder = games / "ArmaReforger-OmegaKit-Packs/addons" / f"Mod_{key}"
        folder.mkdir(parents=True)
        (folder / "addon.gproj").write_text(f'GameProject {{\n GUID "{key}"\n}}\n', encoding="ascii")
        (folder / "resourceDatabase.rdb").write_bytes(INDEX)

    def verify(saved, expected, mode=1, **options):
        choices.write_text("".join(key + "\n" for key in sorted(saved)), encoding="ascii")
        original = choices.read_bytes()
        loaded = run(home, mode, **options)
        actual = loaded & catalog
        assert actual == expected, (expected - actual, actual - expected)
        assert choices.read_bytes() == original

    presets = {code: {key for key, flags, dep in rows if code in flags} for code in "MRVC"}
    for selected in presets.values():
        verify(selected, selected)
    maximum = presets["M"]
    for mode in (1, 2, 3):
        verify(catalog, maximum, mode)
    verify(catalog, set(), 4)
    gear = {key for key, flags, dep in rows if "G" in flags}
    for selected in presets.values():
        verify(selected, selected & gear, 5)
    # Without the B-2 conflict, gear-only mode can mount all four Redline vehicles.
    verify(catalog, gear, 5)
    verify({RIS, "6BB5803AA1E87B9F", "60CC94C046837439"}, {RIS}, 5)
    verify(set(), set(), 5)
    assert {code: len(items) for code, items in presets.items()} == {
        "M": 136, "R": 127, "V": 136, "C": 104,
    }
    # Normal launch uses the full saved Redline set after filtering retired packs.
    verify(presets["R"] | set(RETIRED), presets["R"])
    previous = choices.read_bytes()
    assert run(home, 5) & catalog == presets["R"] & gear
    assert run(home, 1) & catalog == presets["R"]
    assert choices.read_bytes() == previous
    verify(catalog, catalog, try_all=True)
    for extra in ("59B657D731E2A11D", "C0CD1A05D1E5A11E", "59D64ADD6FC59CBF"):
        verify(maximum | {extra}, maximum)
    bomber, jltv, arms = "6BB5803AA1E87B9F", "5C721177A220B42F", "629B2BA37EFFD577"
    verify({bomber, arms}, {arms})
    verify({bomber, arms, jltv}, {arms, jltv})


if __name__ == "__main__":
    if os.name != "nt":
        raise SystemExit("Run the launcher test on Windows.")
    with tempfile.TemporaryDirectory(prefix="Omega Kit launcher ") as folder:
        test_metadata(Path(folder) / "dependency checks")
        test(Path(folder))
        test_presets(Path(folder) / "preset checks")
    print("Saved pack selection and flight dependencies passed for direct launch and optional switches.")
