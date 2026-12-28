"""Verify world selection and the Eyes button using the foreground game window."""

from __future__ import annotations

import argparse
import ctypes
from ctypes import wintypes
from pathlib import Path
import time

from test_unified_overhaul_acceptance import _http_json, _post_command
from test_variant_c_sidebar import _capture_client_screenshot, _find_devil_window, _rect_center


def check_first_person(port: int, screenshot_dir: Path | None) -> None:
    base_url = f"http://127.0.0.1:{port}"
    user32 = ctypes.windll.user32
    user32.SetProcessDPIAware()
    window = _find_devil_window(user32)
    bounds, origin, previous_cursor = wintypes.RECT(), wintypes.POINT(), wintypes.POINT()
    assert user32.GetClientRect(window, ctypes.byref(bounds))
    assert user32.ClientToScreen(window, ctypes.byref(origin))
    assert user32.GetCursorPos(ctypes.byref(previous_cursor))

    def state() -> dict:
        return _http_json("GET", f"{base_url}/api/state")[1]

    def command(text: str) -> None:
        response = _post_command(base_url, text)
        assert response["ok"], response["output"]

    def move(x: float, y: float) -> None:
        assert user32.GetForegroundWindow() == window, "Game lost focus"
        assert user32.SetCursorPos(origin.x + round(x), origin.y + round(y))
        time.sleep(0.08)

    def click() -> None:
        user32.mouse_event(2, 0, 0, 0, 0)
        time.sleep(0.05)
        user32.mouse_event(4, 0, 0, 0, 0)
        time.sleep(0.13)

    def key(code: int, duration: float) -> None:
        user32.keybd_event(code, 0, 0, 0)
        try:
            time.sleep(duration)
        finally:
            user32.keybd_event(code, 0, 2, 0)
        time.sleep(0.12)

    def screenshot(name: str) -> None:
        if screenshot_dir is not None:
            _capture_client_screenshot(
                user32, window, origin.x, origin.y, bounds.right, bounds.bottom, screenshot_dir / f"{name}.png",
            )

    original = state()
    assert not original["creatureView"] and original["heldCrewId"] == 0
    try:
        command("speed 0")
        candidates = state()["creatures"]
        target = None
        for creature in candidates:
            if "screenX" not in creature:
                continue
            for dy in (0, -16, 16):
                move(creature["screenX"], creature["screenY"] + dy)
                if state()["hoveredTile"]["unitId"] == creature["id"]:
                    target = creature["id"]
                    break
            if target is not None:
                break
        assert target is not None, "No visible creature to select"
        user32.keybd_event(0x10, 0x2A, 0, 0)
        try:
            time.sleep(0.12)
            click()
        finally:
            user32.keybd_event(0x10, 0x2A, 2, 0)
        selected = state()
        assert (selected["selectedCrewId"], selected["heldCrewId"]) == (target, 0), (
            selected["selectedCrewId"], selected["heldCrewId"],
        )
        screenshot("crew-eyes-panel")
        move(*_rect_center(selected["uiLayout"]["crewEyesRect"]))
        click()
        controlled = state()
        assert controlled["creatureView"] and controlled["controlledCrewId"] == target
        assert controlled["uiLayout"]["topBarRect"]["w"] == 0, "RTS rail still shown in creature view"
        screenshot("crew-first-person")
        for _ in range(4):
            user32.mouse_event(1, 96, 48, 0, 0)
            time.sleep(0.06)
        looked = state()
        yaw_delta = (looked["creatureViewYaw"] - controlled["creatureViewYaw"] + 180) % 360 - 180
        assert abs(yaw_delta) > 0.1, f"Horizontal mouse input yielded {yaw_delta} degrees"
        assert abs(looked["creatureViewPitch"] - controlled["creatureViewPitch"]) > 0.1, (
            "Vertical mouse input did not tilt the camera"
        )

        command("speed 1")
        old_creature = next(c for c in controlled["creatures"] if c["id"] == target)
        origin_tile = (old_creature["tileX"], old_creature["tileY"])
        for direction in ("W", "S", "A", "D"):
            key(ord(direction), 0.65)
            crew = next(c for c in state()["creatures"] if c["id"] == target)
            if (crew["tileX"], crew["tileY"]) != origin_tile:
                break
        else:
            raise AssertionError("The controlled creature never moved to a neighboring tile")

        key(0x1B, 0.08)
        strategy = state()
        assert not strategy["creatureView"] and strategy["controlledCrewId"] == 0
        assert strategy["uiLayout"]["topBarRect"]["w"] > 0
        print(f"Selected crew {target}, entered through Eyes, looked with the mouse, moved with WASD, and returned with Escape.")
    finally:
        if state().get("creatureView"):
            key(0x1B, 0.08)
        command(f"speed {original['speedMultiplier']}")
        user32.SetCursorPos(previous_cursor.x, previous_cursor.y)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", type=int)
    parser.add_argument("--screenshot-dir", type=Path)
    options = parser.parse_args()
    check_first_person(options.port, options.screenshot_dir)
