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
    if len(recruitable) < 6:
        fail(f"Expected >= 6 recruitable species, got {len(recruitable)}")
    for c in recruitable:
        pr = c["progression_routes"]
        if not pr["individual_stat_growth"] or pr["research_unlock"] not in research_ids:
            fail(f"Recruitable species {c['species_id']} missing valid progression route")
        for stat, val in c["base_stats"].items():
            if stat in c["stat_ceilings"] and val > c["stat_ceilings"][stat]:
                fail(f"{c['species_id']}.{stat} base exceeds ceiling")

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
