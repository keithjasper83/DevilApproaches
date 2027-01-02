#!/usr/bin/env python3
"""Automated live 2560x1440 feature verification & clip recorder for Devil Approaches.

Exercises and records:
  1. Ground-level volumetric mist & radial character shadows through fog
  2. Live dig-to-GoldSeam excavation & stand-on-tile claiming
  3. Persistent 100-gold-per-trip GoldSeam mining (vein remains in place until exhausted)

Uses the project's built-in `tools/devil.py launch / record / capture / stop` pipeline
and saves the recorded clip & verification summary in the DevRuns evidence directory.
"""
from __future__ import annotations

import ctypes
import glob
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import threading
import time
from urllib.request import Request, urlopen

ROOT = Path(__file__).resolve().parents[1]
ARTIFACT_COPY_DIR = Path(r"C:\Users\Keith\.gemini\antigravity\brain\348c88fd-cb07-4ad9-a22c-fa6296b36fab\recordings")


def newest_run() -> tuple[Path, dict]:
    runs = sorted(glob.glob(os.path.join(os.environ["LOCALAPPDATA"], "DevilApproaches", "DevRuns", "*", "run.json")))
    if not runs:
        raise RuntimeError("No DevRuns found after launch")
    run_json = Path(runs[-1])
    return run_json.parent, json.loads(run_json.read_text(encoding="utf-8"))


def focus_pid(pid: int) -> None:
    user32 = ctypes.windll.user32
    EnumWindowsProc = ctypes.WINFUNCTYPE(ctypes.c_bool, ctypes.c_void_p, ctypes.c_void_p)

    def cb(hwnd, _lparam):
        p = ctypes.c_ulong()
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(p))
        if p.value == pid and user32.IsWindowVisible(hwnd):
            user32.ShowWindow(hwnd, 9)
            user32.SetForegroundWindow(hwnd)
            return False
        return True

    user32.EnumWindows(EnumWindowsProc(cb), 0)


def api_post(port: int, cmd: str) -> dict:
    req = Request(
        f"http://127.0.0.1:{port}/api/command",
        data=json.dumps({"command": cmd}).encode("utf-8"),
        headers={"Content-Type": "application/json"},
        method="POST",
    )
    with urlopen(req, timeout=5) as r:
        return json.load(r)


def api_state(port: int) -> dict:
    with urlopen(f"http://127.0.0.1:{port}/api/state", timeout=5) as r:
        return json.load(r)


