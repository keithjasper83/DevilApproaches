"""Play a deterministic first scenario through the normal Windows controls."""

from __future__ import annotations

import argparse
import ctypes
from ctypes import wintypes
from pathlib import Path
import time

from test_unified_overhaul_acceptance import _http_json, _post_command
from test_variant_c_sidebar import _capture_client_screenshot, _find_devil_window, _rect_center


def check_playthrough(port: int, evidence: Path, save_file: Path) -> None:
    api = f"http://127.0.0.1:{port}"
    user32 = ctypes.windll.user32
    user32.SetProcessDPIAware()
    window = _find_devil_window(user32)
    client, origin, previous_cursor = wintypes.RECT(), wintypes.POINT(), wintypes.POINT()
    assert user32.GetClientRect(window, ctypes.byref(client))
    assert user32.ClientToScreen(window, ctypes.byref(origin))
    assert user32.GetCursorPos(ctypes.byref(previous_cursor))
    assert (client.right, client.bottom) == (1600, 900), "Use a new 1600x900 input run."
    assert not save_file.exists(), "Playthrough requires a fresh isolated save slot."

    def state() -> dict:
        return _http_json("GET", f"{api}/api/state")[1]

    def command(text: str) -> None:
        result = _post_command(api, text)
        assert result["ok"], result["output"]

    def move(point: tuple[int, int]) -> dict:
        assert user32.GetForegroundWindow() == window, "Game lost focus."
        assert user32.SetCursorPos(origin.x + point[0], origin.y + point[1])
        time.sleep(0.12)
        return state()["hoveredTile"]

    def click(point: tuple[int, int]) -> None:
        move(point)
        user32.mouse_event(2, 0, 0, 0, 0)
        time.sleep(0.08)
        user32.mouse_event(4, 0, 0, 0, 0)
        time.sleep(0.22)

    def key(code: int) -> None:
        assert user32.GetForegroundWindow() == window, "Game lost focus."
        user32.keybd_event(code, 0, 0, 0)
        time.sleep(0.08)
        user32.keybd_event(code, 0, 2, 0)
        time.sleep(0.18)

    def capture(name: str) -> None:
        _capture_client_screenshot(user32, window, origin.x, origin.y, client.right, client.bottom, evidence / f"{name}.png")

    def wait_until(predicate, seconds: float, failure: str) -> dict:
        deadline = time.monotonic() + seconds
        while time.monotonic() < deadline:
            current = state()
            if predicate(current):
                return current
            time.sleep(0.25)
        raise AssertionError(failure)

    def button(group: str, index: int) -> None:
        click(_rect_center(state()["uiLayout"][group][index]))

    def build_room(index: int, floor: tuple[int, int], cost: int) -> None:
        button("buildOrderRects", index)
        hover = move(floor)
        assert hover["ownedWalkable"] and not hover["unitId"] and hover["summary"].endswith("Room: None"), hover
        old_gold = state()["resources"]["gold"]
        click(floor)
        assert state()["resources"]["gold"] == old_gold - cost, "Room placement did not spend its stated cost."

    start = state()
    assert start["simTimeSeconds"] < 120 and start["crewCount"] == start["maxCrewCapacity"] == 4
    try:
        command("speed 0")
        build_room(3, (985, 420), 60)
        assert state()["maxCrewCapacity"] > 4, "Animal Pen did not raise crew capacity."
        build_room(1, (892, 560), 50)
        button("crewMedallionRects", 1)
        queued = state()
        assert queued.get("queuedCrewCount", 0) >= 1 or queued["crewCount"] == 5, "Ironclad recruitment failed to queue at Dungeon Heart."
        command("speed 4")
        wait_until(lambda s: s["crewCount"] == 5 and s.get("queuedCrewCount", 0) == 0, 12, "Ironclad spawn queue did not finish.")
        command("speed 0")

        button("buildOrderRects", 0)
        before = state()["jobs"]["total"]
        for point in ((970, 336), (691, 272), (653, 300), (600, 320)):
            hover = move(point)
            assert hover["hasTile"] and hover["highlightWallFaces"] > 0 and not hover["unitId"], hover
            click(point)
        assert state()["jobs"]["total"] >= before + 4, "Four dig clicks did not queue four jobs."
        command("speed 4")
        wait_until(lambda s: s["jobs"]["completed"] >= before + 4, 12, "Dig jobs did not finish.")
        command("speed 0")
        button("sessionButtonRects", 2)
        wait_until(lambda _: save_file.is_file(), 3, "HUD Save did not write the isolated quicksave.")
        saved = state()
        capture("deephold-checkpoint")

        command("speed 4")
        for wave in range(3):
            assert state()["outcome"] == "InProgress", f"Unexpected outcome before test raid {wave + 1}."
            key(ord("B"))
            time.sleep(3.2)
        victory = wait_until(lambda s: s["outcome"] == "Victory", 6, "Three test raids did not result in Victory.")
        assert victory["dungeonHeartHP"] > 0
        capture("deephold-victory")

        key(0x0D)
        wait_until(lambda s: s["outcome"] == "InProgress" and s["crewCount"] == 4, 5, "Restart did not restore a fresh game.")
        command("speed 0")
        button("sessionButtonRects", 3)
        restored = wait_until(lambda s: s["crewCount"] == saved["crewCount"], 4, "HUD Load did not restore the checkpoint.")
        assert restored["resources"] == saved["resources"] and restored["tickCount"] == saved["tickCount"]
        print(f"Deephold passed through dig, build, hire, three test raids, Victory, restart and HUD save/load. Heart HP {victory['dungeonHeartHP']}.")
    finally:
        command("speed 0")
        user32.SetCursorPos(previous_cursor.x, previous_cursor.y)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", type=int)
    parser.add_argument("--screenshot-dir", required=True, type=Path)
    parser.add_argument("--save-file", required=True, type=Path)
    args = parser.parse_args()
    check_playthrough(args.port, args.screenshot_dir, args.save_file)
