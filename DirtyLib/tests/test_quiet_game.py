"""Regression checks for native probes. No game or graphical desktop required."""
import os
from pathlib import Path
import subprocess
import tempfile
import tomllib
import unittest
from unittest.mock import Mock, patch

if __package__:
    from . import quiet_game
else:
    import quiet_game


class QuietLaunch(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve()
        self.stage = self.root / "game"
        self.env = {"APPDATA": str(self.root / "roaming")}
        self.real = self.root / "player"
        environ = patch.dict(os.environ, APPDATA=str(self.real))
        environ.start()
        self.addCleanup(environ.stop)

    def test_profiles_and_relaunch(self):
        player = self.real / "Dirt Town/123/settings.machine.toml"
        player.parent.mkdir(parents=True)
        player.write_text("fullscreen = true\n")
        staged = self.stage / "out/home/456/settings.machine.toml"
        staged.parent.mkdir(parents=True)
        staged.write_text("width = 900\nfullscreen = true\nmusic = 0.750\n[camera_distance]\ntractor = 2\n")
        for _ in range(2):
            quiet_game._windowed_profiles(self.stage, self.env)
        for home in (self.stage / "out/home", self.root / "roaming/Dirt Town"):
            for name in ("local", "0", "123", "456"):
                settings = tomllib.loads((home / name / "settings.machine.toml").read_text())
                self.assertIs(settings["fullscreen"], False)
                self.assertEqual(settings["music"], 0)
        self.assertEqual(tomllib.loads(staged.read_text()),
                         {"width": 900, "fullscreen": False, "music": 0.0, "camera_distance": {"tractor": 2}})
        self.assertEqual(player.read_text(), "fullscreen = true\n")

    def test_refuse_live_paths(self):
        with self.assertRaises(ValueError):
            quiet_game._windowed_profiles(self.stage, os.environ)
        with self.assertRaises(ValueError):
            quiet_game._windowed_profiles(self.root / "steamapps/common/Dirt Town", self.env)

    @unittest.skipUnless(os.name == "nt", "Windows startup flags")
    def test_no_activation(self):
        with patch.object(subprocess, "Popen") as popen, patch.object(quiet_game.threading, "Thread") as thread:
            child = quiet_game.launch_game(self.stage, self.env)
        args, kwargs = popen.call_args
        self.assertEqual(args[0], [self.stage / "dirttown.exe"])
        self.assertEqual(kwargs["startupinfo"].wShowWindow, 7)
        self.assertTrue(kwargs["startupinfo"].dwFlags & subprocess.STARTF_USESHOWWINDOW)
        self.assertEqual(kwargs["env"]["SDL_WINDOW_ACTIVATE_WHEN_SHOWN"], "0")
        self.assertEqual(kwargs["env"]["SDL_WINDOW_ACTIVATE_WHEN_RAISED"], "0")
        self.assertNotIn("SDL_WINDOW_ACTIVATE_WHEN_SHOWN", self.env)
        self.assertEqual(thread.call_args.kwargs["args"], (child,))
        thread.return_value.start.assert_called_once()

    def test_only_minimize_visible_child_once(self):
        child = Mock(pid=321)
        child.poll.return_value = None
        with patch.object(quiet_game.ctypes, "windll", create=True) as dll:
            api = dll.user32
            api.FindWindowExW.side_effect = [10, 11, 12]
            def owner(hwnd, ptr):
                ptr._obj.value = 999 if hwnd == 10 else child.pid
            api.GetWindowThreadProcessId.side_effect = owner
            api.IsWindowVisible.side_effect = lambda hwnd: hwnd != 11
            api.IsIconic.return_value = False
            quiet_game._minimize_on_show(child)
            api.ShowWindow.assert_called_once_with(12, quiet_game.SW_FORCEMINIMIZE)


if __name__ == "__main__":
    unittest.main()
