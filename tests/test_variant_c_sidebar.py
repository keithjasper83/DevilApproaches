"""Exercise the Variant C sidebar & 3-state drawer across resolutions in a foreground Windows game.

Run with the game visible and the chosen runtime API port:
    python tests/test_variant_c_sidebar.py 18765
    python tests/test_variant_c_sidebar.py 18765 --res 1280x720
    python tests/test_variant_c_sidebar.py 18765 --all-resolutions
    python tests/test_variant_c_sidebar.py 18765 --all-resolutions --screenshot-dir saved/screenshots
"""
from __future__ import annotations

import argparse
import ctypes
from ctypes import wintypes
import re
import struct
import time
import zlib
from pathlib import Path

from test_unified_overhaul_acceptance import _http_json, _post_command


RESOLUTION_MATRIX: list[tuple[int, int, str, float]] = [
    (1280, 720, "w", 0.720),
    (1600, 900, "w", 0.850),
    (1920, 1080, "w", 1.000),
    (2560, 1440, "f", 1.333),
    (3840, 2160, "f", 2.000),
]


class _DEVMODEW(ctypes.Structure):
    _fields_ = [
        ("dmDeviceName", wintypes.WCHAR * 32),
        ("dmSpecVersion", wintypes.WORD),
        ("dmDriverVersion", wintypes.WORD),
        ("dmSize", wintypes.WORD),
        ("dmDriverExtra", wintypes.WORD),
        ("dmFields", wintypes.DWORD),
        ("dmPosition_x", wintypes.LONG),
        ("dmPosition_y", wintypes.LONG),
        ("dmDisplayOrientation", wintypes.DWORD),
        ("dmDisplayFixedOutput", wintypes.DWORD),
        ("dmColor", ctypes.c_short),
        ("dmDuplex", ctypes.c_short),
        ("dmYResolution", ctypes.c_short),
        ("dmTTOption", ctypes.c_short),
        ("dmCollate", ctypes.c_short),
        ("dmFormName", wintypes.WCHAR * 32),
        ("dmLogPixels", wintypes.WORD),
        ("dmBitsPerPel", wintypes.DWORD),
        ("dmPelsWidth", wintypes.DWORD),
        ("dmPelsHeight", wintypes.DWORD),
        ("dmDisplayFlags", wintypes.DWORD),
        ("dmDisplayFrequency", wintypes.DWORD),
        ("dmICMMethod", wintypes.DWORD),
        ("dmICMIntent", wintypes.DWORD),
        ("dmMediaType", wintypes.DWORD),
        ("dmDitherType", wintypes.DWORD),
        ("dmReserved1", wintypes.DWORD),
        ("dmReserved2", wintypes.DWORD),
        ("dmPanningWidth", wintypes.DWORD),
        ("dmPanningHeight", wintypes.DWORD),
    ]


class MONITORINFOEXW(ctypes.Structure):
    _fields_ = [
        ("cbSize", wintypes.DWORD),
        ("rcMonitor", wintypes.RECT),
        ("rcWork", wintypes.RECT),
        ("dwFlags", wintypes.DWORD),
        ("szDevice", wintypes.WCHAR * 32),
    ]


class _BITMAPINFOHEADER(ctypes.Structure):
    _fields_ = [
        ("biSize", wintypes.DWORD),
        ("biWidth", wintypes.LONG),
        ("biHeight", wintypes.LONG),
        ("biPlanes", wintypes.WORD),
        ("biBitCount", wintypes.WORD),
        ("biCompression", wintypes.DWORD),
        ("biSizeImage", wintypes.DWORD),
        ("biXPelsPerMeter", wintypes.LONG),
        ("biYPelsPerMeter", wintypes.LONG),
        ("biClrUsed", wintypes.DWORD),
        ("biClrImportant", wintypes.DWORD),
    ]


