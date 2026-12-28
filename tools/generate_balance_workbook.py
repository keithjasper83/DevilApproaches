"""Generate Delver & Wall Upgrade balance workbook from data/manifests/delver_balance.json."""
import csv
import json
from pathlib import Path

bal = json.loads(Path("data/manifests/delver_balance.json").read_text(encoding="utf-8"))
out_dir = Path("docs/production")
out_dir.mkdir(parents=True, exist_ok=True)

rows_levels = [["Level", "Gold_Carry_Capacity", "XP_Required_Next", "Cumulative_XP"]]
cum_xp = 0
for lv in range(1, 11):
    cap = 100 if lv == 1 else (2000 if lv == 10 else 100 + round(1900 * (((lv - 1) / 9.0) ** bal["delver_capacity_curve_exponent"])))
    xp_next = 0 if lv == 10 else round(100 * (2.15 ** (lv - 1)))
    rows_levels.append([lv, cap, xp_next, cum_xp])
    cum_xp += xp_next

rows_walls = [["Target_Level", "Base_Seconds_1_Worker"] + [f"Workers_{w}_Sec" for w in range(2, 11)]]
for lv in range(1, 11):
    base_sec = bal["wall_upgrade_base_seconds_lv1"] + (bal["wall_upgrade_base_seconds_lv10"] - bal["wall_upgrade_base_seconds_lv1"]) * ((lv - 1) / 9.0)
    row = [lv, round(base_sec, 1)]
    for w in range(2, 11):
        rate = 1.0 + bal["shared_work_rate_coeff"] * (w - 1)
        row.append(round(base_sec / rate, 2))
    rows_walls.append(row)

try:
    import openpyxl
    wb = openpyxl.Workbook()
    ws_p = wb.active
    ws_p.title = "Parameters"
    for k, v in bal.items():
        ws_p.append([k, str(v)])
    ws_l = wb.create_sheet("Delver_Levels")
    for r in rows_levels:
        ws_l.append(r)
    ws_w = wb.create_sheet("Wall_Upgrades")
    for r in rows_walls:
        ws_w.append(r)
    ws_m = wb.create_sheet("Missions_1_to_100")
    ws_m.append(["Mission", "Map_Width", "Map_Height", "Enemy_Count", "Raid_Pressure"])
    for m in range(1, 101):
        w = 24 + (m // 4) * 2
        h = 24 + (m // 3) * 2
        enemies = 2 + (m // 5)
        pressure = round(1.0 + 0.04 * (m - 1), 2)
        ws_m.append([m, min(128, w), min(128, h), enemies, pressure])
    bosses_path = Path("data/manifests/campaign_bosses.json")
    if bosses_path.exists():
        boss_data = json.loads(bosses_path.read_text(encoding="utf-8"))
        ws_b = wb.create_sheet("Bosses")
        ws_b.append(["Mission", "Boss", "Max_HP", "Phases", "Vuln_Window_Sec", "Disengage_Reset_Sec", "Practiced_Clear_Sec", "Failed_Attempt_Cost_Gold"])
        for b in boss_data["bosses"]:
            ws_b.append([b["mission"], b["display_name"], b["max_hp"], b["phases"], b["vulnerability_window_sec"], b["disengage_reset_sec"], b["practiced_clear_sec"], b["failed_attempt_cost_gold"]])
    xlsx_path = out_dir / "DELVER_BALANCE.xlsx"
    wb.save(xlsx_path)
    print(f"Generated {xlsx_path}")
except ImportError:
    (out_dir / "DELVER_LEVELS_BALANCE.csv").write_text("\n".join(",".join(map(str, r)) for r in rows_levels), encoding="utf-8")
    (out_dir / "WALL_UPGRADES_BALANCE.csv").write_text("\n".join(",".join(map(str, r)) for r in rows_walls), encoding="utf-8")
    print("openpyxl not installed; generated DELVER_LEVELS_BALANCE.csv and WALL_UPGRADES_BALANCE.csv")
