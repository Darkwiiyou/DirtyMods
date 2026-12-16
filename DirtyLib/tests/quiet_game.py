"""Start a disposable Dirt Town test copy without taking desktop focus."""
import ctypes
from ctypes import wintypes
import os
from pathlib import Path
import re
import subprocess
import threading
import time


SW_SHOWMINNOACTIVE = 7
SW_FORCEMINIMIZE = 11


def _windowed_profiles(stage, env):
    roaming = Path(env["APPDATA"]).resolve()
    player = Path(os.environ["APPDATA"]).resolve() / "Dirt Town"
    steam_install = stage.parent.name.lower() == "common" and stage.parent.parent.name.lower() == "steamapps"
    if steam_install or roaming == player.parent or roaming.is_relative_to(player) or stage.is_relative_to(player):
        raise ValueError("Game tests need a disposable game and APPDATA")

    # Steam can select a numbered home even when a test only provisioned local.
    # Never copy the player's settings or saves.
    homes = (stage / "out/home", roaming / "Dirt Town")
    users = {"local", "0"}
    for root in (*homes, player):
        users.update(p.name for p in root.glob("*") if p.name.isdecimal() and p.is_dir())
    if os.name == "nt":
        # A first-time player may have no Dirt Town directory yet.
        import winreg
        try:
            with winreg.OpenKey(winreg.HKEY_CURRENT_USER, r"Software\Valve\Steam\ActiveProcess") as key:
                active, kind = winreg.QueryValueEx(key, "ActiveUser")
                if kind == winreg.REG_DWORD:
                    users.add(str(active))
        except OSError:
            pass  # Offline or no Steam client.
    for root in homes:
        for user in users:
            path = root / user / "settings.machine.toml"
            if not path.resolve().is_relative_to(stage if root == homes[0] else roaming):
                raise ValueError(f"Settings outside test copy: {path}")
            path.parent.mkdir(parents=True, exist_ok=True)
            settings = path.read_text(encoding="utf-8-sig") if path.exists() else ""
            # A relaunch may already have machine settings and nested TOML tables.
            settings = re.sub(r"(?m)^[ \t]*(?:fullscreen|music)[ \t]*=.*\n?", "", settings)
            path.write_text("fullscreen = false\nmusic = 0.000\n" + settings, encoding="utf-8")


def _game_window(pid):
    """Find only the visible SDL window of this child, ignoring hidden fixtures."""
    user32 = ctypes.windll.user32
    find = user32.FindWindowExW
    find.argtypes = (wintypes.HWND, wintypes.HWND, wintypes.LPCWSTR, wintypes.LPCWSTR)
    find.restype = wintypes.HWND
    user32.GetWindowThreadProcessId.argtypes = (wintypes.HWND, ctypes.POINTER(wintypes.DWORD))
    user32.IsWindowVisible.argtypes = (wintypes.HWND,)
    owner = wintypes.DWORD()
    hwnd = None
    while hwnd := find(None, hwnd, "SDL_app", None):
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(owner))
        if owner.value == pid and user32.IsWindowVisible(hwnd):
            return hwnd
    return None


def _minimize_on_show(process):
    # SDL can explicitly show the window again after Windows honors STARTUPINFO.
    # Stop once minimized so an interactive test can be restored by the user.
    user32 = ctypes.windll.user32
    user32.IsIconic.argtypes = (wintypes.HWND,)
    user32.ShowWindow.argtypes = (wintypes.HWND, ctypes.c_int)
    while process.poll() is None:
        hwnd = _game_window(process.pid)
        if hwnd:
            if not user32.IsIconic(hwnd):
                # The SDL thread may still be initializing graphics and unable
                # to process an asynchronous minimize request for several frames.
                user32.ShowWindow(hwnd, SW_FORCEMINIMIZE)
            return
        time.sleep(0.01)


def launch_game(stage, env, *, stdout=None, stderr=None):
    """Return a normal Popen so each probe retains its timeout and cleanup."""
    stage = Path(stage).resolve()
    _windowed_profiles(stage, env)
    startup = subprocess.STARTUPINFO()
    startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    startup.wShowWindow = SW_SHOWMINNOACTIVE
    child_env = dict(env, SDL_WINDOW_ACTIVATE_WHEN_SHOWN="0", SDL_WINDOW_ACTIVATE_WHEN_RAISED="0")
    process = subprocess.Popen([stage / "dirttown.exe"], cwd=stage, env=child_env,
                               startupinfo=startup, creationflags=subprocess.CREATE_NO_WINDOW,
                               stdout=stdout, stderr=stderr)
    threading.Thread(target=_minimize_on_show, args=(process,), daemon=True).start()
    return process
