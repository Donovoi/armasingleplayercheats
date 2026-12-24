"""Summarize one local Arma session by resource reference, never by fault."""
from collections import Counter
from itertools import islice
from pathlib import Path
import re
import stat
import struct


_MIB = 1024 * 1024
_LINE = 65536
_LEVEL = re.compile(rb'^\d\d:\d\d:\d\d\.\d+ +\w+ +\(([WE])\): *(.*)')
_SCRIPT = re.compile(rb'@"(Scripts[/\\][^"]{1,500}\.c),\d+"', re.I)
_RESOURCE = re.compile(rb"""["']\{([0-9A-Fa-f]{16})\}([^"']{1,512})["']""")
_GUID = re.compile(r'[A-F0-9]{16}')


def _local(path, directory=False):
    """Do not follow symlinks, Windows junctions or other reparse points."""
    try:
        info = path.lstat()
    except OSError:
        return False
    if getattr(info, 'st_file_attributes', 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT:
        return False
    return (stat.S_ISDIR if directory else stat.S_ISREG)(info.st_mode)


def _console(logs, session):
    if not re.fullmatch(r'[A-Za-z0-9_-]{1,64}', session) or not _local(logs, True):
        return
    marker = re.compile(rb'(?:^|\s)-omegaMemory +"?' + session.encode() + rb'"?(?=\s|$)')
    folders = sorted((p for p in islice(logs.iterdir(), 2048) if p.name.startswith('logs_')),
                     reverse=True)
    for folder in folders[:32]:
        log = folder / 'console.log'
        if not _local(folder, True) or not _local(log):
            continue
        try:
            with log.open('rb') as stream:
                for line in stream.read(_LINE).splitlines(keepends=True):
                    if b'ENGINE' in line and b'CLI Params:' in line:
                        if marker.search(line.partition(b'CLI Params:')[2]):
                            return log
                        break
        except OSError:
            continue


def _events(stream, result, mounts):
    # Only trust an engine diagnostic with an exact, unique mounted ID.
    names = {}
    for guid, name in mounts.items():
        names[name] = guid if name not in names else None
    settings = re.compile(rb"^Addon '([^']{1,112})' tries to modify non-moddable default settings module '([A-Za-z0-9_]{1,72})'")
    # Keep counts even after the distinct evidence limit. Never retain a message.
    events = Counter()
    remaining = 32 * _MIB
    continued = False
    while remaining:
        line = stream.readline(min(_LINE, remaining))
        if not line:
            break
        remaining -= len(line)
        skip, continued = continued, not line.endswith(b'\n')
        if skip or (continued and len(line) == _LINE):
            continue
        match = _LEVEL.match(line)
        if not match:
            continue
        level = 'warnings' if match[1] == b'W' else 'errors'
        result[level] += 1
        message = match[2]
        explicit = settings.match(message)
        if explicit and line.split()[1] == b'ENGINE':
            name = explicit[1].decode('utf-8', 'replace')
            if name in names:
                guid = names[name]
                if not guid:
                    result['ambiguous'] += 1
                    continue
                mod = result['mods'].setdefault(guid, dict(warnings=0, errors=0, examples=[]))
                mod[level] += 1
                label = 'Settings / ' + explicit[2].decode('ascii')
                if label not in mod['examples'] and len(mod['examples']) < 3:
                    mod['examples'].append(label)
            continue
        refs = [(path, None) for path in _SCRIPT.findall(message)]
        refs.extend((path, int(guid, 16)) for guid, path in _RESOURCE.findall(message))
        if not refs or len(refs) > 4:
            continue
        key = level, tuple((path.replace(b'\\', b'/').lower(), guid) for path, guid in refs)
        if key in events or len(events) < 4096:
            events[key] += 1
    return events


def _databases(game, packs_root, mounts):
    # Only enumerate known installation directories. No log-supplied path is opened.
    if _local(game, True) and _local(game / 'addons', True):
        for base in ('core', 'data'):
            folder = game / 'addons' / base
            if _local(folder, True):
                yield '', folder / 'resourceDatabase.rdb'  # exclude base-game overrides
    local = Path(__file__).resolve().parents[1] / 'Mods'
    internal = {name.casefold(): guid for guid, name in mounts.items()}
    for root in (local, packs_root):
        if not _local(root.parent, True) or not _local(root, True):
            continue
        for folder in islice(root.iterdir(), 1024):
            if root == local:
                owner = internal.get(folder.name.casefold())
            else:
                owner = folder.name.rpartition('_')[2].upper()
            if owner in mounts and _GUID.fullmatch(owner) and _local(folder, True):
                yield owner, folder / 'resourceDatabase.rdb'


def _index(db, wanted, counts=None):
    """Read only matching v6/v7 resource records, including zero-ID script paths."""
    if db[:4] != b'FORM' or db[8:12] != b'RDBC':
        return {}
    version, size, licenses = struct.unpack_from('<IQI', db, 12)
    if version not in (6, 7) or size != len(db) or licenses > 256:
        return {}
    pos = 28
    for _ in range(licenses):
        pos += 4 + struct.unpack_from('<I', db, pos)[0]
    count, = struct.unpack_from('<I', db, pos)
    pos += 4
    found = {}
    for _ in range(count):
        length, = struct.unpack_from('<I', db, pos)
        pos += 4
        end = pos + length
        if not 1 <= length <= 4096 or end > size or db[end - 1] != 0:
            return {}
        flags, rid = struct.unpack_from('<I2xQ', db, end)
        path = db[pos:end - 1].replace(b'\\', b'/').lower()
        if counts is not None:
            if path.endswith(b'.c') and path.startswith(b'scripts/'):
                counts['scripts'] += 1
            elif path.endswith(b'.et'):
                counts['prefabs'] += 1
            elif path.endswith(b'.ent'):
                counts['worlds'] += 1
        if path in wanted:
            found[path] = rid
        # v6 stores an extra timestamp/size pair for files. Both versions
        # store a pair for metadata when present.
        pos = end + 14
        if version == 6 and flags & 4:
            pos += 8
        if flags & 2:
            pos += 8
    if pos != size:
        return {}
    if counts is not None:
        counts['indexed'] = True
    return found


def _owners(databases, wanted, inventory):
    owners = {}
    budget = 64 * _MIB
    for owner, path in databases:
        if not _local(path):
            continue
        try:
            size = path.stat().st_size
            if size > min(24 * _MIB, budget):
                return {}  # incomplete lookup cannot establish unique ownership
            budget -= size
            with path.open('rb') as stream:
                counts = dict(scripts=0, prefabs=0, worlds=0) if owner else None
                matches = _index(stream.read(size), wanted, counts)
                if counts and counts.pop('indexed', False):
                    inventory[owner] = counts
        except (OSError, struct.error):
            continue
        for key, rid in matches.items():
            # A shared path is ambiguous even when the game prefers one override.
            owners[key] = None if key in owners else (owner, rid)
    return owners


def inspect_session(profile: Path, game: Path, session: str, mounts: dict[str, str],
                    *, packs_root: Path | None = None) -> dict:
    """Return aggregate console counts and unique loaded-mod references only."""
    result = dict(mods={}, inventory={}, warnings=0, errors=0, ambiguous=0, found=False)
    if packs_root is None:
        packs_root = profile.parent.with_name(profile.parent.name + '-Packs') / 'addons'
    try:
        log = _console(profile.parent / 'logs', str(session))
        events = {}
        if log:
            with log.open('rb') as stream:
                events = _events(stream, result, mounts)
            result['found'] = True
        wanted = {path for _, refs in events for path, _ in refs}
        owners = _owners(_databases(game, packs_root, mounts), wanted, result['inventory'])
    except OSError:
        return result
    for (level, refs), count in events.items():
        candidates = set()
        for path, rid in refs:
            if path not in owners:
                continue
            entry = owners[path]
            if entry is None or (rid is not None and rid != entry[1]):
                candidates.add(None)
            else:
                candidates.add(entry[0])
        if None in candidates or len(candidates) > 1:
            result['ambiguous'] += count
        elif candidates and '' not in candidates:
            owner = candidates.pop()
            mod = result['mods'].setdefault(owner, dict(warnings=0, errors=0, examples=[]))
            mod[level] += count
            for path, _ in refs:
                if path not in owners or len(mod['examples']) >= 3:
                    continue
                label = path.rsplit(b'/', 1)[-1].decode('ascii', 'replace')[:72]
                if re.fullmatch(r'[\w .()+-]+', label) and label not in mod['examples']:
                    mod['examples'].append(label)
    return result
