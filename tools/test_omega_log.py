"""Offline fixtures for the exit summary. No game process or player data."""
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

import omega_log


A = '1111111111111111'
B = '2222222222222222'
RID = 0xDEADBEEF00000123
SCRIPT = 'Scripts/Game/Foo.c'
RESOURCE = 'Prefabs/Car.et'


def index(folder, entries, version=7):
    folder.mkdir(parents=True, exist_ok=True)
    data = bytearray(struct.pack('<II', 1, 4) + b'abc\0' + struct.pack('<I', len(entries)))
    for name, rid in entries:
        token = name.encode() + b'\0'
        data += struct.pack('<I', len(token)) + token
        data += struct.pack('<IHQ', 6 if rid else 4, 0, rid)
        if version == 6:
            data += bytes(8)
        if rid:
            data += bytes(8)
    size = len(data) + 24
    header = b'FORM' + struct.pack('>I', size - 8) + b'RDBC' + struct.pack('<IQ', version, size)
    (folder / 'resourceDatabase.rdb').write_bytes(header + data)


class LogTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.home = Path(temp.name)
        self.game = self.home / 'Game'
        self.profile = self.home / 'Omega' / 'profile'
        self.packs = self.home / 'Omega-Packs' / 'addons'
        self.mounts = {A: 'ScriptOnly', B: 'Vehicle'}
        self.profile.mkdir(parents=True)
        index(self.packs / ('Scripts_' + A), [(SCRIPT, 0)], 6)
        index(self.packs / ('Vehicle_' + B), [(RESOURCE, RID)])

    def write_log(self, rows, session='12345', folder='logs_01'):
        path = self.profile.parent / 'logs' / folder / 'console.log'
        path.parent.mkdir(parents=True, exist_ok=True)
        lines = [f'ENGINE       : CLI Params: -profile "private" -omegaMemory {session}']
        lines.extend(rows)
        path.write_text(''.join('12:34:56.789  ' + line + '\n' for line in lines), encoding='utf8')

    def inspect(self, **kwargs):
        return omega_log.inspect_session(self.profile, self.game, '12345', self.mounts, **kwargs)

    def test_named_engine_settings_and_resource_summary(self):
        message = "Addon 'Vehicle' tries to modify non-moddable default settings module 'AudioSettings'"
        self.write_log(['ENGINE (E): ' + message, 'SCRIPT (E): ' + message])
        result = self.inspect()
        self.assertEqual(result['mods'][B]['errors'], 1)
        self.assertEqual(result['mods'][B]['examples'], ['Settings / AudioSettings'])
        self.assertEqual(result['inventory'][A]['scripts'], 1)
        self.assertEqual(result['inventory'][B]['prefabs'], 1)
        self.mounts[A] = self.mounts[B]
        result = self.inspect()
        self.assertEqual(result['ambiguous'], 1)
        self.assertFalse(result['mods'])

    def test_match_exact_session_and_script_only_mod(self):
        self.write_log(['SCRIPT (W): @"scripts\\Game\\Foo.c,6": private message'] * 2 +
                       [f'RESOURCES (E): @"{{{RID:016X}}}{RESOURCE}"',
                        'BACKEND (E): private connection detail',
                        'SCRIPT (W): @"Scripts/Other/Foo.c,1": same basename',
                        f'SCRIPT (E): mention {A} is not evidence',
                        'SCRIPT      : WARNING: ordinary message'])
        self.write_log(['SCRIPT (E): @"Scripts/Game/Foo.c,4": other run'], '123456', 'logs_02')
        result = self.inspect(packs_root=self.packs)
        self.assertTrue(result['found'])
        self.assertEqual((result['warnings'], result['errors'], result['ambiguous']), (3, 3, 0))
        self.assertEqual(result['mods'][A]['warnings'], 2)
        self.assertEqual(result['mods'][B]['errors'], 1)
        self.assertEqual([s.lower() for s in result['mods'][A]['examples']], ['foo.c'])
        self.assertNotIn('private', str(result))
        self.assertNotIn(str(self.home), str(result))

    def test_overrides_conflicting_guids_and_multiple_owners(self):
        self.write_log([f'RESOURCES (E): @"{{{RID + 1:016X}}}{RESOURCE}"',
                        f'SCRIPT (W): @"{SCRIPT},7" @"{{{RID:016X}}}{RESOURCE}"'])
        self.assertEqual(self.inspect()['ambiguous'], 2)
        index(self.game / 'addons' / 'data', [(SCRIPT, 0)])
        index(self.packs / ('Scripts_' + A), [(SCRIPT, 0), (RESOURCE, RID)])
        self.write_log([f'SCRIPT (W): @"{SCRIPT},3"',
                        f'RESOURCES (E): @"{{{RID:016X}}}{RESOURCE}"'])
        result = self.inspect()
        self.assertEqual(result['ambiguous'], 2)
        self.assertFalse(result['mods'])

    def test_never_read_log_paths_or_unloaded_indexes(self):
        outside = self.home / 'outside'
        index(outside, [('Scripts/Game/Outside.c', 0)])
        index(self.packs / 'Other_3333333333333333', [(SCRIPT, 0)])
        self.write_log([f'RESOURCES : ResourceDB: loading cache (id=0 name=Vehicle path={outside}/resourceDatabase.rdb)',
                        'SCRIPT (E): @"Scripts/Game/Outside.c,3"',
                        f'SCRIPT (W): @"{SCRIPT},6"'])
        original = Path.open
        opened = []

        def track(path, *args, **kwargs):
            opened.append(path)
            return original(path, *args, **kwargs)

        with patch.object(Path, 'open', track):
            result = self.inspect()
        self.assertFalse(any(outside in p.parents or p.parent.name.startswith('Other_') for p in opened))
        self.assertEqual(list(result['mods']), [A])

    def test_missing_session_or_invalid_index(self):
        self.assertFalse(self.inspect()['found'])
        self.write_log(['SCRIPT (W): -omegaMemory 12345'], '123450')
        self.assertFalse(self.inspect()['found'])
        self.write_log([f'SCRIPT (W): @"{SCRIPT},6"'])
        db = self.packs / ('Scripts_' + A) / 'resourceDatabase.rdb'
        db.write_bytes(b'FORM' + bytes(4) + b'RDBC')
        result = self.inspect()
        self.assertTrue(result['found'])
        self.assertEqual(result['warnings'], 1)
        self.assertFalse(result['mods'])


if __name__ == '__main__':
    unittest.main()
