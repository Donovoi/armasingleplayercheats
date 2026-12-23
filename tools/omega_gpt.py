"""Optional solo squad companion. No screen capture or input automation.

The watcher requires a fresh request and a matching live mission before a
model call, charged against the user's signed-in ChatGPT/Codex allowance.
The prompt carries eight bounded gameplay numbers. A reply is one of five
fixed action IDs or zero for unavailable. The game owns the AI and all orders.
"""
import argparse
import ctypes
import json
import os
from pathlib import Path
import re
import stat
import subprocess
import tempfile
import time

REQUEST = "OmegaGPTRequest.txt"
REPLY = "OmegaGPTReply.txt"
LIVE = "OmegaGPTLive.txt"
LIMIT = 2_147_483_647
# Version, session, step, side, squad size, player and threat distances (metres),
# player aboard, player in sight, newly injured members, previous action.
BOUNDS = ((1, 1), (1, LIMIT), (1, LIMIT), (0, 1), (1, 4096), (-1, 100000),
          (-1, 100000), (0, 1), (0, 1), (0, 10000), (0, 5))
FIELDS = ("enemyTeam", "squadSize", "playerDistance", "threatDistance",
          "playerInVehicle", "playerVisible", "newInjuries", "previousAction")
ACTIONS = (1, 2, 3, 4, 5)
SCHEMA = {"type": "object", "additionalProperties": False, "required": ["action"],
          "properties": {"action": {"type": "integer", "enum": list(ACTIONS)}}}
INTERVAL = 20
TIMEOUT = 32
LIVE_TTL_NS = 5_000_000_000  # written once a second while an order is pending
REQUEST_TTL_NS = 45_000_000_000  # match the game-side timeout
PROMPT = (
    "Choose a high-level NPC squad order for this private Arma Reforger game. "
    "Use only this game state. No tools. 1 advance to player, 2 hold, 3 flank left, "
    "4 flank right, 5 fall back. A friendly team (enemyTeam=0) protects and regroups "
    "with the player. A hostile team (enemyTeam=1) opposes the player. Distances "
    "are game metres, -1 means unknown. Flags are 0 or 1. previousAction=0 means "
    "none. Avoid needless switching. Return only the required action JSON.\n"
)
DISABLED = (
    "shell_tool", "unified_exec", "shell_snapshot", "hooks", "apps", "plugins",
    "memories", "multi_agent", "multi_agent_v2", "goals", "computer_use",
    "browser_use", "browser_use_external", "in_app_browser", "image_generation",
    "view_image", "code_mode", "code_mode_host", "workspace_dependencies",
)


def parse_request(raw):
    if len(raw) > 150:
        return None
    raw = raw.removeprefix(b"\xef\xbb\xbf")
    if not re.fullmatch(rb"-?[0-9]{1,10}(?:\|-?[0-9]{1,10}){10}(?:\r?\n)?", raw):
        return None
    values = tuple(int(x) for x in raw.split(b"|"))
    if all(lo <= n <= hi for n, (lo, hi) in zip(values, BOUNDS)):
        return values
    return None


def parse_action(raw):
    # Strictly reject duplicate keys, booleans, decimals, strings and any extra text.
    match = re.fullmatch(rb'\s*\{\s*"action"\s*:\s*([1-5])\s*\}\s*', raw)
    return int(match[1]) if match else 0


