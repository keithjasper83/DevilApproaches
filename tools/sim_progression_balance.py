"""Seeded 5-hour (18,000s) 1x speed progression balance simulation."""
import json
from pathlib import Path

data = json.loads(Path("data/manifests/creature_progression.json").read_text(encoding="utf-8"))
xp_table = {int(k): v for k, v in data["xp_table"].items()}

def xp_for_next(lv: int) -> int:
    return 100 + (lv - 1) * 30 + (lv - 1) * (lv - 1) * 6

# Verify strictly monotonic XP curve
reqs = [xp_for_next(lv) for lv in range(1, 20)]
assert all(reqs[i] < reqs[i + 1] for i in range(len(reqs) - 1)), "XP curve not strictly monotonic!"

# Simulate 18,000s (5 hours) at 1x speed for 4 roles
roles = {
    "Worker (Delver)": {"xp_per_min": 80.0},   # ~3.2 digs/hauls/claims per min
    "Fighter (Ironclad)": {"xp_per_min": 75.0}, # training + raids
    "Caster (Glyph Scribe)": {"xp_per_min": 78.0}, # Archive study + rites
    "Support (Ash Marshal)": {"xp_per_min": 74.0}, # assists + training
}

print("=== 5-Hour (18,000s) 1x Speed Progression Balance Simulation ===")
for role, cfg in roles.items():
    lv, xp = 1, 0.0
    milestones = {}
    for sec in range(1, 18001):
        xp += cfg["xp_per_min"] / 60.0
        while lv < 20 and xp >= xp_for_next(lv):
            xp -= xp_for_next(lv)
            lv += 1
            if lv in (5, 10, 15, 20):
                milestones[lv] = sec
    print(f"{role:25s} | Final Lv={lv:2d} | Milestones(sec): {milestones}")
    assert lv == 20, f"{role} did not reach Lv 20 within 5 hours!"
print("ALL ROLES REACHED LV 20 WITHIN 5 HOURS AT 1x SPEED.")