def _get_window_monitor_info(user32: ctypes.WinDLL, window: int) -> MONITORINFOEXW | None:
    user32.MonitorFromWindow.argtypes = [wintypes.HWND, wintypes.DWORD]
    user32.MonitorFromWindow.restype = wintypes.HMONITOR
    user32.GetMonitorInfoW.argtypes = [wintypes.HMONITOR, ctypes.c_void_p]
    user32.GetMonitorInfoW.restype = wintypes.BOOL
    hmon = user32.MonitorFromWindow(window, 2)  # MONITOR_DEFAULTTONEAREST
    if not hmon:
        return None
    mi = MONITORINFOEXW()
    mi.cbSize = ctypes.sizeof(MONITORINFOEXW)
    if not user32.GetMonitorInfoW(hmon, ctypes.byref(mi)):
        return None
    return mi


def _supports_display_mode(
    user32: ctypes.WinDLL,
    width: int,
    height: int,
    device_name: str | None = None,
    monitor_rect: wintypes.RECT | None = None,
) -> bool:
    if width == 3840 and height == 2160:
        if monitor_rect is not None:
            mon_w = int(monitor_rect.right - monitor_rect.left)
            mon_h = int(monitor_rect.bottom - monitor_rect.top)
            if mon_w < 3840 or mon_h < 2160:
                return False
        else:
            cur = _DEVMODEW()
            cur.dmSize = ctypes.sizeof(_DEVMODEW)
            if user32.EnumDisplaySettingsW(device_name, 0xFFFFFFFF, ctypes.byref(cur)):
                if int(cur.dmPelsWidth) < 3840 or int(cur.dmPelsHeight) < 2160:
                    return False

    dm = _DEVMODEW()
    dm.dmSize = ctypes.sizeof(_DEVMODEW)
    idx = 0
    while user32.EnumDisplaySettingsW(device_name, idx, ctypes.byref(dm)):
        if int(dm.dmPelsWidth) == width and int(dm.dmPelsHeight) == height:
            return True
        idx += 1
    return False


def _save_png_rgba(path: Path, width: int, height: int, bgra_bytes: bytes) -> None:
    stride = width * 4
    rows = []
    for y in range(height):
        row_start = y * stride
        row = bytearray(b"\x00")
        for x in range(0, stride, 4):
            b = bgra_bytes[row_start + x + 0]
            g = bgra_bytes[row_start + x + 1]
            r = bgra_bytes[row_start + x + 2]
            row.extend((r, g, b, 255))
        rows.append(bytes(row))
    raw = b"".join(rows)

    def chunk(tag: bytes, data: bytes) -> bytes:
        crc = zlib.crc32(tag + data) & 0xFFFFFFFF
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", crc)

    ihdr = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b"")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(png)


def _capture_client_screenshot(
    user32: ctypes.WinDLL, window: int, origin_x: int, origin_y: int, width: int, height: int, out_path: Path
) -> None:
    try:
        from PIL import ImageGrab  # type: ignore

        img = ImageGrab.grab(bbox=(origin_x, origin_y, origin_x + width, origin_y + height), all_screens=True)
        out_path.parent.mkdir(parents=True, exist_ok=True)
        img.save(out_path)
        return
    except Exception:
        pass

    gdi32 = ctypes.windll.gdi32
    screen_dc = user32.GetDC(0)
    mem_dc = gdi32.CreateCompatibleDC(screen_dc)
    bmp = gdi32.CreateCompatibleBitmap(screen_dc, width, height)
    old_bmp = gdi32.SelectObject(mem_dc, bmp)
    try:
        gdi32.BitBlt(mem_dc, 0, 0, width, height, screen_dc, origin_x, origin_y, 0x00CC0020)
        bmi = _BITMAPINFOHEADER()
        bmi.biSize = ctypes.sizeof(_BITMAPINFOHEADER)
        bmi.biWidth = width
        bmi.biHeight = -height  # top-down
        bmi.biPlanes = 1
        bmi.biBitCount = 32
        bmi.biCompression = 0  # BI_RGB
        buf = (ctypes.c_ubyte * (width * height * 4))()
        gdi32.GetDIBits(mem_dc, bmp, 0, height, ctypes.byref(buf), ctypes.byref(bmi), 0)
        _save_png_rgba(out_path, width, height, bytes(buf))
    finally:
        gdi32.SelectObject(mem_dc, old_bmp)
        gdi32.DeleteObject(bmp)
        gdi32.DeleteDC(mem_dc)
        user32.ReleaseDC(0, screen_dc)