def read_fresh(path, start_ns, ttl_ns, limit):
    try:
        st = path.lstat()
        if not stat.S_ISREG(st.st_mode) or getattr(st, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT:
            return None
        now = time.time_ns()
        if st.st_size > limit or not max(start_ns, now - ttl_ns) <= st.st_mtime_ns <= now:
            return None
        with path.open("rb") as stream:
            raw = stream.read(limit + 1)
            return raw if len(raw) == st.st_size else None
    except OSError:
        return None


def fresh(path, start_ns):
    return parse_request(read_fresh(path, start_ns, REQUEST_TTL_NS, 150) or b"")


def pending(profile, start_ns, request, live):
    # Arma truncates the heartbeat before rewriting it. Give a partial write
    # one short retry, rechecking both the game process and the exact order.
    expected = f"1|{request[1]}".encode("ascii")
    for attempt in range(2):
        if not live() or fresh(profile / REQUEST, start_ns) != request:
            return False
        raw = read_fresh(profile / LIVE, start_ns, LIVE_TTL_NS, 14)
        if raw in (expected + b"\n", expected + b"\r\n"):
            return live()
        if attempt == 0:
            time.sleep(0.05)
    return False


def write_reply(profile, request, action, active=None):
    if type(action) is not int or action not in ACTIONS:
        action = 0
    data = f"1|{request[1]}|{request[2]}|{action}\n"
    with tempfile.NamedTemporaryFile(dir=profile, delete=False) as f:
        tmp = Path(f.name)
        f.write(data.encode("ascii"))
    try:
        if active is None or active():
            os.replace(tmp, profile / REPLY)
    finally:
        tmp.unlink(missing_ok=True)


def desktop_cli():
    """Resolve the installed OpenAI MSIX app, never an exe in the mod directory."""
    import winreg
    parent = Path(os.environ["PROGRAMFILES"]) / "WindowsApps"
    key = r"Software\Classes\Local Settings\Software\Microsoft\Windows\CurrentVersion\AppModel\Repository\Packages"
    with winreg.OpenKey(winreg.HKEY_CURRENT_USER, key) as packages:
        names = (winreg.EnumKey(packages, i) for i in range(winreg.QueryInfoKey(packages)[0]))
        versions = {}
        for name in names:
            found = re.fullmatch(r"OpenAI\.Codex_(\d+\.\d+\.\d+\.\d+)_(?:x64|arm64)__2p2nqsd0c76g0", name)
            if found:
                path = parent / name / "app/resources/codex.exe"
                if path.is_file():
                    versions[tuple(map(int, found[1].split(".")))] = path
    return versions[max(versions)] if versions else None


def environment(tmp):
    # No inherited provider keys, app-server pipes, developer settings or proxy URLs.
    keys = ("USERPROFILE", "LOCALAPPDATA", "APPDATA", "SYSTEMDRIVE", "SYSTEMROOT",
            "WINDIR", "PROGRAMFILES", "PROGRAMDATA", "COMMONPROGRAMFILES", "PROGRAMFILES(X86)")
    env = {k: os.environ[k] for k in keys if k in os.environ}
    env.update(PATH=str(Path(env["SYSTEMROOT"]) / "System32"), TMP=str(tmp), TEMP=str(tmp))
    return env


def choose(obs, active):
    try:
        cli = desktop_cli()
        if cli is None or not active():
            return 0
        with tempfile.TemporaryDirectory(prefix="OmegaSquad-") as folder:
            tmp = Path(folder)
            options = dict(cwd=folder, env=environment(tmp),
                           creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
            check = subprocess.run([cli, "login", "status"], stdin=subprocess.DEVNULL,
                                   capture_output=True, timeout=4, **options)
            if check.returncode or (check.stdout + check.stderr).strip() != b"Logged in using ChatGPT":
                return 0
            schema = tmp / "schema.json"
            schema.write_text(json.dumps(SCHEMA), encoding="ascii")
            output = tmp / "order.json"
            args = [cli, "exec", "--ephemeral", "--ignore-user-config", "--skip-git-repo-check",
                    "--sandbox", "read-only", "--web-search", "disabled", "--no-read-memories",
                    "--no-subagents", "--effort", "low", "--color", "never",
                    "--output-schema", schema, "--output-last-message", output]
            for name in DISABLED:
                args.extend(["--disable", name])
            args.append("-")
            prompt = PROMPT + json.dumps(dict(zip(FIELDS, obs[3:])), separators=(",", ":"))
            if not active():
                return 0
            with subprocess.Popen(args, stdin=subprocess.PIPE, stdout=subprocess.DEVNULL,
                                  stderr=subprocess.DEVNULL, **options) as proc:
                try:
                    if not active():
                        return 0
                    proc.stdin.write(prompt.encode("ascii"))
                    proc.stdin.close()
                    deadline = time.monotonic() + TIMEOUT
                    while proc.poll() is None:
                        if time.monotonic() >= deadline or not active():
                            return 0
                        time.sleep(0.25)
                finally:
                    if proc.poll() is None:
                        proc.kill()
            if proc.returncode or not active() or output.is_symlink():
                return 0
            with output.open("rb") as f:
                raw = f.read(129)
            return parse_action(raw) if len(raw) <= 128 else 0
    except (OSError, KeyError, subprocess.SubprocessError):
        return 0


def watch(profile, start_ns, live, decide=choose):
    path = profile / REQUEST
    seen = {}
    ready_at = 0
    while live():
        # Never queue a snapshot across the cooldown. A withdrawn request
        # disappears immediately and the next decision sees only current data.
        request = fresh(path, start_ns)
        if request and request[2] > seen.get(request[1], 0) and time.monotonic() >= ready_at:
            def active():
                return pending(profile, start_ns, request, live)

            if active():
                seen[request[1]] = request[2]
                ready_at = time.monotonic() + INTERVAL
                action = decide(request, active)
                for _ in range(3):
                    if not active():
                        break
                    try:
                        write_reply(profile, request, action, active)
                        break
                    except OSError:  # Arma can briefly hold the file open.
                        time.sleep(0.1)
        if live():
            time.sleep(0.25)


def find_game():
    system = Path(os.environ["SYSTEMROOT"]) / "System32"
    image = "ArmaReforgerSteam.exe"
    result = subprocess.run(
        [system / "tasklist.exe", "/FI", "IMAGENAME eq " + image, "/FO", "CSV", "/NH"],
        stdin=subprocess.DEVNULL, capture_output=True, timeout=5,
        creationflags=subprocess.CREATE_NO_WINDOW,
    )
    match = re.search(rb'^"ArmaReforgerSteam\.exe","([0-9]+)",', result.stdout, re.I | re.M)
    return int(match[1]) if match else None


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--watch", action="store_true", required=True)
    parser.add_argument("--profile", type=Path, required=True)
    opts = parser.parse_args()
    if os.name != "nt" or not opts.profile.is_absolute():
        parser.error("This launcher requires Windows and an absolute Arma profile path.")
    start_ns = time.time_ns()
    deadline = time.monotonic() + 90
    while time.monotonic() < deadline:
        pid = find_game()
        if pid:
            break
        time.sleep(2)
    else:
        return

    # Bind to one game instance. WaitForSingleObject detects exit even if the OS
    # reuses the PID. A named mutex prevents two watchers spending the same quota.
    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel.OpenProcess.restype = kernel.CreateMutexW.restype = ctypes.c_void_p
    kernel.CreateMutexW.argtypes = ctypes.c_void_p, ctypes.c_int, ctypes.c_wchar_p
    game = ctypes.c_void_p(kernel.OpenProcess(0x100000, False, pid))  # SYNCHRONIZE only
    if not game:
        return
    name = f"Local\\OmegaGPT-{pid}"
    mutex = ctypes.c_void_p(kernel.CreateMutexW(None, False, name))
    try:
        if mutex and ctypes.get_last_error() != 183:  # ERROR_ALREADY_EXISTS
            watch(opts.profile, start_ns, lambda: kernel.WaitForSingleObject(game, 0) == 258)
    finally:
        if mutex:
            kernel.CloseHandle(mutex)
        kernel.CloseHandle(game)


if __name__ == "__main__":
    try:
        main()
    except (OSError, subprocess.SubprocessError):
        pass  # Missing game, profile or CLI must never interrupt solo play.
