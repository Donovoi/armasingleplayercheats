"""Create an offline local report from completed Omega frame windows."""
import argparse
import ctypes
from ctypes import wintypes
from datetime import datetime, timezone
import os
from pathlib import Path
import re
import sys
import tempfile

# -I ignores user site packages and the current directory.
sys.path.insert(0, str(Path(__file__).resolve().parent))
from omega_dashboard import render
from omega_log import inspect_session

GUID = re.compile(r'[A-F0-9]{16}')
FIELDS = 't ms frames fps p95 worst slow x z context asset mods private kit gpu sim render drop'.split()
OUTPUT = 'OmegaPerformance.html'


def parse(text, session, selected):
    lines = text.splitlines()
    if not lines:
        return None
    header = lines[0].split('|')
    if len(header) != 4 or header[:2] != ['OKF1', session]:
        return None
    _, _, run, world = header
    if not re.fullmatch(r'[0-9-]{1,32}', run):
        return None
    mods, mounts, rows, pending = {}, {}, [], {}
    for line in lines[1:]:
        cells = line.split('|')
        if len(cells) == 4 and cells[0] == 'M' and not rows and len(mods) < 1024:
            _, guid, code, name = cells
            if not GUID.fullmatch(guid):
                continue
            role = 'Loaded'
            if guid in selected:
                role = 'Selected'
            elif code.startswith('Omega'):
                role = 'Kit'
            elif selected:
                role = 'Dependency / other'
            mounts[guid] = code
            mods[guid] = dict(id=guid, name=name or code or guid, role=role, windows=0, drops=0,
                              worst=0, warnings=0, errors=0, examples=[], checks=0,
                              previews=0, peak=-1, sample=-1)
        if len(cells) == 2 and cells[0] == 'C':
            for guid in cells[1].split(','):
                if guid in mods:
                    mods[guid]['player'] = True
        if len(cells) == 7 and cells[0] == 'T' and cells[1] in mods:
            _, guid, checks, previews, elapsed, kind, item = cells
            if kind in ('check', 'preview') and all(re.fullmatch('[0-9]{1,5}', n)
                                                    for n in (checks, previews, elapsed)):
                pending[guid] = dict(checks=int(checks), previews=int(previews),
                                     peak=int(elapsed), kind=kind, item=item)
        if cells[0] != 'W':
            continue
        tasks, pending = pending, {}
        if len(cells) != 19 or len(rows) >= 3600:
            continue
        row = dict(zip(FIELDS, cells[1:]))
        try:
            for key in FIELDS[:9] + FIELDS[12:]:
                row[key] = int(row[key])
        except ValueError:
            continue
        if not (0 < row['ms'] <= 8000 and 0 < row['frames'] <= 2048 and
                0 <= row['slow'] <= row['frames'] and 0 <= row['p95'] <= row['worst'] <= 5000
                and row['drop'] in (0, 1) and 0 <= row['fps'] <= 10000):
            continue
        row['drop'] = bool(row['drop'])
        row['mods'] = list(dict.fromkeys(g for g in row['mods'].split(',') if g in mods))
        row['tasks'] = tasks
        for guid, job in tasks.items():
            entry = mods[guid]
            entry['checks'] += job['checks']
            entry['previews'] += job['previews']
            if job['peak'] > entry['peak']:
                entry.update(peak=job['peak'], sample=len(rows))
        rows.append(row)
        for guid in row['mods']:
            entry = mods[guid]
            entry['windows'] += 1
            entry['drops'] += int(row['drop'])
            entry['worst'] = max(entry['worst'], row['worst'])
    if not rows:
        return None
    return run, world, rows, mods, mounts


def read(path, size):
    with path.open('rb') as f:
        return f.read(size).decode('utf-8-sig', errors='replace')


def selection(profile):
    try:
        return set(read(profile / 'OmegaKitMods.txt', 65536).splitlines())
    except OSError:
        return set()


def update(profile, game, session, previous=None, finished=False, packs_root=None, choices=None):
    source = profile / 'OmegaFrames.txt'
    if not source.exists():
        return previous
    if choices is None:
        choices = selection(profile)
    parsed = parse(read(source, 12 << 20), session, choices)
    if not parsed:
        return previous
    run, world, rows, mods, mounts = parsed
    stamp = (run, rows[-1]['t'], finished)
    if stamp == previous:
        return previous
    log = dict(found=False, warnings=0, errors=0, ambiguous=0)
    # Only parse resource databases once the game has released the CPU.
    if finished:
        log = inspect_session(profile, game, session, mounts, packs_root=packs_root)
        for guid, counts in log.pop('inventory').items():
            if guid in mods:
                mods[guid]['inventory'] = counts
        for guid, evidence in log.pop('mods').items():
            if guid in mods:
                mods[guid].update(evidence)
    html = render(dict(world=world, updated=datetime.now(timezone.utc).strftime('%Y-%m-%d %H:%M UTC'),
                       finished=finished, rows=rows, mods=list(mods.values()), log=log))
    target = profile / OUTPUT
    with tempfile.NamedTemporaryFile('w', encoding='utf-8', dir=profile, delete=False,
                                     prefix='OmegaPerformance-', suffix='.tmp') as f:
        pending = Path(f.name)
        f.write(html)
    try:
        if target.exists() and (not previous or previous[0] != run):
            os.replace(target, profile / 'OmegaPerformancePrevious.html')
        os.replace(pending, target)
    finally:
        pending.unlink(missing_ok=True)
    return stamp


def watch(pid, profile, game, session):
    # Wait on the exact process handle. No calls into Arma and no active polling loop.
    kernel = ctypes.WinDLL('kernel32', use_last_error=True)
    kernel.OpenProcess.argtypes = (wintypes.DWORD, wintypes.BOOL, wintypes.DWORD)
    kernel.OpenProcess.restype = wintypes.HANDLE
    kernel.WaitForSingleObject.argtypes = (wintypes.HANDLE, wintypes.DWORD)
    kernel.WaitForSingleObject.restype = wintypes.DWORD
    kernel.CloseHandle.argtypes = (wintypes.HANDLE,)
    handle = kernel.OpenProcess(0x100000, False, pid)  # SYNCHRONIZE
    if not handle:
        return
    # In-game changes to pack choices take effect only on the next launch.
    choices = selection(profile)
    last = None
    packs_root = Path(os.environ['PACKS']) if os.environ.get('PACKS') else None
    try:
        while True:
            result = kernel.WaitForSingleObject(handle, 30000 if last else 5000)
            if result not in (0, 258):
                return
            try:
                last = update(profile, game, session, last, finished=result == 0,
                              packs_root=packs_root, choices=choices)
            except OSError:
                pass  # A file can briefly be open exclusively during a write.
            if result == 0:
                return
    finally:
        kernel.CloseHandle(handle)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('pid', type=int)
    parser.add_argument('profile', type=Path)
    parser.add_argument('game', type=Path)
    parser.add_argument('session')
    args = parser.parse_args()
    if re.fullmatch(r'[0-9]{8,16}', args.session):
        watch(args.pid, args.profile, args.game, args.session)