def _find_devil_window(user32: ctypes.WinDLL) -> int:
    user32.GetForegroundWindow.restype = wintypes.HWND
    fg = user32.GetForegroundWindow()
    title = ctypes.create_unicode_buffer(256)
    if fg:
        user32.GetWindowTextW(fg, title, len(title))
        if title.value.startswith("DevilApproaches"):
            return fg

    found: list[int] = []
    EnumWindowsProc = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)

    def cb(hwnd: int, _lparam: int) -> bool:
        if user32.IsWindowVisible(hwnd):
            user32.GetWindowTextW(hwnd, title, len(title))
            if title.value.startswith("DevilApproaches"):
                found.append(hwnd)
                return False
        return True

    user32.EnumWindows(EnumWindowsProc(cb), 0)
    assert found, "Focus or launch the DevilApproaches game window"
    hwnd = found[0]
    user32.SetForegroundWindow(hwnd)
    time.sleep(0.2)
    return hwnd


def _rect_center(rect: dict[str, float]) -> tuple[int, int]:
    x = float(rect.get("x", 0.0))
    y = float(rect.get("y", 0.0))
    w = float(rect.get("w", 0.0))
    h = float(rect.get("h", 0.0))
    assert w > 1.0 and h > 1.0, f"Invalid empty rect: {rect}"
    return int(round(x + w * 0.5)), int(round(y + h * 0.5))


def _assert_layout_clean(st: dict, expected_w: int, expected_h: int, expected_scale: float) -> dict:
    layout = st.get("uiLayout")
    assert isinstance(layout, dict), f"Missing uiLayout in /api/state: {st.keys()}"
    assert layout.get("viewportWidth") == expected_w and layout.get("viewportHeight") == expected_h, (
        f"Expected viewport {expected_w}x{expected_h}, got {layout.get('viewportWidth')}x{layout.get('viewportHeight')}"
    )
    dpi_scale = float(layout.get("dpiScale", 0.0))
    assert abs(dpi_scale - expected_scale) <= 0.025, (
        f"Expected dpiScale ~{expected_scale}, got {dpi_scale}"
    )
    assert layout.get("clippedLabelCount") == 0, (
        f"Clipped labels detected: {layout.get('clippedLabels', layout.get('clippedLabelCount'))}"
    )
    assert layout.get("overlapCount") == 0, f"Overlapping HUD rects detected: {layout.get('overlapCount')}"
    return layout


def _wait_for_viewport(base_url: str, width: int, height: int, timeout_s: float = 5.0) -> dict:
    deadline = time.monotonic() + timeout_s
    last_state = {}
    while time.monotonic() < deadline:
        last_state = _http_json("GET", f"{base_url}/api/state")[1]
        layout = last_state.get("uiLayout", {})
        if layout.get("viewportWidth") == width and layout.get("viewportHeight") == height:
            return last_state
        time.sleep(0.15)
    raise AssertionError(
        f"Timed out waiting for uiLayout viewport {width}x{height}; last={last_state.get('uiLayout')}"
    )