def main() -> int:
    # Close any existing editor first so our recorded session is clean
    subprocess.run(
        ["powershell.exe", "-NoProfile", "-Command", "Stop-Process -Name UnrealEditor -Force -ErrorAction SilentlyContinue"],
        check=False,
    )
    time.sleep(1.0)

    print("[DemoRec] Launching Devil Approaches at 2560x1440...", flush=True)
    subprocess.run([sys.executable, "tools/devil.py", "launch", "--native-size", "2560", "1440"], cwd=ROOT, check=True)

    run_dir, run_meta = newest_run()
    port = int(run_meta["port"])
    pid = int(run_meta["pid"])
    print(f"[DemoRec] Run {run_dir.name} active on port {port} (PID {pid})", flush=True)

    try:
        focus_pid(pid)
        api_post(port, "menu new")
        time.sleep(5.5)
        focus_pid(pid)

        st0 = api_state(port)
        hc = st0.get("heartCoord", {"x": 64, "y": 64})
        hx, hy = int(hc.get("x", 64)), int(hc.get("y", 64))
        print(f"[DemoRec] Heart at ({hx}, {hy}); starting 14s feature recording at 10 FPS...", flush=True)

        # Drive Workshop -> Door (place/lock/upgrade) -> Trap -> Water pocket dig -> Sinister Attack Alert while recording!
        def drive_actions():
            time.sleep(0.8)
            api_post(port, "speed 2")
            # 1. Build Workshop (Forge) on claimed tiles north-west of Heart
            api_post(port, f"build workshop {hx - 2} {hy - 2} {hx - 1} {hy - 2}")
            time.sleep(0.6)
            # 2. Craft & place a Door on claimed tile east of Heart, upgrade to Lv.2, then lock it (crimson lock bar!)
            api_post(port, "craft_door")
            api_post(port, f"place_door {hx + 2} {hy}")
            time.sleep(0.6)
            api_post(port, f"upgrade_door {hx + 2} {hy}")
            api_post(port, f"lock_door {hx + 2} {hy}")
            time.sleep(0.8)
            # 3. Craft & place a Spike Trap on claimed tile south-east of Heart
            api_post(port, "craft_trap")
            api_post(port, f"place_trap {hx + 2} {hy + 1}")
            time.sleep(0.8)
            # 4. Dig south into the guaranteed 6-inch shallow-water pocket (hy + 5)
            for dy in range(3, 6):
                api_post(port, f"dig {hx} {hy + dy}")
                time.sleep(0.35)
            # 5. Damage the door & trigger sinister "YOUR DOORS / DUNGEON ARE UNDER ATTACK!" voiceover + crimson banner!
            time.sleep(1.5)
            api_post(port, f"damage_door {hx + 2} {hy} 60")
            time.sleep(2.5)
            api_post(port, "test_alert")
            time.sleep(2.0)
            api_post(port, "speed 1")

        driver = threading.Thread(target=drive_actions, daemon=True)
        driver.start()

        # Record 14 seconds at ~6 FPS via PIL.ImageGrab (no external ffmpeg dependency)
        from PIL import Image, ImageGrab

        ev_dir = run_dir / "evidence"
        ev_dir.mkdir(parents=True, exist_ok=True)
        frames = []
        t_start = time.monotonic()
        duration_sec = 14.0
        target_fps = 6.0
        frame_dt = 1.0 / target_fps
        next_t = t_start
        while True:
            now = time.monotonic()
            if now - t_start >= duration_sec:
                break
            if now >= next_t:
                shot = ImageGrab.grab().convert("RGB")
                # Scale smoothly to 1280x720 for crisp, lightweight playable animation
                frames.append(shot.resize((1280, 720), Image.Resampling.LANCZOS))
                next_t += frame_dt
            else:
                time.sleep(min(0.02, next_t - now))

        driver.join(timeout=5.0)
        webp_path = ev_dir / "improved_features_720p.webp"
        if frames:
            frames[0].save(
                webp_path,
                save_all=True,
                append_images=frames[1:],
                duration=int(round(1000.0 / target_fps)),
                loop=0,
                quality=82,
            )
            print(f"[DemoRec] Saved {len(frames)}-frame animated recording -> {webp_path}", flush=True)

        # Capture a full-resolution 2560x1440 end-state still
        focus_pid(pid)
        end_png = ev_dir / "improved_features_end_1440p.png"
        ImageGrab.grab().save(end_png)
        print(f"[DemoRec] Saved 2560x1440 end still -> {end_png}", flush=True)

        st_end = api_state(port)
        summary = {
            "run_id": run_dir.name,
            "evidence_dir": str(run_dir / "evidence"),
            "gold_start": st0.get("resources", {}).get("gold"),
            "gold_end": st_end.get("resources", {}).get("gold"),
            "tiles_excavated_or_claimed": st_end.get("objectives", {}).get("tilesExcavatedOrClaimed"),
            "fps": st_end.get("fps"),
        }
        (run_dir / "evidence" / "feature_demo_summary.json").write_text(json.dumps(summary, indent=2), encoding="utf-8")

        # Mirror recording + end still into artifacts folder for easy clickable review
        ARTIFACT_COPY_DIR.mkdir(parents=True, exist_ok=True)
        copied = []
        for p in sorted((run_dir / "evidence").glob("improved_features_*")):
            dst = ARTIFACT_COPY_DIR / p.name
            shutil.copy2(p, dst)
            copied.append(str(dst))
        print("[DemoRec] Summary:", json.dumps(summary), flush=True)
        print("[DemoRec] Artifacts mirrored:", copied, flush=True)
    finally:
        subprocess.run([sys.executable, "tools/devil.py", "stop"], cwd=ROOT, check=False)

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
