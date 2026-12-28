"""Verify the 3D tile highlight in a foreground Windows game."""

from __future__ import annotations

import argparse
import ctypes
from ctypes import wintypes
from pathlib import Path
import time

from test_unified_overhaul_acceptance import _http_json, _post_command
from test_variant_c_sidebar import _capture_client_screenshot, _find_devil_window, _rect_center


def check_hover(port: int, screenshot_dir: Path | None) -> None:
    base_url = f"http://127.0.0.1:{port}"
    user32 = ctypes.windll.user32
    user32.SetProcessDPIAware()
    window = _find_devil_window(user32)
    bounds, origin, previous_cursor = wintypes.RECT(), wintypes.POINT(), wintypes.POINT()
    assert user32.GetClientRect(window, ctypes.byref(bounds))
    assert user32.ClientToScreen(window, ctypes.byref(origin))
    assert user32.GetCursorPos(ctypes.byref(previous_cursor))
    width, height = bounds.right, bounds.bottom

    def state() -> dict:
        return _http_json("GET", f"{base_url}/api/state")[1]

    def move(x: int, y: int) -> dict:
        assert user32.GetForegroundWindow() == window, "Game lost focus"
        assert user32.SetCursorPos(origin.x + x, origin.y + y)
        time.sleep(0.07)
        return state()["hoveredTile"]

    def screenshot(name: str) -> None:
        if screenshot_dir is not None:
            _capture_client_screenshot(
                user32, window, origin.x, origin.y, width, height, screenshot_dir / f"{name}.png",
            )

    def assert_highlight(hover: dict) -> None:
        assert hover["hasTile"] and hover["highlighted"], f"No highlight on hovered terrain: {hover}"
        assert (hover["x"], hover["y"]) == (hover["highlightX"], hover["highlightY"]), (
            f"Highlight does not follow the hovered tile: {hover}"
        )

    try:
        initial = state()
        assert not initial["optionsOpen"], "Close Options before starting the terrain hover check"
        candidates = [
            (round(width * x / 100), round(height * y / 100))
            for y in range(30, 70, 3)
            for x in range(31, 65, 3)
        ]
        candidates.sort(key=lambda point: abs(point[0] - width / 2) + abs(point[1] - height / 2))
        floor = None
        wall = None
        for x, y in candidates:
            hover = move(x, y)
            if not hover["hasTile"]:
                continue
            assert_highlight(hover)
            if (
                floor is None
                and hover["ownedWalkable"]
                and hover["highlightZ"] < 50
                and hover["unitId"] == 0
                and hover["summary"].endswith("Room: None")
            ):
                assert hover["highlightWallFaces"] == 0, f"Floor has vertical highlight faces: {hover}"
                floor = (x, y, hover)
                screenshot("hover-owned-floor")
            if wall is None and hover["highlightWallFaces"] > 0 and hover["unitId"] == 0:
                assert hover["highlightZ"] > 150 and hover["highlightWallFaces"] <= 2, hover
                wall = hover
                screenshot("hover-wall-faces")
            if floor and wall:
                break
        assert floor and wall, "No owned floor and exposed wall face pair found in the playfield"
        assert (floor[2]["x"], floor[2]["y"]) != (wall["x"], wall["y"])

        layout = state()["uiLayout"]
        hover = move(*_rect_center(layout["topBarRect"]))
        assert not hover["hasTile"] and not hover["highlighted"], f"HUD did not clear the world highlight: {hover}"
        assert hover["highlightWallFaces"] == 0

        assert_highlight(move(floor[0], floor[1]))
        assert _post_command(base_url, "options open")["ok"]
        try:
            hover = move(floor[0], floor[1])
            assert not hover["hasTile"] and not hover["highlighted"], f"Options leaked a world highlight: {hover}"
        finally:
            _post_command(base_url, "options close")
        assert_highlight(move(floor[0], floor[1]))
        print(f"Hover at {width}x{height}: floor only, {wall['highlightWallFaces']} exposed wall face(s), clears over HUD and Options.")
    finally:
        user32.SetCursorPos(previous_cursor.x, previous_cursor.y)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", type=int)
    parser.add_argument("--screenshot-dir", type=Path)
    options = parser.parse_args()
    check_hover(options.port, options.screenshot_dir)
