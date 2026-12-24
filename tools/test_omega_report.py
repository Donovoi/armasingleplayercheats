"""Run with python -B tools/test_omega_report.py. No game or profile needed."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from omega_report import OUTPUT, parse, update


SESSION = '123456789'
A, B, C, D = ('A'*16, 'B'*16, 'C'*16, 'D'*16)
HEADER = (f'OKF1|{SESSION}|100-1|Island.ent\n'
          f'M|{A}|Pack|A</script><img src=x>\nM|{B}|Beta|Beta\n'
          f'M|{C}|OmegaKit|Kit\nC|{B}\n')
TASK = f'T|{A}|2|1|85|check|Example\n'
ROW = f'W|2|2001|80|54|34|123|3|150|-40|Field|Rifle.et|{A},{A},{D}|4980|90|0|9|6|1\n'


class ReportTests(unittest.TestCase):
    def test_valid_session_and_loaded_mods(self):
        self.assertIsNone(parse(HEADER + ROW, 'incorrect', set()))
        self.assertIsNone(parse(HEADER + TASK + ROW[:36], SESSION, set()))
        run, world, rows, mods, mounts = parse(HEADER + TASK + ROW, SESSION, {A})
        self.assertEqual((run, world), ('100-1', 'Island.ent'))
        self.assertEqual(mounts, {A:'Pack', B:'Beta', C:'OmegaKit'})
        self.assertEqual(rows[0]['mods'], [A])
        self.assertEqual(rows[0]['z'], -40)
        self.assertEqual((mods[A]['windows'], mods[A]['drops'], mods[A]['worst']), (1,1,123))
        self.assertEqual([mods[g]['role'] for g in (A,B,C)], ['Selected','Dependency / other','Kit'])
        self.assertTrue(mods[B]['player'])
        self.assertEqual(mods[B]['windows'], 0)

    def test_jobs_stay_in_their_window(self):
        bad = ROW.replace('2001','9300')
        next_row = ROW.replace('W|2|','W|4|').replace('|1\n','|0\n')
        data = HEADER + TASK + bad + ROW + TASK + next_row + TASK
        _, _, rows, mods, _ = parse(data, SESSION, set())
        self.assertEqual(len(rows), 2)
        self.assertEqual(rows[0]['tasks'], {})
        self.assertEqual(rows[1]['tasks'][A]['item'], 'Example')
        self.assertEqual([mods[A][k] for k in ('peak','sample','checks','previews','drops')], [85,1,2,1,1])

    def test_limits(self):
        _, _, rows, mods, _ = parse(HEADER + ROW*3610, SESSION, set())
        self.assertEqual(len(rows), 3600)
        self.assertEqual(mods[A]['windows'], 3600)

    def test_offline_and_rotation(self):
        with TemporaryDirectory() as tmp:
            profile = Path(tmp)/'profile'
            profile.mkdir()
            trace = profile/'OmegaFrames.txt'
            report = profile/OUTPUT
            old = profile/'OmegaPerformancePrevious.html'
            trace.write_text(HEADER + TASK + ROW, encoding='utf-8')
            stamp = update(profile, Path(tmp), SESSION)
            self.assertEqual(update(profile, Path(tmp), SESSION, stamp), stamp)
            self.assertFalse(old.exists())
            self.assertEqual(update(profile, Path(tmp), '000000000', stamp), stamp)
            html = report.read_text('utf-8')
            self.assertNotIn('<img src=x>', html)
            data = json.loads(html.split('id="data">')[1].split('</script>')[0])
            self.assertEqual(data['mods'][0]['name'], 'A</script><img src=x>')
            self.assertFalse(data['finished'])
            trace.write_text(HEADER.replace('100-1','101-2') + ROW, encoding='utf-8')
            stamp = update(profile, Path(tmp), SESSION, stamp)
            self.assertEqual(old.read_text('utf-8'), html)
            self.assertTrue(update(profile, Path(tmp), SESSION, stamp, True)[2])
            self.assertEqual(old.read_text('utf-8'), html)
            self.assertIn('"finished":true', report.read_text('utf-8'))
            self.assertFalse(list(profile.glob('*.tmp')))


if __name__ == '__main__':
    unittest.main()
