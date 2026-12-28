#!/usr/bin/env python3
"""Automated Playthrough Test AI for Devil Approaches (M3 / R4).

Stage A: Compiles and executes the pure C++20 DevilCore headless soak harness
         across Missions 1..100 and all 10 campaign bosses at high speed.
Stage B: Drives the live Unreal Engine 5.9 game from Main Menu -> InGame via
         the HTTP debug runtime API, exercising digging, room building
         (Animal Pen, Treasury, Stockpile), Heart spawn queue recruitment,
         raids, wall upgrades, and Save/Load.

Outputs PLAYTHROUGH_AI_REPORT.json and PLAYTHROUGH_AI_REPORT.md into --out-dir.
"""
from __future__ import annotations

import argparse
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import shutil
import socket
import subprocess
import sys
import tempfile
import time
from typing import Any
from urllib.error import URLError
from urllib.request import Request, urlopen
from uuid import uuid4


ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / "unreal/DevilApproaches/DevilApproaches.uproject"
MISSIONS_MANIFEST = ROOT / "data/manifests/missions_1_to_100.json"
BOSSES_MANIFEST = ROOT / "data/manifests/campaign_bosses.json"
SOAK_HARNESS_CPP = ROOT / "tools/playthrough_soak_harness.cpp"

DEVILCORE_MODULES = (
    "WorldGrid",
    "Economy",
    "RoomGraph",
    "Creature",
    "RosterUtils",
    "EncounterDirector",
    "SaveSerializer",
    "Pathfinder",
    "JobScheduler",
    "PenSimulation",
    "CampaignSim",
)


def biome_for_mission(mission_id: int) -> str:
    if mission_id <= 20:
        return "Shallow Holds"
    if mission_id <= 40:
        return "Basalt Warrens"
    if mission_id <= 60:
        return "Flooded Sluices"
    if mission_id <= 80:
        return "Ossuary Vaults"
    return "Nether Sanctum"


