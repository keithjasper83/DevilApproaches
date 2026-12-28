"""Exercise native Options controls in an isolated Windows game at 1600×900.

The test display must fit a 1280×720 window and expose its native fullscreen mode.
Run with the standalone development game in the foreground.
"""

from __future__ import annotations

import argparse
import ctypes
from ctypes import wintypes
from pathlib import Path
import time

from test_unified_overhaul_acceptance import _http_json, _post_command
from test_variant_c_sidebar import _capture_client_screenshot, _find_devil_window


def check_display_options(
    port: int,
    screenshot_dir: Path | None = None,
    native_size: tuple[int, int] | None = None,
    check_monitor_switch: bool = False,
) -> None:
    base_url = f"http://127.0.0.1:{port}"
    user32 = ctypes.windll.user32
    user32.SetProcessDPIAware()
    user32.MonitorFromWindow.argtypes = (wintypes.HWND, wintypes.DWORD)
    user32.MonitorFromWindow.restype = wintypes.HANDLE
    window = _find_devil_window(user32)
    previous_cursor = wintypes.POINT()
    assert user32.GetCursorPos(ctypes.byref(previous_cursor))

    def layout() -> dict:
        return _http_json("GET", f"{base_url}/api/state")[1]["uiLayout"]

    def command(text: str) -> None:
        response = _post_command(base_url, text)
        assert response["ok"], response["output"]

    def origin() -> wintypes.POINT:
        point = wintypes.POINT()
        assert user32.ClientToScreen(window, ctypes.byref(point))
        return point

    def click_modal(x_fraction: float, y_fraction: float) -> None:
        assert user32.GetForegroundWindow() == window, "Game lost focus"
        rect = layout()["optionsRect"]
        assert rect["w"] > 0 and rect["h"] > 0, "Options is closed"
        point = origin()
        user32.SetCursorPos(
            point.x + round(rect["x"] + rect["w"] * x_fraction),
            point.y + round(rect["y"] + rect["h"] * y_fraction),
        )
        time.sleep(0.10)
        user32.mouse_event(2, 0, 0, 0, 0)
        time.sleep(0.05)
        user32.mouse_event(4, 0, 0, 0, 0)
        time.sleep(0.16)

    def key(code: int) -> None:
        user32.keybd_event(code, 0, 0, 0)
        time.sleep(0.05)
        user32.keybd_event(code, 0, 2, 0)
        time.sleep(0.12)

    def wait_for_size(width: int, height: int, timeout: float = 7.0) -> None:
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            current = layout()
            if (current["viewportWidth"], current["viewportHeight"]) == (width, height):
                return
            time.sleep(0.15)
        raise AssertionError(f"Viewport did not reach {width}×{height}: {layout()}")

    def has_window_border() -> bool:
        return bool(user32.GetWindowLongW(window, -16) & 0x00C00000)  # WS_CAPTION

    def current_monitor() -> int:
        return user32.MonitorFromWindow(window, 2)  # MONITOR_DEFAULTTONEAREST

    def choose_display_row(row: float, *keys: int) -> None:
        click_modal(0.8, row)
        for code in keys:
            key(code)
        key(0x0D)

    def capture(name: str) -> None:
        if screenshot_dir is not None:
            point = origin()
            rect = wintypes.RECT()
            assert user32.GetClientRect(window, ctypes.byref(rect))
            _capture_client_screenshot(
                user32, window, point.x, point.y, rect.right, rect.bottom, screenshot_dir / f"{name}.png",
            )

    def preview_smaller_window() -> None:
        choose_display_row(0.662, 0x24)  # Home selects the smallest window preset.
        assert (layout()["viewportWidth"], layout()["viewportHeight"]) == (1600, 900), "Selection applied before Apply"
        click_modal(0.8, 0.737)
        wait_for_size(1280, 720)

    wait_for_size(1600, 900)
    assert has_window_border(), "Test requires a windowed launch"
    try:
        command("options open")
        time.sleep(0.25)
        fps_was_on = layout()["fpsCounterRect"]["w"] > 0
        click_modal(0.8, 0.821)
        assert (layout()["fpsCounterRect"]["w"] > 0) != fps_was_on, "FPS Counter did not toggle"
        if fps_was_on:
            click_modal(0.8, 0.821)
        capture("display-options")

        preview_smaller_window()
        capture("display-resolution-preview")
        click_modal(0.88, 0.737)  # Revert
        wait_for_size(1600, 900)

        preview_smaller_window()
        wait_for_size(1600, 900, timeout=19.0)  # No input during confirmation.

        choose_display_row(0.597, 0x24, 0x28)  # Fullscreen is the second mode.
        click_modal(0.8, 0.737)
        time.sleep(1.0)
        assert not has_window_border(), "Fullscreen preview did not remove window chrome"
        if native_size is not None:
            wait_for_size(*native_size)
        click_modal(0.72, 0.737)  # Keep
        capture("display-fullscreen")

        choose_display_row(0.597, 0x24)  # Windowed is the first mode.
        click_modal(0.8, 0.737)
        wait_for_size(1600, 900)
        assert has_window_border(), "Windowed preview did not restore window chrome"
        click_modal(0.72, 0.737)  # Keep

        if check_monitor_switch:
            assert user32.GetSystemMetrics(80) > 1, "Monitor switching requires two connected displays"
            original_monitor = current_monitor()
            choose_display_row(0.533, 0x24)
            click_modal(0.8, 0.737)
            if current_monitor() == original_monitor:
                choose_display_row(0.533, 0x23)
                click_modal(0.8, 0.737)
            assert current_monitor() != original_monitor, "Monitor-only preview did not move the window"
            wait_for_size(1600, 900)
            capture("display-other-monitor")
            click_modal(0.88, 0.737)
            assert current_monitor() == original_monitor, "Revert did not put the window back on the original monitor"
            print("Monitor-only preview and rollback passed.")

        command("options close")
        time.sleep(0.25)
        current = layout()
        fps = current["fpsCounterRect"]
        minimap = current["minimapRect"]
        assert fps["w"] > 0, "FPS counter disappeared after closing Options"
        assert fps["x"] >= minimap["x"] + minimap["w"] and abs(fps["y"] - minimap["y"]) < 2, (
            "FPS counter is missing from beside the minimap"
        )
        capture("display-fps-hud")
        print("Display Options passed: manual revert, timeout, fullscreen and windowed previews, and FPS HUD.")
    finally:
        command("options close")
        user32.SetCursorPos(previous_cursor.x, previous_cursor.y)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", type=int)
    parser.add_argument("--screenshot-dir", type=Path)
    parser.add_argument("--native-size", type=int, nargs=2, metavar=("WIDTH", "HEIGHT"))
    parser.add_argument("--check-monitor-switch", action="store_true")
    args = parser.parse_args()
    check_display_options(
        args.port, args.screenshot_dir, tuple(args.native_size) if args.native_size else None,
        args.check_monitor_switch,
    )
