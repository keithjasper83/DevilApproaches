#!/usr/bin/env python3
"""Alfred-side, fail-closed first-playable inference queue. No external services."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import time
import urllib.request
import urllib.parse
import uuid

from alfred_generate_assets import CONCEPT_JOBS, KEYFRAME_JOBS, build_flux_workflow, build_trellis_workflow

IMAGE = "http://127.0.0.1:8193"
MESH = "http://127.0.0.1:8190"
BLOCKED = {"CHR_C06_DEVIL_GATE_MASTER", "CIN_INTRO_S39_KF"}


def digest(data):
    return hashlib.sha256(data).hexdigest()


def canonical(data):
    return json.dumps(data, sort_keys=True, separators=(",", ":")).encode()


def save(path, data):
    tmp = path.with_suffix(path.suffix + ".tmp")
    tmp.write_bytes(data)
    tmp.replace(path)


def request(url, data=None, content_type="application/json"):
    req = urllib.request.Request(url, data=data, headers={"Content-Type": content_type})
    with urllib.request.urlopen(req, timeout=60) as response:
        return response.read()


def api(base, path, data=None):
    return json.loads(request(base + path, canonical(data) if data is not None else None))


def make_plan():
    jobs = []
    for item in CONCEPT_JOBS + KEYFRAME_JOBS:
        if item["asset_id"] in BLOCKED:
            continue
        aid = item["asset_id"]
        jobs.append(dict(id=aid + ":image", asset_id=aid, kind="image", seed=item["seed"],
                         dependencies=[], workflow=build_flux_workflow(item)))
    for item in CONCEPT_JOBS:
        aid = item["asset_id"]
        if aid in BLOCKED:
            continue
        seed = int(digest(aid.encode())[:8], 16)
        jobs.append(dict(id=aid + ":mesh", asset_id=aid, kind="mesh", seed=seed,
                         dependencies=[aid + ":image"]))
    return jobs


def endpoint(job):
    return IMAGE if job["kind"] == "image" else MESH


def queue_idle():
    for base in (IMAGE, MESH):
        q = api(base, "/queue")
        if not all(isinstance(q.get(k), list) for k in ("queue_running", "queue_pending")):
            raise RuntimeError(f"Unexpected queue response from {base}")
        if q["queue_running"] or q["queue_pending"]:
            raise RuntimeError(f"GPU queue busy at {base}; retry after existing jobs finish")


def check_workflow(base, info, workflow):
    missing = sorted({node["class_type"] for node in workflow.values()} - set(info))
    if missing:
        raise RuntimeError(f"Missing workflow nodes at {base}: {missing}")
    for node in workflow.values():
        inputs = info[node["class_type"]].get("input", {})
        for name, value in node["inputs"].items():
            spec = inputs.get("required", {}).get(name) or inputs.get("optional", {}).get(name)
            if name == "image" and node["class_type"] == "LoadImage":
                continue  # The worker uploads the source image before submitting this workflow.
            if isinstance(value, str) and spec and isinstance(spec[0], list) and value not in spec[0]:
                raise RuntimeError(f"{base}: {node['class_type']}.{name} does not offer {value!r}")


def preflight(root):
    root.mkdir(parents=True, exist_ok=True)
    free = shutil.disk_usage(root).free
    print(f"Storage {root}: {free / 1024**3:.1f} GiB free", flush=True)
    if free < 100 * 1024**3:
        raise RuntimeError("At least 100 GiB free required by Alfred provider manifest")
    for command in (("nvidia-smi", "--query-gpu=name,memory.total,memory.free", "--format=csv"),
                    ("docker", "ps", "--format", "{{.Names}} | {{.Image}} | {{.Status}} | {{.Ports}}")):
        subprocess.run(command, check=True, timeout=30)
    for base, workflow in ((IMAGE, next(j["workflow"] for j in make_plan() if j["kind"] == "image")),
                           (MESH, build_trellis_workflow("preflight.png", "preflight"))):
        check_workflow(base, api(base, "/object_info"), workflow)
        print(f"{base}: workflow nodes and advertised choices OK", flush=True)


def upload_image(path):
    boundary = uuid.uuid4().hex
    name = digest(path.read_bytes()) + ".png"
    body = (f'--{boundary}\r\nContent-Disposition: form-data; name="image"; filename="{name}"\r\n'
            'Content-Type: image/png\r\n\r\n').encode() + path.read_bytes() + (f'\r\n--{boundary}--\r\n').encode()
    meta = json.loads(request(MESH + "/upload/image", body, f"multipart/form-data; boundary={boundary}"))
    return "/".join(x for x in (meta.get("subfolder"), meta["name"]) if x)


def valid_output(kind, data):
    if kind == "image":
        return len(data) > 1000 and data.startswith(b"\x89PNG\r\n\x1a\n")
    return len(data) > 1000 and data[:4] == b"glTF" and int.from_bytes(data[4:8], "little") == 2 and int.from_bytes(data[8:12], "little") == len(data)


def execute(root, limit):
    import fcntl  # Linux-only worker; plan remains portable.
    root.mkdir(parents=True, exist_ok=True)
    with (root / "worker.lock").open("a") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        preflight(root)
        plan = make_plan()
        ledger_path = root / "ledger.json"
        ledger = json.loads(ledger_path.read_bytes()) if ledger_path.exists() else {}
        def persist():
            save(ledger_path, json.dumps(ledger, indent=2).encode())
        count = 0
        for job in plan:
            key = job["id"]
            path = root / (job["asset_id"] + (".png" if job["kind"] == "image" else ".glb"))
            current = ledger.get(key, {})
            if current.get("state") == "reviewing":
                if not path.is_file() or digest(path.read_bytes()) != current.get("output_hash"):
                    raise RuntimeError(f"Missing or changed completed output: {key}")
                continue
            if current.get("state") in {"submitting", "failed"}:
                raise RuntimeError(f"Manual reconciliation required before retry: {key}")
            if limit and count >= limit:
                break
            if any(ledger.get(dep, {}).get("state") != "reviewing" for dep in job["dependencies"]):
                raise RuntimeError(f"Unfinished dependency: {key}")
            base = endpoint(job)
            if current.get("state") != "running":
                queue_idle()
                source_hash = None
                if job["kind"] == "mesh":
                    source = root / (job["asset_id"] + ".png")
                    source_hash = digest(source.read_bytes())
                    uploaded = upload_image(source)
                    wf = build_trellis_workflow(uploaded, "devil_approaches_batch/" + job["asset_id"], seed=job["seed"])
                else:
                    wf = job["workflow"]
                current = ledger[key] = dict(state="submitting", seed=job["seed"], workflow=wf,
                    input_hash=digest(canonical(wf)), source_hash=source_hash, provider=base,
                    started=time.time(), license="unverified_pending_review")
                persist()  # If submission outcome is ambiguous, do not blindly enqueue a duplicate.
                current.update(state="running", prompt_id=api(base, "/prompt", {"prompt": wf})["prompt_id"])
                persist()
            pid = current["prompt_id"]
            print(f"{key}: {pid}", flush=True)
            deadline = time.monotonic() + 3600
            while time.monotonic() < deadline:
                history = api(base, "/history/" + urllib.parse.quote(pid, safe="")).get(pid)
                if history:
                    status = history.get("status", {})
                    if status.get("status_str") == "error":
                        current.update(state="failed", failure=status)
                        persist()
                        raise RuntimeError(f"Provider failed: {key}")
                    node = history.get("outputs", {}).get("12" if job["kind"] == "image" else "322", {})
                    candidates = [x for k in ("3d", "gltf", "models", "files", "images") for x in node.get(k, [])
                                  if isinstance(x, dict) and "filename" in x]
                    if candidates:
                        meta = candidates[0]
                        blob = request(base + "/view?" + urllib.parse.urlencode({"filename": meta["filename"],
                            "subfolder": meta.get("subfolder", ""), "type": meta.get("type", "output")}))
                        if not valid_output(job["kind"], blob):
                            current.update(state="failed", failure="invalid_output_header")
                            persist()
                            raise RuntimeError(f"Invalid output format: {key}")
                        save(path, blob)
                        current.update(state="reviewing", output_hash=digest(blob), bytes=len(blob),
                                       compute_seconds=time.time() - current["started"], output=path.name)
                        persist()
                        count += 1
                        break
                time.sleep(3)
            else:
                raise TimeoutError(f"{key}: saved prompt ID; resume polling with run")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("mode", choices=("plan", "preflight", "run"))
    parser.add_argument("--root", type=Path, default=Path.home() / "devil-approaches-batch" / "outputs")
    parser.add_argument("--limit", type=int, default=0, help="Maximum new completions (0 = all)")
    args = parser.parse_args()
    if args.limit < 0:
        parser.error("--limit must not be negative")
    if args.mode == "plan":
        print(json.dumps({"jobs": make_plan(), "blocked": sorted(BLOCKED)}, indent=2))
    elif args.mode == "preflight":
        preflight(args.root)
        queue_idle()
    else:
        execute(args.root, args.limit)


if __name__ == "__main__":
    main()
