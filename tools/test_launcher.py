"""Exercise each Windows launcher choice without opening Arma or accessing a player's saves."""
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
KIT = "72EF9596CA7BD813"
FLIGHT = "72EF9596CA7BD819"
ATLAS = "72EF9596CA7BD821"
ACM = "6A213917891BFA8E"
RIS = "5ABD0CB57F7E9EB1"
BARRETT = "5AC2954C784671B3"
PATCH = "72EF9596CA7BD818"


def run(home, mode):
    result = subprocess.run(
        [os.environ["COMSPEC"], "/d", "/c", "call", "Play Omega Kit.cmd", "--check", str(mode)],
        cwd=ROOT, env=dict(os.environ, USERPROFILE=str(home)),
        capture_output=True, text=True, timeout=45, check=True,
    )
    values = dict(line.split("=", 1) for line in result.stdout.splitlines() if "=" in line)
    ids = values["ADDONS"].split(",")
    assert len(ids) == len(set(ids)), ids
    assert ("-omegaSkywatch " in values["EXTRA"]) == (mode != 1)
    assert ("-omegaAtlas 1" in values["EXTRA"]) == (mode == 3)
    return set(ids)


def test(home):
    games = home / "Documents/My Games"
    choices = games / "ArmaReforger-OmegaKit/profile/OmegaKitMods.txt"
    choices.parent.mkdir(parents=True)
    for key in (ACM, "6A1502DE87DE7924", "6A391ACE98228BA0", RIS, BARRETT):
        folder = games / "ArmaReforger-OmegaKit-Packs/addons" / f"Pack_{key}"
        folder.mkdir(parents=True)
        (folder / "test.gproj").touch()
        (folder / "resourceDatabase.rdb").touch()
    assert run(home, 1) == {KIT}
    assert run(home, 2) == {KIT, ACM, FLIGHT}
    assert not choices.exists()
    for enabled in ([], [RIS, BARRETT], [ACM, RIS, BARRETT]):
        choices.write_text("".join(key + "\n" for key in enabled), encoding="ascii")
        original = choices.read_bytes()
        expected = {KIT, *enabled}
        if BARRETT in enabled:
            expected.add(PATCH)
        if ACM in enabled:
            expected.add(FLIGHT)
        assert run(home, 1) == expected
        assert run(home, 2) == expected | {ACM, FLIGHT}
        assert run(home, 3) == expected | {ACM, FLIGHT, ATLAS}
        assert choices.read_bytes() == original


if __name__ == "__main__":
    if os.name != "nt":
        raise SystemExit("Run the launcher test on Windows.")
    with tempfile.TemporaryDirectory(prefix="Omega Kit launcher ") as folder:
        test(Path(folder))
    print("Saved pack selection and flight dependencies passed for all launcher choices.")