def build_mission_specs(max_missions: int) -> list[dict[str, Any]]:
    missions_data = json.loads(MISSIONS_MANIFEST.read_text(encoding="utf-8"))
    bosses_data = json.loads(BOSSES_MANIFEST.read_text(encoding="utf-8"))

    proof_by_num: dict[int, dict[str, Any]] = {}
    for idx, layout in enumerate(missions_data.get("proof_layouts", []), start=1):
        proof_by_num[idx] = layout

    boss_by_mission: dict[int, dict[str, Any]] = {
        int(b["mission"]): b for b in bosses_data.get("bosses", [])
    }

    formula = missions_data.get("progression_formula", {})
    base_w = int(formula.get("base_width", 24))
    base_h = int(formula.get("base_height", 24))
    base_enemies = int(formula.get("base_enemies", 2))
    enemies_per_5 = int(formula.get("enemies_per_5_missions", 1))
    base_pressure = float(formula.get("base_raid_pressure", 1.0))
    pressure_per_m = float(formula.get("pressure_per_mission", 0.04))

    specs: list[dict[str, Any]] = []
    count = min(max_missions, int(missions_data.get("missions_count", 100)))
    for m in range(1, count + 1):
        if m in proof_by_num:
            layout = proof_by_num[m]
            width = int(layout.get("width", base_w))
            height = int(layout.get("height", base_h))
            enemy_count = len(layout.get("enemies", [])) or base_enemies
        else:
            grow = min(64, (m // 10) * 6)
            width = base_w + grow
            height = base_h + grow
            enemy_count = base_enemies + (m // 5) * enemies_per_5

        raid_pressure = round(base_pressure + m * pressure_per_m, 4)
        boss = boss_by_mission.get(m)
        specs.append(
            {
                "missionId": m,
                "biome": biome_for_mission(m),
                "width": width,
                "height": height,
                "enemyCount": enemy_count,
                "raidPressure": raid_pressure,
                "bossId": boss["boss_id"] if boss else "",
                "bossMaxHp": int(boss["max_hp"]) if boss else 0,
                "bossPhases": int(boss["phases"]) if boss else 0,
                "openingDamageRatio": float(boss["opening_damage_ratio"]) if boss else 0.25,
                "vulnWindowSec": float(boss["vulnerability_window_sec"]) if boss else 10.0,
                "disengageResetSec": float(boss["disengage_reset_sec"]) if boss else 6.0,
                "failedAttemptCostGold": int(boss["failed_attempt_cost_gold"]) if boss else 0,
            }
        )
    return specs


def run_stage_a_headless(
    speed: int,
    max_missions: int,
    max_sim_sec: float,
    seed: int,
) -> dict[str, Any]:
    if not SOAK_HARNESS_CPP.is_file():
        raise RuntimeError(f"Missing soak harness source: {SOAK_HARNESS_CPP}")
    if shutil.which("wsl.exe") is None:
        raise RuntimeError("wsl.exe is required to compile and run the C++20 soak harness.")

    specs = build_mission_specs(max_missions)
    spec_lines = [
        "# missionId\tbiome\twidth\theight\tenemyCount\traidPressure\tbossId\tbossMaxHp\tbossPhases\topeningRatio\tvulnSec\tdisengageSec\tfailedCostGold"
    ]
    for s in specs:
        spec_lines.append(
            "\t".join(
                [
                    "MISSION",
                    str(s["missionId"]),
                    s["biome"],
                    str(s["width"]),
                    str(s["height"]),
                    str(s["enemyCount"]),
                    f"{s['raidPressure']:.4f}",
                    s["bossId"] if s["bossId"] else "-",
                    str(s["bossMaxHp"]),
                    str(s["bossPhases"]),
                    f"{s['openingDamageRatio']:.4f}",
                    f"{s['vulnWindowSec']:.2f}",
                    f"{s['disengageResetSec']:.2f}",
                    str(s["failedAttemptCostGold"]),
                ]
            )
        )
    spec_payload = "\n".join(spec_lines) + "\n"

    tag = uuid4().hex[:10]
    wsl_bin = f"/tmp/playthrough_soak_harness_{tag}"
    wsl_spec = f"/tmp/playthrough_spec_{tag}.tsv"
    wsl_obj_dir = f"/tmp/dc_soak_objs_{tag}"

    core_pub = "unreal/DevilApproaches/Source/DevilCore/Public"
    core_priv = "unreal/DevilApproaches/Source/DevilCore/Private/Core"

    compile_parts = [
        f"mkdir -p {wsl_obj_dir}",
        *(
            f"g++ -std=c++20 -O2 -Wall -Wextra -Werror -I{core_pub} -c {core_priv}/{mod}.cpp -o {wsl_obj_dir}/{mod}.o"
            for mod in DEVILCORE_MODULES
        ),
        (
            f"g++ -std=c++20 -O2 -Wall -Wextra -Werror -I{core_pub} "
            f"tools/playthrough_soak_harness.cpp {wsl_obj_dir}/*.o -o {wsl_bin}"
        ),
    ]
    compile_cmd = " && ".join(compile_parts)

    t0 = time.monotonic()
    try:
        subprocess.run(
            ["wsl.exe", "--cd", str(ROOT), "--exec", "bash", "-lc", f"cat > {wsl_spec}"],
            input=spec_payload,
            text=True,
            check=True,
        )
        print("[Stage A] Compiling C++20 soak harness against DevilCore...", flush=True)
        subprocess.run(
            ["wsl.exe", "--cd", str(ROOT), "--exec", "bash", "-lc", compile_cmd],
            check=True,
        )
        print(
            f"[Stage A] Running headless soak for {len(specs)} missions at {speed}x speed...",
            flush=True,
        )
        proc = subprocess.run(
            [
                "wsl.exe",
                "--cd",
                str(ROOT),
                "--exec",
                wsl_bin,
                "--spec",
                wsl_spec,
                "--speed",
                str(speed),
                "--max-sim-sec",
                f"{max_sim_sec:.2f}",
                "--max-missions",
                str(max_missions),
                "--seed",
                str(seed),
            ],
            text=True,
            capture_output=True,
            check=True,
        )
        raw = json.loads(proc.stdout)
    finally:
        cleanup_cmd = f"rm -rf {wsl_obj_dir} {wsl_bin} {wsl_spec}"
        subprocess.run(
            ["wsl.exe", "--cd", str(ROOT), "--exec", "bash", "-lc", cleanup_cmd],
            check=False,
        )

    elapsed_wall = round(time.monotonic() - t0, 3)
    missions = raw.get("missions", [])
    bosses = [m for m in missions if m.get("bossId")]
    total_count = max(1, len(missions))
    raw["botWallSeconds"] = elapsed_wall
    raw["avgSimSeconds"] = round(raw.get("totalSimSeconds", 0.0) / total_count, 2)
    raw["avgWallMs"] = round(raw.get("totalWallMs", 0.0) / total_count, 2)
    raw["bossBreakdown"] = bosses
    return raw


def find_ue_root(explicit: Path | None) -> Path:
    candidates: list[Path] = []
    if explicit is not None:
        candidates.append(explicit)
    elif os.environ.get("DEVIL_UE_ROOT"):
        candidates.append(Path(os.environ["DEVIL_UE_ROOT"]))
    else:
        candidates.extend([Path.home() / "Epic Games/UE_5.9", Path("C:/Program Files/Epic Games/UE_5.9")])

    for c in candidates:
        if (c / "Engine/Binaries/Win64/UnrealEditor.exe").is_file():
            return c.resolve()
    raise RuntimeError("UE 5.9 was not found. Set DEVIL_UE_ROOT or pass --engine.")


def free_port() -> int:
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        return int(s.getsockname()[1])


def http_get_json(port: int, path: str, timeout: float = 3.0) -> dict[str, Any]:
    with urlopen(f"http://127.0.0.1:{port}{path}", timeout=timeout) as resp:
        return json.load(resp)


def http_post_command(port: int, command: str, timeout: float = 5.0) -> dict[str, Any]:
    payload = json.dumps({"command": command}).encode("utf-8")
    req = Request(
        f"http://127.0.0.1:{port}/api/command",
        data=payload,
        headers={"Content-Type": "application/json"},
        method="POST",
    )
    with urlopen(req, timeout=timeout) as resp:
        return json.load(resp)


def terminate_process(proc: subprocess.Popen[bytes] | None) -> None:
    if proc is None or proc.poll() is not None:
        return
    try:
        subprocess.run(
            [
                "powershell.exe",
                "-NoProfile",
                "-Command",
                f"$p = Get-Process -Id {proc.pid} -ErrorAction SilentlyContinue; "
                "if ($p -and $p.CloseMainWindow()) { $null = $p.WaitForExit(8000) }",
            ],
            check=False,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
        )
    except OSError:
        pass
    if proc.poll() is None:
        proc.terminate()
        try:
            proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait(timeout=5)


def run_stage_b_live(
    speed: int,
    engine_root: Path | None,
    attach_port: int | None,
    timeout_sec: float,
) -> dict[str, Any]:
    result: dict[str, Any] = {
        "executed": True,
        "attached": attach_port is not None,
        "passed": False,
        "menuFlowObserved": [],
        "hudReady": False,
        "initialCrewCount": 0,
        "peakCrewCount": 0,
        "spawnQueueObserved": False,
        "roomsBuiltCount": 0,
        "maxWallLevel": 0,
        "raidsTriggered": 0,
        "saveLoadChecked": False,
        "saveLoadOk": False,
        "fpsObserved": None,
        "resources": {},
        "steps": [],
        "errors": [],
    }

    proc: subprocess.Popen[bytes] | None = None
    tmp_dir_ctx = None

    def record(step: str, detail: Any = "") -> None:
        result["steps"].append({"step": step, "detail": detail})

    try:
        if attach_port is not None:
            port = attach_port
        else:
            ue_root = find_ue_root(engine_root)
            editor = ue_root / "Engine/Binaries/Win64/UnrealEditor.exe"
            port = free_port()
            tmp_dir_ctx = tempfile.TemporaryDirectory(prefix="devil_ai_live_")
            user_dir = Path(tmp_dir_ctx.name) / "game"
            user_dir.mkdir(parents=True, exist_ok=True)
            proc = subprocess.Popen(
                [
                    str(editor),
                    str(PROJECT),
                    "-game",
                    "-windowed",
                    "-ResX=1600",
                    "-ResY=900",
                    f"-DevilApiPort={port}",
                    f"-UserDir={user_dir}",
                ],
                cwd=ROOT,
                stdin=subprocess.DEVNULL,
                stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL,
                creationflags=subprocess.CREATE_NEW_PROCESS_GROUP,
            )
            record("launch_ue", {"port": port, "pid": proc.pid})

        # 1. Wait for HTTP API & HUD layout
        deadline = time.monotonic() + timeout_sec
        st: dict[str, Any] = {}
        while time.monotonic() < deadline:
            if proc is not None and proc.poll() is not None:
                raise RuntimeError(f"UnrealEditor exited early with code {proc.returncode}")
            try:
                health = http_get_json(port, "/api/health", timeout=1.5)
                if health.get("ok"):
                    st = http_get_json(port, "/api/state", timeout=2.0)
                    layout = st.get("uiLayout", {})
                    if layout.get("viewportWidth", 0) > 0 and layout.get("viewportHeight", 0) > 0:
                        break
            except (URLError, TimeoutError, OSError):
                pass
            time.sleep(0.5)
        else:
            raise RuntimeError(f"Timed out waiting {timeout_sec}s for UE runtime API on port {port}.")

        # 2. Menu-to-Gameplay transition
        phase = st.get("menuFlowPhase")
        if phase is not None:
            result["menuFlowObserved"].append(phase)
            if phase == "MainMenu":
                resp = http_post_command(port, "menu start")
                record("menu_start", resp.get("output"))
                if not resp.get("ok"):
                    result["errors"].append(f"menu start failed: {resp.get('output')}")
                menu_deadline = time.monotonic() + 20.0
                while time.monotonic() < menu_deadline:
                    st = http_get_json(port, "/api/state")
                    cur_phase = st.get("menuFlowPhase")
                    if cur_phase and cur_phase not in result["menuFlowObserved"]:
                        result["menuFlowObserved"].append(cur_phase)
                    if cur_phase == "InGame" and st.get("uiLayout", {}).get("topBarRect", {}).get("w", 0) > 0:
                        break
                    time.sleep(0.25)
        else:
            record("menu_flow", "menuFlowPhase not exposed; already in game")

        layout = st.get("uiLayout", {})
        result["hudReady"] = bool(layout.get("topBarRect", {}).get("w", 0) > 0)
        result["initialCrewCount"] = int(st.get("crewCount", 0))
        result["peakCrewCount"] = result["initialCrewCount"]

        # 3. Set high simulation speed
        spd_resp = http_post_command(port, f"speed {speed}")
        record("set_speed", spd_resp.get("output"))

        # Infer Heart coordinate from starter crew positions
        creatures = st.get("creatures", [])
        if creatures and "tileX" in creatures[0] and "tileY" in creatures[0]:
            hx = round(sum(c["tileX"] for c in creatures) / len(creatures))
            hy = round(sum(c["tileY"] for c in creatures) / len(creatures))
        else:
            hx, hy = 64, 64
        record("inferred_heart", {"x": hx, "y": hy})

        # 4. Dig nearby wall tiles & wait for completion
        jobs_before = int(st.get("jobs", {}).get("completed", 0))
        dig_queued = 0
        for dx, dy in ((3, 0), (3, 1), (4, 0), (-3, 0), (0, -3), (0, 3)):
            resp = http_post_command(port, f"dig {hx + dx} {hy + dy}")
            if resp.get("ok"):
                dig_queued += 1
        record("dig_queued", dig_queued)

        dig_deadline = time.monotonic() + 12.0
        while time.monotonic() < dig_deadline:
            st = http_get_json(port, "/api/state")
            if int(st.get("jobs", {}).get("completed", 0)) > jobs_before:
                break
            time.sleep(0.3)

        # 5. Build rooms (Animal Pen, Treasury, Stockpile) via /api/command
        room_placements = [
            ("pen", [(hx - 2, hy - 2, hx - 1, hy - 2), (hx - 2, hy + 2, hx - 1, hy + 2)]),
            ("treasury", [(hx + 2, hy - 2, hx + 2, hy - 1), (hx + 2, hy + 1, hx + 2, hy + 2)]),
            ("stockpile", [(hx - 2, hy + 1, hx - 2, hy + 2), (hx + 1, hy + 2, hx + 2, hy + 2)]),
        ]
        rooms_before = int(st.get("roomsCount", 0))
        for rname, rects in room_placements:
            built = False
            for x0, y0, x1, y1 in rects:
                resp = http_post_command(port, f"build {rname} {x0} {y0} {x1} {y1}")
                if resp.get("ok"):
                    built = True
                    record(f"build_{rname}", resp.get("output"))
                    break
            if not built:
                record(f"build_{rname}", "skipped_or_unsupported")

        st = http_get_json(port, "/api/state")
        result["roomsBuiltCount"] = max(0, int(st.get("roomsCount", 0)) - rooms_before)

        # 6. Queue units via Heart spawn queue ('hire')
        crew_before = int(st.get("crewCount", 0))
        for tok in ("brute", "delver"):
            h_resp = http_post_command(port, f"hire {tok}")
            record(f"hire_{tok}", h_resp.get("output"))
            if h_resp.get("ok"):
                st_after_hire = h_resp.get("state", {})
                if int(st_after_hire.get("queuedCrewCount", 0)) > 0 or st_after_hire.get("spawnQueue"):
                    result["spawnQueueObserved"] = True

        hire_deadline = time.monotonic() + 15.0
        while time.monotonic() < hire_deadline:
            st = http_get_json(port, "/api/state")
            cur_crew = int(st.get("crewCount", 0))
            result["peakCrewCount"] = max(result["peakCrewCount"], cur_crew)
            if int(st.get("queuedCrewCount", 0)) > 0 or st.get("spawnQueue"):
                result["spawnQueueObserved"] = True
            if cur_crew > crew_before and int(st.get("queuedCrewCount", 0)) == 0:
                break
            time.sleep(0.3)

        # 7. Auto-fortify & check wall level
        fort_resp = http_post_command(port, "fortify")
        record("fortify", fort_resp.get("output"))
        time.sleep(2.0)

        # 8. Trigger raid & wait for combat resolution
        raid_resp = http_post_command(port, "raid 15")
        if raid_resp.get("ok"):
            result["raidsTriggered"] += 1
        record("raid", raid_resp.get("output"))
        raid_deadline = time.monotonic() + 12.0
        while time.monotonic() < raid_deadline:
            st = http_get_json(port, "/api/state")
            if int(st.get("activeRaidersCount", 0)) == 0:
                break
            time.sleep(0.3)

        # Sample averageFps after raid/combat gameplay (wait briefly if not yet populated)
        fps_observed = st.get("averageFps") if st.get("averageFps") is not None else st.get("fps")
        if not fps_observed or float(fps_observed) <= 0.0:
            fps_deadline = time.monotonic() + 2.0
            while time.monotonic() < fps_deadline:
                time.sleep(0.25)
                st_fps = http_get_json(port, "/api/state")
                candidate = st_fps.get("averageFps") if st_fps.get("averageFps") is not None else st_fps.get("fps")
                if candidate is not None and float(candidate) > 0.0:
                    fps_observed = candidate
                    st = st_fps
                    break

        # 9. Save / Load round-trip check
        result["saveLoadChecked"] = True
        save_resp = http_post_command(port, "save")
        if save_resp.get("ok"):
            load_resp = http_post_command(port, "load")
            result["saveLoadOk"] = bool(load_resp.get("ok"))
            record("save_load", {"save": save_resp.get("output"), "load": load_resp.get("output")})
            if not result["saveLoadOk"]:
                result["errors"].append(f"load failed: {load_resp.get('output')}")
        else:
            result["saveLoadOk"] = False
            result["errors"].append(f"save failed: {save_resp.get('output')}")
            record("save_load", f"save failed: {save_resp.get('output')}")

        st = http_get_json(port, "/api/state")
        result["resources"] = st.get("resources", {})
        result["maxWallLevel"] = int(st.get("fortifiedWallsMaxLevel", 0))
        final_fps = st.get("averageFps") if st.get("averageFps") is not None else st.get("fps")
        result["fpsObserved"] = fps_observed if (fps_observed and float(fps_observed) > 0.0) else final_fps
        result["peakCrewCount"] = max(result["peakCrewCount"], int(st.get("crewCount", 0)))
        result["passed"] = bool(result["hudReady"] and result["saveLoadOk"] and not result["errors"])
    except Exception as exc:
        result["errors"].append(str(exc))
    finally:
        terminate_process(proc)
        if tmp_dir_ctx is not None:
            tmp_dir_ctx.cleanup()

    return result


def write_reports(
    out_dir: Path,
    speed: int,
    seed: int,
    stage_a: dict[str, Any] | None,
    stage_b: dict[str, Any] | None,
) -> tuple[Path, Path]:
    out_dir.mkdir(parents=True, exist_ok=True)
    generated_utc = datetime.now(timezone.utc).isoformat()

    report = {
        "generatedUtc": generated_utc,
        "speed": speed,
        "seed": seed,
        "stageA": stage_a if stage_a is not None else {"executed": False},
        "stageB": stage_b if stage_b is not None else {"executed": False},
    }

    json_path = out_dir / "PLAYTHROUGH_AI_REPORT.json"
    md_path = out_dir / "PLAYTHROUGH_AI_REPORT.md"

    json_path.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")

    md: list[str] = [
        "# Devil Approaches — Automated Playthrough AI Report",
        "",
        f"- **Generated (UTC):** `{generated_utc}`",
        f"- **Multiplier:** `{speed}x`",
        f"- **Base Seed:** `{seed}`",
        "",
    ]

    if stage_a is not None:
        md.extend(
            [
                "## Stage A — Headless DevilCore Soak (Missions 1..100 & All 10 Bosses)",
                "",
                "| Metric | Value |",
                "|---|---|",
                f"| Total Missions | {stage_a.get('totalMissions', 0)} |",
                f"| Victories | {stage_a.get('victories', 0)} |",
                f"| Defeats | {stage_a.get('defeats', 0)} |",
                f"| Timeouts | {stage_a.get('timeouts', 0)} |",
                f"| Bosses Defeated | {stage_a.get('bossesDefeated', 0)} / {stage_a.get('totalBosses', 0)} |",
                f"| Gates Claimed | {stage_a.get('gatesClaimed', 0)} |",
                f"| All Invariants OK | `{stage_a.get('invariantsAllOk', False)}` |",
                f"| Total Sim Time (s) | {stage_a.get('totalSimSeconds', 0.0):.2f} (avg {stage_a.get('avgSimSeconds', 0.0):.2f}s) |",
                f"| Total Wall Time (ms) | {stage_a.get('totalWallMs', 0.0):.2f} (avg {stage_a.get('avgWallMs', 0.0):.2f}ms) |",
                "",
                "### Boss Encounters (10/10)",
                "",
                "| Mission | Boss ID | Biome | Outcome | Boss Defeated | Boss Dmg | Gate Claimed | Sim (s) | Wall (ms) | Crew | Heart HP | Invariants |",
                "|---:|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|",
            ]
        )
        for b in stage_a.get("bossBreakdown", []):
            md.append(
                f"| {b['missionId']} | `{b['bossId']}` | {b['biome']} | {b['outcome']} | "
                f"{b['bossDefeated']} | {b['bossDamageDealt']} | {b['gateClaimed']} | "
                f"{b['simSeconds']:.1f} | {b['wallMs']:.2f} | {b['finalCrewCount']} | "
                f"{b['finalHeartHp']} | {b['invariantsOk']} |"
            )

        md.extend(
            [
                "",
                "### All Missions (1..100)",
                "",
                "| # | Biome | Boss | Outcome | Sim (s) | Wall (ms) | Crew | Gold | Food | Heart HP | Raids | Gate | Invariants |",
                "|---:|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|",
            ]
        )
        for m in stage_a.get("missions", []):
            boss_lbl = f"`{m['bossId']}`" if m.get("bossId") else "-"
            md.append(
                f"| {m['missionId']} | {m['biome']} | {boss_lbl} | {m['outcome']} | "
                f"{m['simSeconds']:.1f} | {m['wallMs']:.2f} | {m['finalCrewCount']} | "
                f"{m['finalGold']} | {m['finalFood']} | {m['finalHeartHp']} | "
                f"{m['raidsSurvived']} | {m['gateClaimed']} | {m['invariantsOk']} |"
            )
        md.append("")
    else:
        md.extend(["## Stage A — Headless DevilCore Soak", "", "_Skipped._", ""])

    if stage_b is not None:
        res = stage_b.get("resources", {})
        md.extend(
            [
                "## Stage B — Live UE 5.9 Menu-to-Gameplay Driver",
                "",
                "| Metric | Value |",
                "|---|---|",
                f"| Passed | `{stage_b.get('passed', False)}` |",
                f"| Menu Flow Observed | `{' -> '.join(stage_b.get('menuFlowObserved', [])) or 'N/A'}` |",
                f"| HUD Ready | `{stage_b.get('hudReady', False)}` |",
                f"| Crew (Initial -> Peak) | {stage_b.get('initialCrewCount', 0)} -> {stage_b.get('peakCrewCount', 0)} |",
                f"| Spawn Queue Observed | `{stage_b.get('spawnQueueObserved', False)}` |",
                f"| Rooms Built | {stage_b.get('roomsBuiltCount', 0)} |",
                f"| Max Wall Level | {stage_b.get('maxWallLevel', 0)} |",
                f"| Raids Triggered | {stage_b.get('raidsTriggered', 0)} |",
                f"| Save/Load Checked / OK | `{stage_b.get('saveLoadChecked', False)}` / `{stage_b.get('saveLoadOk', False)}` |",
                f"| FPS Observed | `{stage_b.get('fpsObserved', 'N/A')}` |",
                f"| Gold / Cap | {res.get('gold', 'N/A')} / {res.get('goldCap', 'N/A')} |",
                f"| Stone / Cap | {res.get('stone', 'N/A')} / {res.get('stoneCap', 'N/A')} |",
                f"| Ore / Cap | {res.get('ore', 'N/A')} / {res.get('oreCap', 'N/A')} |",
                f"| Timber / Cap | {res.get('timber', 'N/A')} / {res.get('timberCap', 'N/A')} |",
                f"| Food / Consumption/min / Runway (s) | {res.get('food', 'N/A')} / {res.get('foodConsumptionPerMin', 'N/A')} / {res.get('foodRunwaySeconds', 'N/A')} |",
                "",
            ]
        )
        if stage_b.get("errors"):
            md.append("### Stage B Errors")
            md.append("")
            for err in stage_b["errors"]:
                md.append(f"- {err}")
            md.append("")
    else:
        md.extend(["## Stage B — Live UE 5.9 Menu-to-Gameplay Driver", "", "_Skipped._", ""])

    md_path.write_text("\n".join(md) + "\n", encoding="utf-8")
    return json_path, md_path


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--mode", choices=("all", "headless", "live"), default="all")
    parser.add_argument("--speed", type=int, choices=(1, 2, 4), default=4)
    parser.add_argument("--out-dir", type=Path, default=ROOT / "docs/production")
    parser.add_argument("--max-missions", type=int, default=100)
    parser.add_argument("--max-sim-sec", type=float, default=600.0)
    parser.add_argument("--seed", type=int, default=20261227)
    parser.add_argument("--port", type=int, default=None)
    parser.add_argument("--engine", type=Path, default=None)
    parser.add_argument("--live-timeout", type=float, default=90.0)
    args = parser.parse_args()

    out_dir = args.out_dir if args.out_dir.is_absolute() else (ROOT / args.out_dir)

    stage_a: dict[str, Any] | None = None
    stage_b: dict[str, Any] | None = None

    if args.mode in {"all", "headless"}:
        stage_a = run_stage_a_headless(
            speed=args.speed,
            max_missions=args.max_missions,
            max_sim_sec=args.max_sim_sec,
            seed=args.seed,
        )
        print(
            f"[Stage A] Done: {stage_a['victories']}/{stage_a['totalMissions']} Victory, "
            f"{stage_a['defeats']} Defeat, {stage_a['timeouts']} Timeout, "
            f"Bosses {stage_a['bossesDefeated']}/{stage_a['totalBosses']}, "
            f"Invariants={stage_a['invariantsAllOk']}",
            flush=True,
        )

    if args.mode in {"all", "live"}:
        stage_b = run_stage_b_live(
            speed=args.speed,
            engine_root=args.engine,
            attach_port=args.port,
            timeout_sec=args.live_timeout,
        )
        print(
            f"[Stage B] Done: passed={stage_b['passed']}, "
            f"crew {stage_b['initialCrewCount']}->{stage_b['peakCrewCount']}, "
            f"errors={len(stage_b['errors'])}",
            flush=True,
        )

    json_path, md_path = write_reports(out_dir, args.speed, args.seed, stage_a, stage_b)
    print(f"Reports written:\n  {json_path}\n  {md_path}", flush=True)

    # Do not fail on Stage A balance defeats/timeouts; fail only if invariants broke or Stage B failed fatally
    if stage_a is not None and not stage_a.get("invariantsAllOk", False):
        return 2
    if stage_b is not None and not stage_b.get("passed", False):
        return 3
    return 0


if __name__ == "__main__":
    sys.exit(main())