def _run_resolution_check(
    port: int,
    width: int,
    height: int,
    mode: str,
    expected_scale: float,
    screenshot_dir: Path | None = None,
    orig_w: int = 1600,
    orig_h: int = 900,
) -> None:
    base_url = f"http://127.0.0.1:{port}"
    user32 = ctypes.windll.user32
    user32.SetProcessDPIAware()

    def state() -> dict:
        return _http_json("GET", f"{base_url}/api/state")[1]

    def command(text: str) -> dict:
        reply = _post_command(base_url, text)
        assert reply["ok"], reply["output"]
        return reply

    def run_4k_dpi_probe(clamped_actual: str | None = None, skip_reason: str | None = None) -> None:
        probe = command("dpi_probe 3840 2160")
        out = str(probe.get("output", ""))
        m_scale = re.search(r"scale=([0-9.]+)", out)
        assert m_scale and abs(float(m_scale.group(1)) - 2.0) <= 0.01, f"Unexpected 4K dpi_probe scale: {out}"
        assert "fits=true" in out, f"4K topBarBudget failed: {out}"
        if clamped_actual:
            print(f"  [PASS] 3840x2160 DPI and top-bar budget (monitor clamped to {clamped_actual}): {out}")
            print(
                f"  [SKIP] 3840x2160 native clipping, overlap, input, and capture: "
                f"{skip_reason or f'viewport clamped to {clamped_actual}'}"
            )
        else:
            print(f"  [PASS] 3840x2160 DPI and top-bar budget: {out}")
            print(
                f"  [SKIP] 3840x2160 native clipping, overlap, input, and capture: "
                f"{skip_reason or 'display mode unavailable'}"
            )

    # For 4K on monitors that cannot natively display 3840x2160 (or only expose virtual/DSR modes),
    # fall back cleanly to dpi_probe.
    if width == 3840 and height == 2160:
        active_window = _find_devil_window(user32)
        mon_info = _get_window_monitor_info(user32, active_window)
        device_name = (mon_info.szDevice or None) if mon_info is not None else None
        monitor_rect = mon_info.rcMonitor if mon_info is not None else None
        if not _supports_display_mode(
            user32,
            width,
            height,
            device_name=device_name,
            monitor_rect=monitor_rect,
        ):
            reason = "display mode unavailable"
            if monitor_rect is not None:
                mon_w = int(monitor_rect.right - monitor_rect.left)
                mon_h = int(monitor_rect.bottom - monitor_rect.top)
                if mon_w < 3840 or mon_h < 2160:
                    reason = f"monitor bounds {mon_w}x{mon_h} < 3840x2160"
            run_4k_dpi_probe(skip_reason=reason)
            return

    command(f"res {width} {height} {mode}")
    if width == 3840 and height == 2160:
        time.sleep(0.5)
        deadline = time.monotonic() + 1.0
        st = state()
        while time.monotonic() < deadline:
            cur_layout = st.get("uiLayout", {})
            if cur_layout.get("viewportWidth") == width and cur_layout.get("viewportHeight") == height:
                break
            time.sleep(0.15)
            st = state()
        cur_layout = st.get("uiLayout", {})
        actual_w = int(cur_layout.get("viewportWidth") or 0)
        actual_h = int(cur_layout.get("viewportHeight") or 0)
        if actual_w < 3840 or actual_h < 2160:
            restore_w, restore_h = (orig_w, orig_h) if (0 < orig_w < 3840 and 0 < orig_h < 2160) else (1600, 900)
            command(f"res {restore_w} {restore_h} w")
            time.sleep(0.5)
            run_4k_dpi_probe(clamped_actual=f"{actual_w}x{actual_h}")
            return
    else:
        time.sleep(0.5)
        st = _wait_for_viewport(base_url, width, height)

    window = _find_devil_window(user32)
    bounds = wintypes.RECT()
    user32.GetClientRect(window, ctypes.byref(bounds))
    assert (bounds.right, bounds.bottom) == (width, height), (
        f"Expected client rect {width}x{height}, got {bounds.right}x{bounds.bottom}"
    )
    origin = wintypes.POINT()
    user32.ClientToScreen(window, ctypes.byref(origin))

    def click(x: int, y: int, move_delay: float = 0.12, press_delay: float = 0.06) -> None:
        assert user32.GetForegroundWindow() == window, "Game lost focus"
        user32.SetCursorPos(origin.x + x, origin.y + y)
        time.sleep(move_delay)
        user32.mouse_event(0x0002, 0, 0, 0, 0)
        time.sleep(press_delay)
        user32.mouse_event(0x0004, 0, 0, 0, 0)

    # 1. Expanded state
    command("roster close")
    command("options close")
    command("sidebar open")
    time.sleep(0.55)
    st_exp = state()
    layout_exp = _assert_layout_clean(st_exp, width, height, expected_scale)
    assert layout_exp.get("sidebarState") == "Expanded", f"Expected Expanded, got {layout_exp.get('sidebarState')}"
    assert st_exp.get("crewCatalogCount", 0) >= 15, f"Expected crewCatalogCount >= 15, got {st_exp.get('crewCatalogCount')}"

    if (width, height) == (1600, 900):
        reference_rects = {
            "topBarRect": (22, 14, 1556, 75),
            "sidebarRect": (1194, 96, 372, 716),
            "objectivesRect": (31, 698, 251, 160),
        }
        for name, reference in reference_rects.items():
            rect = layout_exp[name]
            actual = tuple(rect[key] for key in ("x", "y", "w", "h"))
            assert all(abs(a - b) <= 4 for a, b in zip(actual, reference)), (
                f"{name} differs from the 1600x900 reference: {actual} vs {reference}"
            )
        minimap = layout_exp["minimapRect"]
        assert minimap["x"] < width * 0.10 and minimap["y"] >= layout_exp["topBarRect"]["y"] + layout_exp["topBarRect"]["h"]
        assert minimap["w"] >= 120 and minimap["h"] >= 120, f"Missing floating minimap: {minimap}"

    header_rect = layout_exp["headerToggleRect"]
    roster_rect = layout_exp["crewRosterToggleRect"]
    medallion_rects = layout_exp.get("crewMedallionRects", [])
    build_rects = layout_exp.get("buildOrderRects", [])
    assert len(medallion_rects) >= 1 and len(build_rects) >= 1, f"Missing sidebar child rects: {layout_exp}"

    if (width, height) == (1600, 900):
        scroll = layout_exp["crewScrollRect"]
        assert scroll["w"] > 0 and scroll["h"] > 0, scroll
        full_buttons = [
            rect for rect in medallion_rects
            if rect["y"] >= scroll["y"] - 1 and rect["y"] + rect["h"] <= scroll["y"] + scroll["h"] + 1
        ]
        assert len(full_buttons) == 9, f"Expected three complete rows at the top: {medallion_rects}"
        assert max(r["w"] for r in full_buttons) - min(r["w"] for r in full_buttons) <= 1.1
        assert max(r["h"] for r in full_buttons) - min(r["h"] for r in full_buttons) <= 1.1

        cx, cy = _rect_center(scroll)
        user32.SetCursorPos(origin.x + cx, origin.y + cy)
        time.sleep(0.12)
        user32.mouse_event(0x0800, 0, 0, -120, 0)
        time.sleep(0.35)
        scrolled = state()["uiLayout"]
        assert 0 < scrolled["crewScrollOffset"] < 128, f"Wheel should scroll less than a row: {scrolled}"
        user32.mouse_event(0x0800, 0, 0, 120, 0)
        time.sleep(0.35)
        assert abs(state()["uiLayout"]["crewScrollOffset"]) < 1

        def drag_scrollbar(start_fraction: float, end_fraction: float) -> None:
            x = origin.x + round(scroll["x"] + scroll["w"] - 4)
            y = origin.y + round(scroll["y"])
            user32.SetCursorPos(x, y + round(scroll["h"] * start_fraction))
            time.sleep(0.12)
            user32.mouse_event(0x0002, 0, 0, 0, 0)
            try:
                time.sleep(0.10)
                user32.SetCursorPos(x, y + round(scroll["h"] * end_fraction))
                time.sleep(0.18)
            finally:
                user32.mouse_event(0x0004, 0, 0, 0, 0)
            time.sleep(0.20)

        drag_scrollbar(0.23, 0.98)
        end = state()["uiLayout"]
        assert end["crewScrollOffset"] > 200, f"Scrollbar drag did not reach the final rows: {end}"
        user32.SetCursorPos(origin.x + 285, origin.y + 105)
        time.sleep(0.15)
        if screenshot_dir is not None:
            _capture_client_screenshot(
                user32, window, origin.x, origin.y, width, height,
                screenshot_dir / f"ui_{width}x{height}_crew_scrolled.png",
            )

        # A medallion at the bottom is still interactive after scrolling.
        last_x, last_y = _rect_center(end["crewMedallionRects"][-1])
        user32.SetCursorPos(origin.x + last_x, origin.y + last_y)
        time.sleep(0.12)
        user32.mouse_event(0x0008, 0, 0, 0, 0)
        time.sleep(0.05)
        user32.mouse_event(0x0010, 0, 0, 0, 0)
        time.sleep(0.18)
        assert state()["crewRosterOpen"], "Scrolled medallion did not open its glossary"
        command("roster close")
        drag_scrollbar(0.74, 0.01)
        assert abs(state()["uiLayout"]["crewScrollOffset"]) < 1, "Dragging up did not return to the top"
        user32.SetCursorPos(origin.x + 285, origin.y + 105)
        time.sleep(0.15)

    if screenshot_dir is not None:
        _capture_client_screenshot(
            user32, window, origin.x, origin.y, width, height,
            screenshot_dir / f"ui_{width}x{height}_expanded.png"
        )

    # Clicking Roster [C] in Expanded opens Crew Roster modal
    rx, ry = _rect_center(roster_rect)
    click(rx, ry)
    time.sleep(0.22)
    assert state()["crewRosterOpen"] is True, f"Expanded Roster [C] click at ({rx},{ry}) did not open Crew Roster"
    command("roster close")
    time.sleep(0.15)

    # 2. Click a live, visible roster target while the drawer is still moving.
    baseline_crew = state()["crewCount"]
    baseline_gold = state()["resources"]["gold"]
    hx, hy = _rect_center(header_rect)
    click(hx, hy)
    deadline = time.monotonic() + 0.34
    layout_mid = state()["uiLayout"]
    while layout_mid["sidebarState"] == "Expanded" and time.monotonic() < deadline:
        time.sleep(0.01)
        layout_mid = state()["uiLayout"]
    assert layout_mid["sidebarState"] == "Mid-Transition", f"Missed drawer transition: {layout_mid}"
    assert layout_mid["clippedLabelCount"] == 0, f"Mid-Transition clipped labels: {layout_mid}"
    assert layout_mid["overlapCount"] == 0, f"Mid-Transition overlaps: {layout_mid}"
    mx, my = _rect_center(layout_mid["crewRosterToggleRect"])
    drawer = layout_mid["sidebarRect"]
    assert drawer["x"] < mx < drawer["x"] + drawer["w"] and drawer["y"] < my < drawer["y"] + drawer["h"], (
        f"Mid-Transition roster target is outside the visible drawer: {layout_mid}"
    )
    click(mx, my, move_delay=0.0, press_delay=0.02)
    st_after_mid = state()
    assert st_after_mid["uiLayout"]["sidebarState"] == "Mid-Transition", "Drawer finished before the test click"
    assert not st_after_mid["crewRosterOpen"], "Mid-Transition sidebar click opened Crew Roster!"
    assert st_after_mid["crewCount"] == baseline_crew, "Mid-Transition sidebar click hired a unit!"
    assert st_after_mid["resources"]["gold"] == baseline_gold, "Mid-Transition sidebar click spent gold!"

    if screenshot_dir is not None:
        _capture_client_screenshot(
            user32, window, origin.x, origin.y, width, height,
            screenshot_dir / f"ui_{width}x{height}_mid_transition.png"
        )

    # 3. Tucked state (~0.55s after header click)
    time.sleep(0.55)
    st_tuck = state()
    assert st_tuck["sidebarCollapsed"] is True, "Header click did not collapse the sidebar"
    layout_tuck = _assert_layout_clean(st_tuck, width, height, expected_scale)
    assert layout_tuck.get("sidebarState") == "Tucked", f"Expected Tucked, got {layout_tuck.get('sidebarState')}"
    assert layout_tuck["sidebarRect"].get("w", 0.0) == 0.0, f"Tucked sidebarRect should be zeroed: {layout_tuck['sidebarRect']}"
    assert layout_tuck["minimapRect"] == layout_exp["minimapRect"], "Fixed minimap moved with the drawer"

    if screenshot_dir is not None:
        _capture_client_screenshot(
            user32, window, origin.x, origin.y, width, height,
            screenshot_dir / f"ui_{width}x{height}_tucked.png"
        )

    # Cached expanded rects must reject clicks when Tucked
    for cached_rect, label in (
        (roster_rect, "cached crewRosterToggleRect"),
        (medallion_rects[0], "cached crewMedallionRects[0]"),
        (build_rects[0], "cached buildOrderRects[0]"),
    ):
        cx, cy = _rect_center(cached_rect)
        click(cx, cy)
        time.sleep(0.10)
        st_check = state()
        assert not st_check["crewRosterOpen"], f"Tucked {label} click opened Crew Roster"
        assert st_check["crewCount"] == baseline_crew, f"Tucked {label} click changed crewCount"
        assert st_check["resources"]["gold"] == baseline_gold, f"Tucked {label} click changed gold"

    # 4. Tab reopen & Roster [C] re-verify
    assert user32.GetForegroundWindow() == window, "Game lost focus"
    user32.keybd_event(0x09, 0, 0, 0)
    time.sleep(0.075)
    user32.keybd_event(0x09, 0, 0x0002, 0)
    time.sleep(0.55)
    st_reopen = state()
    assert not st_reopen["sidebarCollapsed"], "Tab did not expand the sidebar"
    layout_reopen = _assert_layout_clean(st_reopen, width, height, expected_scale)
    assert layout_reopen.get("sidebarState") == "Expanded"

    rx2, ry2 = _rect_center(layout_reopen["crewRosterToggleRect"])
    click(rx2, ry2)
    time.sleep(0.25)
    assert state()["crewRosterOpen"] is True, "Re-expanded Roster [C] tile did not open"
    command("roster close")

    print(f"  [PASS] {width}x{height} ({mode}, scale={layout_reopen['dpiScale']:.3f}): Expanded -> Mid-Transition -> Tucked -> Tab -> Roster [C]")


