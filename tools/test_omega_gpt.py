"""Offline checks. These tests never start the game or send a model request."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import threading
import time
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parent))
import omega_gpt as gpt

RAW = b"1|9991234|1|0|2|250|-1|0|0|0|0"
OBS = (1, 9991234, 1, 0, 2, 250, -1, 0, 0, 0, 0)


class TestCompanion(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.profile = Path(folder.name)
        self.request = self.profile / gpt.REQUEST
        self.reply = self.profile / gpt.REPLY
        self.heartbeat = self.profile / gpt.LIVE

    def test_numeric_game_requests_only(self):
        self.assertEqual(gpt.parse_request(RAW), OBS)
        self.assertEqual(gpt.parse_request(b"\xef\xbb\xbf" + RAW + b"\r\n"), OBS)
        for bad in (RAW + b"|0", RAW + b"\nmore", RAW + b" " * 151, b"2" + RAW[1:],
                    b"1|0|1|0|2|250|-1|0|0|0|0", RAW.replace(b"-1", b"-2"),
                    RAW.replace(b"250", b"100001"), RAW[:-1] + b"6", RAW + b"&"):
            self.assertIsNone(gpt.parse_request(bad), bad)

    def test_only_single_integer_orders(self):
        for action in gpt.ACTIONS:
            self.assertEqual(gpt.parse_action(json.dumps({"action": action}).encode()), action)
        for bad in (b'{"action": 0}', b'{"action": 6}', b'{"action": true}',
                    b'{"action": "1"}', b'{"action": 1.0}', b'{"action": 2,"action":3}',
                    b'{"action": 3,"text":"abc"}', b'{"action": 5} noise'):
            self.assertEqual(gpt.parse_action(bad), 0, bad)

    def test_atomic_reply_and_error_code(self):
        self.reply.write_bytes(b"old")
        gpt.write_reply(self.profile, OBS, 3)
        self.assertEqual(self.reply.read_bytes(), b"1|9991234|1|3\n")
        gpt.write_reply(self.profile, OBS, True)
        self.assertEqual(self.reply.read_bytes(), b"1|9991234|1|0\n")
        self.assertEqual(list(self.profile.iterdir()), [self.reply])

    def test_stale_and_incomplete(self):
        self.request.write_bytes(RAW)
        previous = self.request.stat().st_mtime_ns
        self.assertIsNone(gpt.fresh(self.request, previous + 1))
        expired = time.time_ns() - gpt.REQUEST_TTL_NS - 1_000_000_000
        os.utime(self.request, ns=(expired, expired))
        self.assertIsNone(gpt.fresh(self.request, 0))
        self.request.write_bytes(RAW[:-1])
        self.assertIsNone(gpt.fresh(self.request, 0))

    def test_fresh_live_token_required(self):
        self.request.write_bytes(RAW)

        def active(start=0):
            return gpt.pending(self.profile, start, OBS, lambda: True)

        with patch.object(gpt.time, "sleep"):
            self.assertFalse(active())
            for invalid in (b"", b"2|9991234\n", b"1|9991235\n", b"1|9991234", b"1|9991234\n\n"):
                self.heartbeat.write_bytes(invalid)
                self.assertFalse(active(), invalid)
            for valid in (b"1|9991234\n", b"1|9991234\r\n"):
                self.heartbeat.write_bytes(valid)
                self.assertTrue(active())
            now = time.time_ns()
            for offset in (-6, 60, -2):
                timestamp = now + offset * 1_000_000_000
                os.utime(self.heartbeat, ns=(timestamp, timestamp))
                self.assertFalse(active(now - 1_000_000_000 if offset == -2 else 0))

        self.heartbeat.write_bytes(b"")
        with patch.object(gpt.time, "sleep", lambda _: self.heartbeat.write_bytes(b"1|9991234\n")):
            self.assertTrue(active())

    def test_no_decision_after_mission_stops(self):
        self.request.write_bytes(RAW)
        self.heartbeat.write_bytes(b"1|9991234\n")
        stale = time.time_ns() - 6_000_000_000
        os.utime(self.heartbeat, ns=(stale, stale))
        clock = 0

        def tick(dt):
            nonlocal clock
            clock += dt

        with patch.object(gpt.time, "sleep", tick):
            gpt.watch(self.profile, 0, lambda: clock < 1, lambda *_: self.fail("stale mission"))
        self.assertFalse(self.reply.exists())

    def test_mission_ends_during_decision(self):
        self.reply.write_bytes(b"old")
        for cause in ("removed", "expired", "superseded"):
            self.request.write_bytes(RAW)
            self.heartbeat.write_bytes(b"1|9991234\n")
            decisions = []
            game_open = True

            def decide(obs, active):
                decisions.append(obs)
                if cause == "removed":
                    self.heartbeat.unlink()
                elif cause == "expired":
                    expired = time.time_ns() - 6_000_000_000
                    os.utime(self.heartbeat, ns=(expired, expired))
                else:
                    self.request.write_bytes(RAW.replace(b"|1|0|2", b"|2|0|2"))
                self.assertTrue(game_open)
                self.assertFalse(active())
                return 3

            def tick(dt):
                nonlocal game_open
                if dt >= 0.25:
                    game_open = False

            with patch.object(gpt.time, "sleep", tick):
                gpt.watch(self.profile, 0, lambda: game_open, decide)
            self.assertEqual(decisions, [OBS])
            self.assertEqual(self.reply.read_bytes(), b"old")
        gpt.write_reply(self.profile, OBS, 3, lambda: False)
        self.assertEqual(self.reply.read_bytes(), b"old")

    def test_withdrawn_during_cooldown(self):
        self.heartbeat.write_bytes(b"1|9991234\n")
        for lifetime in (1, 25):
            self.request.write_bytes(RAW)
            clock = 0
            decisions = []

            def tick(dt):
                nonlocal clock
                clock += dt
                if clock == 0.25:
                    self.request.write_bytes(RAW.replace(b"|1|0|2", b"|2|0|2"))
                elif clock == 0.75:
                    self.request.unlink()

            with patch.object(gpt.time, "monotonic", lambda: clock), patch.object(gpt.time, "sleep", tick):
                gpt.watch(self.profile, 0, lambda: clock < lifetime, lambda obs, active: decisions.append(obs))
            self.assertEqual(clock, lifetime)
            self.assertEqual(decisions, [OBS])

    def test_cooldown_replays_and_exit(self):
        self.heartbeat.write_bytes(b"1|9991234\n")
        self.request.write_bytes(RAW)
        decisions = []
        clock = 0

        def tick(dt):
            nonlocal clock
            clock += dt
            if clock == 1:
                self.request.write_bytes(RAW.replace(b"|1|0|2", b"|2|0|2"))
            if clock == 22:
                self.request.write_bytes(RAW)  # old transaction

        def decide(obs, active):
            self.assertTrue(active())
            decisions.append((clock, obs[2]))
            return 3

        with patch.object(gpt.time, "monotonic", lambda: clock), patch.object(gpt.time, "sleep", tick):
            gpt.watch(self.profile, 0, lambda: clock < 65, decide)
        self.assertEqual(decisions, [(0, 1), (20, 2)])
        self.assertEqual(self.reply.read_bytes(), b"1|9991234|2|3\n")

    def test_cancelled_request_never_applied(self):
        self.heartbeat.write_bytes(b"1|9991234\n")
        self.request.write_bytes(RAW)

        def decide(obs, active):
            self.request.unlink()
            self.assertFalse(active())
            return 5

        with patch.object(gpt.time, "sleep"):
            gpt.watch(self.profile, 0, self.request.exists, decide)
        self.assertFalse(self.reply.exists())

    @patch.object(gpt, "desktop_cli", return_value=Path("codex.exe"))
    @patch.dict(os.environ, {"SYSTEMROOT": "C:\\Windows", "OPENAI_API_KEY": "fake"})
    @patch.object(gpt.subprocess, "run")
    @patch.object(gpt.subprocess, "Popen")
    def test_cli_bounds(self, popen, login, _cli):
        login.return_value = subprocess.CompletedProcess([], 0, b"", b"Logged in using ChatGPT\n")
        proc = popen.return_value.__enter__.return_value
        proc.returncode = 0
        proc.poll.return_value = 0
        schema = []

        def finish(raw):
            args = popen.call_args.args[0]
            folder = Path(popen.call_args.kwargs["cwd"])
            self.assertEqual([p.name for p in folder.iterdir()], ["schema.json"])
            schema.append(json.loads((folder / "schema.json").read_bytes()))
            Path(args[args.index("--output-last-message") + 1]).write_bytes(b'{"action":4}')

        proc.stdin.write.side_effect = finish
        self.assertEqual(gpt.choose(OBS, lambda: True), 4)
        args, opts = popen.call_args.args[0], popen.call_args.kwargs
        self.assertEqual(schema, [gpt.SCHEMA])
        self.assertNotIn("OPENAI_API_KEY", opts["env"])
        self.assertFalse(Path(opts["cwd"]).exists())
        self.assertFalse(opts.get("shell", False))
        self.assertEqual(opts["stderr"], subprocess.DEVNULL)
        self.assertEqual(args[args.index("--sandbox") + 1], "read-only")
        self.assertEqual(args[args.index("--web-search") + 1], "disabled")
        for flag in ("--ephemeral", "--ignore-user-config", "--no-subagents",
                     "--no-read-memories", "shell_tool", "apps", "plugins", "hooks"):
            self.assertIn(flag, args)
        prompt = proc.stdin.write.call_args.args[0].decode("ascii")
        self.assertNotIn("9991234", prompt)
        self.assertEqual(json.loads(prompt.splitlines()[-1]), dict(zip(gpt.FIELDS, OBS[3:])))

        proc.poll.return_value = None
        with patch.object(gpt, "TIMEOUT", 0):
            self.assertEqual(gpt.choose(OBS, lambda: True), 0)
        proc.kill.assert_called_once()
        popen.reset_mock()
        activity = iter((True, False))  # game exits during the local sign-in check
        self.assertEqual(gpt.choose(OBS, lambda: next(activity)), 0)
        popen.assert_not_called()
        login.return_value = subprocess.CompletedProcess([], 0, b"", b"Other login")
        self.assertEqual(gpt.choose(OBS, lambda: True), 0)
        popen.assert_not_called()

    @unittest.skipUnless(os.name == "nt", "Windows process lifetime test")
    def test_game_exit_kills_inflight_process(self):
        spawn = subprocess.Popen
        models = []
        game = spawn([sys.executable, "-I", "-B", "-c", "import time; time.sleep(8)"],
                     cwd=self.profile, creationflags=subprocess.CREATE_NO_WINDOW,
                     stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        watch = gpt.watch

        def begin(profile, started, live):
            time.sleep(0.02)
            self.heartbeat.write_bytes(b"1|9991234\n")
            self.request.write_bytes(RAW)
            watch(profile, started, live)

        def fake_model(args, **options):
            script = "import sys,time; sys.stdin.read(); time.sleep(8)"
            model = spawn([sys.executable, "-I", "-B", "-c", script], **options)
            models.append(model)
            timer = threading.Timer(0.2, game.terminate)
            timer.start()
            self.addCleanup(timer.cancel)
            return model

        login = subprocess.CompletedProcess([], 0, b"Logged in using ChatGPT\n", b"")
        start = time.monotonic()
        try:
            with patch.object(gpt, "find_game", return_value=game.pid), \
                 patch.object(gpt, "watch", side_effect=begin), \
                 patch.object(gpt, "desktop_cli", return_value=Path("fake.exe")), \
                 patch.object(gpt.subprocess, "run", return_value=login), \
                 patch.object(gpt.subprocess, "Popen", side_effect=fake_model), \
                 patch.object(sys, "argv", ["script", "--watch", "--profile", str(self.profile)]):
                gpt.main()
            self.assertLess(time.monotonic() - start, 3)
            self.assertIsNotNone(game.poll())
            self.assertEqual(len(models), 1)
            self.assertIsNotNone(models[0].poll())
            self.assertNotEqual(models[0].returncode, 0)
            self.assertFalse(self.reply.exists())
        finally:
            for proc in [game, *models]:
                if proc.poll() is None:
                    proc.kill()
                proc.wait()

    @unittest.skipUnless(os.name == "nt", "Windows process lifetime test")
    def test_windows_watch_lifetime(self):
        with patch.object(gpt, "find_game", return_value=os.getpid()), \
             patch.object(gpt, "watch") as watch, \
             patch.object(sys, "argv", ["script", "--watch", "--profile", str(self.profile)]):
            def check(profile, started, live):
                self.assertTrue(live())
                self.assertLessEqual(started, time.time_ns())
                gpt.main()  # a duplicate instance must exit before entering watch
            watch.side_effect = check
            gpt.main()
            watch.assert_called_once()


if __name__ == "__main__":
    unittest.main()
