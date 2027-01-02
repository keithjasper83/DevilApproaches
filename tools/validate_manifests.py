#!/usr/bin/env python3
"""Validate all Devil Approaches data manifests for completeness and invariants."""
from __future__ import annotations
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MANIFESTS = ROOT / "data" / "manifests"


def fail(msg: str) -> None:
    print(f"VALIDATION FAILED: {msg}", file=sys.stderr)
    sys.exit(1)


def main() -> None:
    # 1. Rooms 0-10
    rooms_doc = json.loads((MANIFESTS / "rooms_0_to_10.json").read_text())
    rooms = rooms_doc["rooms"]
    if len(rooms) != 15:
        fail(f"Expected 15 room types, got {len(rooms)}")
    if rooms_doc["max_level"] != 10:
        fail("max_level must be 10")

    research_doc = json.loads((MANIFESTS / "research_tree.json").read_text())
    research_ids = {n["id"] for n in research_doc["nodes"]}

    # Check research DAG acyclicity
    graph = {n["id"]: n["prerequisites"] for n in research_doc["nodes"]}
    for nid, prereqs in graph.items():
        for p in prereqs:
            if p not in research_ids:
                fail(f"Research node {nid} references unknown prereq {p}")
    state: dict[str, int] = {}

    def dfs(u: str) -> None:
        state[u] = 1
        for v in graph[u]:
            if state.get(v, 0) == 1:
                fail(f"Cycle detected in research DAG at {u} -> {v}")
            if state.get(v, 0) == 0:
                dfs(v)
        state[u] = 2

    for nid in graph:
        if state.get(nid, 0) == 0:
            dfs(nid)

    seen_rooms = set()
    total_room_levels = 0
    for r in rooms:
        rid = r["room_id"]
        if rid in seen_rooms:
            fail(f"Duplicate room_id {rid}")
        seen_rooms.add(rid)
        levels = r["levels"]
        if [x["level"] for x in levels] != list(range(11)):
            fail(f"Room {rid} does not contain exact levels 0..10")
        kits = set()
        for entry in levels:
            kits.add(entry["silhouette_kit"])
            req = entry["prerequisite_research"]
            if req is not None and req not in research_ids:
                fail(f"Room {rid} lv{entry['level']} references unknown research {req}")
            for rk, rv in entry["upgrade_cost_milli"].items():
                if rv < 0:
                    fail(f"Negative cost {rk} in {rid} lv{entry['level']}")
        if len(kits) != 11:
            fail(f"Room {rid} has duplicate silhouette kits across levels 0..10")
        total_room_levels += len(levels)

    # 2. Resources
    res_doc = json.loads((MANIFESTS / "resources.json").read_text())
    if len(res_doc["resources"]) < 8:
        fail("Expected at least 8 core resources")

    # 3. Creatures
    creatures_doc = json.loads((MANIFESTS / "creatures.json").read_text())
    recruitable = [c for c in creatures_doc["species"] if c["recruitable"]]
    if len(recruitable) < 15:
        fail(f"Expected >= 15 recruitable species, got {len(recruitable)}")
    for c in recruitable:
        pr = c["progression_routes"]
        if not pr["individual_stat_growth"] or pr["research_unlock"] not in research_ids:
            fail(f"Recruitable species {c['species_id']} missing valid progression route")
        for stat, val in c["base_stats"].items():
            if stat in c["stat_ceilings"] and val > c["stat_ceilings"][stat]:
                fail(f"{c['species_id']}.{stat} base exceeds ceiling")

    # 3b. Unit Portraits manifest & mirrored UFS stage copy
    portraits_path = MANIFESTS / "unit_portraits.json"
    if not portraits_path.is_file():
        fail(f"Missing {portraits_path}")
    portraits_raw = portraits_path.read_text(encoding="utf-8")
    portraits_doc = json.loads(portraits_raw)
    units = portraits_doc.get("units", [])
    if len(units) < 15:
        fail(f"Expected >= 15 unit_portraits entries, got {len(units)}")

    held_tokens = ("CHR_C06_DEVIL_GATE_MASTER", "C06_DEVIL_GATE", "CIN_INTRO_S39_KF")
    cleared_rigs = {
        "CHR_C02_COMMANDER_MASTER",
        "CHR_C03_ARCHIVIST_MASTER",
        "CHR_C04_OVERSEER_MASTER",
        "CHR_C05_ENVOY_MASTER",
        "CREW_01_DELVER",
        "CREW_02_IRONCLAD",
        "CREW_03_VEIN_STALKER",
        "CREW_04_GLYPH_SCRIBE",
        "CREW_05_CINDER_ARBALEST",
        "CREW_06_ASH_MARSHAL",
        "CREW_07_DEEP_SAPPER",
        "CREW_08_RUNESMITH",
        "CREW_09_BLIGHT_ALCHEMIST",
        "CREW_10_CRYPT_WARDEN",
        "CREW_11_HOUND_MASTER",
        "CREW_12_VEIL_WEAVER",
        "CREW_13_IRON_PIONIER",
        "CREW_14_OMEN_SEER",
        "CREW_15_PYRE_EXECUTIONER",
        "ENEMY_SOLDIER",
        "ENEMY_ARCHER",
        "ENEMY_SPELLCASTER",
        "ENEMY_TANK",
        "BOSS_10_BELLBACK",
        "BOSS_20_ROOT_WIDOW",
        "BOSS_30_CINDER_GRAZER",
        "BOSS_40_CHOIR_OF_TEETH",
        "BOSS_50_SALT_REGENT",
        "BOSS_60_LANTERN_MAW",
        "BOSS_70_OSSUARY_ENGINE",
        "BOSS_80_CROWN_OF_MOTHS",
        "BOSS_90_UNDERTOW_SAINT",
        "BOSS_100_HOLLOW_SOVEREIGN",
        "DEVIL_OVERLORD",
    }
    recruitable_ids = {c["species_id"] for c in recruitable}
    seen_species_ids = set()
    seen_enums = set()
    seen_tokens = set()
    seen_assets = set()
    req_fields = (
        "species_id", "species_enum", "spawn_token", "display_name", "short_label",
        "role", "hotkey_badge", "hire_cost_gold", "move_speed_working_cm",
        "move_speed_idle_cm", "target_height_cm", "combat_defender",
        "rig_archetype", "rig_folder", "accent_color", "ring_template",
        "breakout_fx_style", "portrait_asset", "inner_asset", "ring_asset",
        "breakout_asset", "frame_cols", "frame_rows", "fps", "breakout_margin_pct",
    )
    for u in units:
        for f in req_fields:
            if f not in u:
                fail(f"unit_portraits entry {u.get('species_id')} missing field '{f}'")
        sid = u["species_id"]
        if sid not in recruitable_ids:
            fail(f"unit_portraits species_id '{sid}' not found among recruitable species in creatures.json")
        if sid in seen_species_ids:
            fail(f"Duplicate species_id '{sid}' in unit_portraits.json")
        seen_species_ids.add(sid)
        enum_val = u["species_enum"]
        if not isinstance(enum_val, int) or enum_val in seen_enums:
            fail(f"Invalid or duplicate species_enum '{enum_val}' in unit_portraits.json")
        seen_enums.add(enum_val)
        tok = u["spawn_token"]
        if not tok or tok in seen_tokens:
            fail(f"Invalid or duplicate spawn_token '{tok}' in unit_portraits.json")
        seen_tokens.add(tok)
        if u["rig_folder"] not in cleared_rigs:
            fail(f"unit_portraits '{sid}' uses un-cleared rig_folder '{u['rig_folder']}'")
        for k in ("portrait_asset", "inner_asset", "ring_asset", "breakout_asset"):
            av = u[k]
            if av in seen_assets:
                fail(f"Duplicate asset name '{av}' in unit_portraits.json")
            seen_assets.add(av)
        if sid == "sp_ironclad" and u["portrait_asset"] != "ICO_ANIM_Unit_Brute":
            fail("sp_ironclad must preserve portrait_asset == 'ICO_ANIM_Unit_Brute'")
        serialized_u = json.dumps(u).upper()
        for h in held_tokens:
            if h in serialized_u:
                fail(f"Provenance hold violation '{h}' in unit_portraits.json entry '{sid}'")
    if len(seen_species_ids) != len(recruitable_ids):
        missing = sorted(recruitable_ids - seen_species_ids)
        fail(f"unit_portraits.json missing recruitable species: {missing}")

    ufs_portraits_path = ROOT / "unreal" / "DevilApproaches" / "Content" / "DevilApproaches" / "Data" / "unit_portraits.json"
    if not ufs_portraits_path.is_file():
        fail(f"Missing mirrored UFS stage copy at {ufs_portraits_path}")
    if json.loads(ufs_portraits_path.read_text(encoding="utf-8")) != portraits_doc:
        fail(f"Mirrored {ufs_portraits_path} is out of sync with {portraits_path}")

    # 4. Encounters & Campaign
    enc = json.loads((MANIFESTS / "encounters.json").read_text())
    if not enc["forbid_unbreached_interior_spawns"] or enc["early_grace_period_sec"] <= 0:
        fail("Encounter fairness guardrails violated")
    camp = json.loads((MANIFESTS / "campaign.json").read_text())
    if len(camp["acts"]) != 5 or len(camp["endings"]) < 4:
        fail("Expected 5 acts and >= 4 endings")

    # 5. Assets provenance
    assets = json.loads((MANIFESTS / "assets.json").read_text())
    for a in assets["assets"]:
        if a["origin"] == "visual_direction_reference_do_not_ship" and a["status"] == "accepted":
            fail(f"Reference image {a['asset_id']} cannot be accepted as a shippable asset")
        if a["status"] == "accepted" and (a["origin"] != "inference" or not a["source_sha256"]):
            fail(f"Accepted asset {a['asset_id']} violates inference/hash provenance policy")

    print(f"MANIFEST VALIDATION PASS: {len(rooms)} rooms x 11 levels ({total_room_levels} states), "
          f"{len(res_doc['resources'])} resources, {len(creatures_doc['species'])} species "
          f"({len(recruitable)} recruitable), {len(research_ids)} research nodes (acyclic), "
          f"{len(enc['encounter_types'])} encounter types, {len(camp['acts'])} acts, "
          f"{len(assets['assets'])} asset registry records.")


if __name__ == "__main__":
    main()