def parse_res_arg(res_str: str) -> tuple[int, int, str, float]:
    m = re.match(r"^\s*(\d+)x(\d+)\s*$", res_str, re.IGNORECASE)
    if not m:
        raise argparse.ArgumentTypeError(f"Invalid --res '{res_str}', expected WxH (e.g. 1600x900)")
    w, h = int(m.group(1)), int(m.group(2))
    for mw, mh, mmode, mscale in RESOLUTION_MATRIX:
        if mw == w and mh == h:
            return (mw, mh, mmode, mscale)
    return (w, h, "w", 1.0)


def check_sidebar(
    port: int,
    res_spec: tuple[int, int, str, float] | None = None,
    all_resolutions: bool = False,
    screenshot_dir: Path | None = None,
) -> None:
    base_url = f"http://127.0.0.1:{port}"
    original = _http_json("GET", f"{base_url}/api/state")[1]
    orig_layout = original.get("uiLayout", {})
    orig_w = int(orig_layout.get("viewportWidth") or 1600)
    orig_h = int(orig_layout.get("viewportHeight") or 900)

    targets = RESOLUTION_MATRIX if all_resolutions else ([res_spec] if res_spec else [(1600, 900, "w", 0.850)])

    try:
        paused = _post_command(base_url, "speed 0")
        assert paused["ok"], paused["output"]
        for w, h, mode, scale in targets:
            _run_resolution_check(
                port,
                w,
                h,
                mode,
                scale,
                screenshot_dir=screenshot_dir,
                orig_w=orig_w,
                orig_h=orig_h,
            )
    finally:
        try:
            _post_command(base_url, f"speed {original['speedMultiplier']}")
            _post_command(base_url, "roster open" if original.get("crewRosterOpen") else "roster close")
            _post_command(base_url, "sidebar close" if original.get("sidebarCollapsed") else "sidebar open")
            _post_command(base_url, f"res {orig_w} {orig_h} w")
        except Exception:
            pass


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", type=int)
    parser.add_argument("--res", type=parse_res_arg, default=None, help="Single WxH resolution (default: 1600x900)")
    parser.add_argument("--all-resolutions", action="store_true", help="Run across 1280x720, 1600x900, 1920x1080, 2560x1440, 3840x2160")
    parser.add_argument("--screenshot-dir", type=Path, default=None, help="Optional directory to save per-resolution screenshots")
    args = parser.parse_args()
    check_sidebar(args.port, res_spec=args.res, all_resolutions=args.all_resolutions, screenshot_dir=args.screenshot_dir)
    print("Sidebar header, 3-state drawer gating, Tab, and Roster [C] checks passed")
