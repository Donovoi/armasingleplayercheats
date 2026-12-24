"""Exercise direct startup and optional Windows launcher switches without opening Arma or accessing a player's saves."""
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
KIT = "72EF9596CA7BD813"
FLIGHT = "72EF9596CA7BD819"
ATLAS = "72EF9596CA7BD821"
ACM = "6A213917891BFA8E"
DRIFTUSY = "6F35B2C0C0F35B01"
RESCUE = "72EF9596CA7BD828"
RIS = "5ABD0CB57F7E9EB1"
BARRETT = "5AC2954C784671B3"
PATCH = "72EF9596CA7BD818"
DARC = "689EDED542F881AF"
CORE = "631EE12D448D7FCC"
BRIDGE = "72EF9596CA7BD829"
MATTOCK = "5B3ED33ADA805340"


def run(home, mode, root=ROOT, *, try_all=False):
    switches = {1: [], 2: ["--skywatch"], 3: ["--atlas"], 4: ["--recover"], 5: ["--gear"]}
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
    if mode == 5:
        assert values["EXTRA"] == "-omegaPackFilter G"
    elif mode in (1, 4):
        assert values["EXTRA"] == ""
    else:
        assert "-omegaPackFilter" not in values["EXTRA"]
    return set(ids)


def test(home):
    games = home / "Documents/My Games"
    choices = games / "ArmaReforger-OmegaKit/profile/OmegaKitMods.txt"
    choices.parent.mkdir(parents=True)
    def install(key):
        folder = games / "ArmaReforger-OmegaKit-Packs/addons" / f"Pack_{key}"
        folder.mkdir(parents=True)
        (folder / "addon.gproj").write_text(f'GameProject {{\n GUID "{key}"\n}}\n', encoding="ascii")
        (folder / "resourceDatabase.rdb").touch()
        return folder

    for key in (ACM, DRIFTUSY, "6A1502DE87DE7924", "6A391ACE98228BA0", RIS, BARRETT):
        install(key)
    assert run(home, 1) == {KIT}
    assert run(home, 2) == {KIT, ACM, FLIGHT}
    assert not choices.exists()
    for enabled in ([], [RIS, BARRETT], [ACM, RIS, BARRETT], [DRIFTUSY], [DRIFTUSY, ACM]):
        choices.write_text("".join(key + "\n" for key in enabled), encoding="ascii")
        original = choices.read_bytes()
        expected = {KIT, *enabled}
        if BARRETT in enabled:
            expected.add(PATCH)
        if ACM in enabled:
            expected.add(FLIGHT)
        rescue = {RESCUE} if DRIFTUSY in enabled else set()
        if ACM in enabled:
            expected |= rescue
        assert run(home, 1) == expected
        assert run(home, 2) == expected | {ACM, FLIGHT} | rescue
        assert run(home, 3) == expected | {ACM, FLIGHT, ATLAS} | rescue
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
               "632C2B734029A75B", "6088438E8ED8BB2A")
    for key in retired:
        install(key)
    manifest.write_text("".join(f"{key}|Old title||Misc\n" for key in retired)
                        + f"{other}|Needs retired winter terrain|{retired[-1]}|Misc\n", encoding="ascii")
    choices.write_text("\n".join([RIS, other, *retired]) + "\n", encoding="ascii")
    original = choices.read_bytes()
    assert run(home, 1) == run(home, 1, try_all=True) == {KIT, RIS}
    assert choices.read_bytes() == original


def test_presets(home):
    """Exercise real membership and dependency lists with empty local stand-ins."""
    games = home / "Documents/My Games"
    choices = games / "ArmaReforger-OmegaKit/profile/OmegaKitMods.txt"
    choices.parent.mkdir(parents=True)
    workshop = ROOT / "Workshop"
    shutil.copyfile(workshop / "OmegaWorkshop.txt", choices.with_name("OmegaWorkshop.txt"))
    rows = [row.split("|") for row in (workshop / "OmegaSets340.txt").read_text().splitlines()]
    catalog = {row[0] for row in rows}
    keys = set(catalog)
    for row in (workshop / "OmegaWorkshop.txt").read_text().splitlines():
        keys.update(row.split("|")[2].split())
    # Include transitive dependencies of the original catalog and DarcChopper.
    launcher = (ROOT / "Play Omega Kit.cmd").read_text()
    assert not re.search(r"(?im)^\s*choice\b", launcher), "Unexpected startup prompt"
    for line in launcher.splitlines():
        if 'set "NEED=' in line:
            keys.update(re.findall(r'[A-F0-9]{16}', line))
    keys.add(CORE)
    for key in keys:
        folder = games / "ArmaReforger-OmegaKit-Packs/addons" / f"Mod_{key}"
        folder.mkdir(parents=True)
        (folder / "addon.gproj").write_text(f'GameProject {{\n GUID "{key}"\n}}\n', encoding="ascii")
        (folder / "resourceDatabase.rdb").touch()

    def verify(saved, expected, mode=1, **options):
        choices.write_text("".join(key + "\n" for key in sorted(saved)), encoding="ascii")
        original = choices.read_bytes()
        loaded = run(home, mode, **options)
        actual = loaded & catalog
        assert actual == expected, (expected - actual, actual - expected)
        assert choices.read_bytes() == original

    presets = {code: {key for key, flags, dep in rows if code in flags} for code in "MRBVC"}
    for selected in presets.values():
        verify(selected, selected)
    maximum = presets["M"]
    for mode in (1, 2, 3):
        verify(catalog, maximum, mode)
    verify(catalog, set(), 4)
    gear = {key for key, flags, dep in rows if "G" in flags}
    for selected in presets.values():
        verify(selected, selected & gear, 5)
    verify(catalog, maximum & gear, 5)
    verify({RIS, "6BB5803AA1E87B9F", "60CC94C046837439"}, {RIS, "6BB5803AA1E87B9F"}, 5)
    verify(set(), set(), 5)
    assert {code: len(items) for code, items in presets.items()} == {
        "M": 143, "R": 129, "B": 135, "V": 140, "C": 106,
    }
    # Normal launch uses the full saved B-2 set after filtering retired packs.
    verify(presets["B"], presets["B"])
    previous = choices.read_bytes()
    assert run(home, 5) & catalog == presets["B"] & gear
    assert run(home, 1) & catalog == presets["B"]
    assert choices.read_bytes() == previous
    verify(catalog, catalog, try_all=True)
    for extra in ("59B657D731E2A11D", "C0CD1A05D1E5A11E", "59D64ADD6FC59CBF"):
        verify(maximum | {extra}, maximum)
    bomber, jltv, arms = "6BB5803AA1E87B9F", "5C721177A220B42F", "629B2BA37EFFD577"
    verify({bomber, arms}, {bomber, arms})
    verify({bomber, arms, jltv}, {arms, jltv})


if __name__ == "__main__":
    if os.name != "nt":
        raise SystemExit("Run the launcher test on Windows.")
    with tempfile.TemporaryDirectory(prefix="Omega Kit launcher ") as folder:
        test(Path(folder))
        test_presets(Path(folder) / "preset checks")
    print("Saved pack selection and flight dependencies passed for direct launch and optional switches.")
