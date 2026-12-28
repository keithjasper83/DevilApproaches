#!/usr/bin/env python3
"""Generate Devil Approaches concept images, hero keyframes, and TRELLIS.2 PBR 3D GLBs on Alfred.

Uses Alfred's live ComfyUI endpoints via SSH port forwarding / remote execution:
  - 127.0.0.1:8193 (FLUX.3 Klein int8) for concept sheets & cinematic keyframes
  - 127.0.0.1:8190 (TRELLIS.2 int8) for textured PBR .glb 3D assets

No credentials are stored in this file. Outputs are stored in DEVIL_MASTERS_ROOT
(default: M:\\DevilApproaches_Masters on Windows or ./masters fallback).
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import subprocess
import sys
import time
from pathlib import Path
from typing import Any

REMOTE_HOST = "alfred"
FLUX_URL = "http://127.0.0.1:8193"
TRELLIS_URL = "http://127.0.0.1:8190"

CONCEPT_JOBS: list[dict[str, Any]] = [
    {
        "asset_id": "ENV_LIMESTONE_WALL_MOD_01",
        "kind": "concept_3d_input",
        "width": 1024,
        "height": 1024,
        "seed": 41001,
        "filename": "ENV_LIMESTONE_WALL_MOD_01.png",
        "prompt": (
            "Single modular dark gothic carved limestone dungeon wall panel, 2m wide by 3m tall, "
            "heavy weathered masonry blocks with iron corner brackets and carved pointed arch relief, "
            "damp slate-grey stone with subtle soot and moss grime, centered isolated object, "
            "flat neutral dark charcoal studio background, even soft diffused lighting, orthographic front three-quarter view, "
            "game asset turnaround reference, photorealistic PBR material detail, no floor shadow clutter, no text"
        ),
        "negative": "text, watermark, people, multiple separate objects, glowing neon, cartoon, low poly, blurry, messy background",
    },
    {
        "asset_id": "ENV_BASALT_PILLAR_01",
        "kind": "concept_3d_input",
        "width": 1024,
        "height": 1024,
        "seed": 41002,
        "filename": "ENV_BASALT_PILLAR_01.png",
        "prompt": (
            "Single tall ribbed gothic basalt dungeon pillar with octagonal plinth base and forged iron strap bands, "
            "mounted unlit iron torch sconce bracket halfway up, dark volcanic grey stone with chipped bevel edges, "
            "centered isolated full-height object, flat neutral dark grey studio background, soft even lighting, "
            "three-quarter product view, photorealistic game asset reference, no text"
        ),
        "negative": "text, watermark, people, fire flames obscuring silhouette, cartoon, blurry, cluttered background",
    },
    {
        "asset_id": "ENV_ORE_VEIN_01",
        "kind": "concept_3d_input",
        "width": 1024,
        "height": 1024,
        "seed": 41003,
        "filename": "ENV_ORE_VEIN_01.png",
        "prompt": (
            "Single jagged subterranean rock cluster embedded with gleaming raw iron and warm amber-gold ore crystal veins, "
            "dark slate basalt matrix with sharp fractured cleavage planes, centered isolated game prop, "
            "flat neutral dark grey studio background, clean diffused lighting, three-quarter view, photorealistic PBR detail, no text"
        ),
        "negative": "text, watermark, people, floating debris, cartoon, blurry, neon sci-fi glow",
    },
    {
        "asset_id": "PROP_GATE_COLOSSUS_BRAZIER_01",
        "kind": "concept_3d_input",
        "width": 1024,
        "height": 1024,
        "seed": 41004,
        "filename": "PROP_GATE_COLOSSUS_BRAZIER_01.png",
        "prompt": (
            "Single heavy wrought-iron gothic floor brazier with tripod clawed legs, riveted fire bowl, "
            "short draped iron chain links, charred coal bed with subtle warm ember glow inside bowl, "
            "dark blackened iron with worn metallic edges, centered isolated game prop, flat neutral dark grey studio background, "
            "three-quarter view, photorealistic PBR detail, no text"
        ),
        "negative": "text, watermark, people, huge smoke cloud blocking shape, cartoon, blurry, cluttered scene",
    },
    {
        "asset_id": "CHR_C04_OVERSEER_MASTER",
        "kind": "concept_3d_input",
        "width": 1024,
        "height": 1024,
        "seed": 42004,
        "filename": "CHR_C04_OVERSEER_MASTER.png",
        "prompt": (
            "Full body dark gothic underground worker overseer character, sturdy humanoid build in weathered leather apron "
            "over charcoal wool tunic, riveted iron shoulder pauldrons, heavy iron-toed boots, hooded cowl shadowed face, "
            "carrying a forged iron pick-hammer at side, neutral A-pose standing straight, centered isolated character, "
            "flat neutral medium-dark grey studio background, even diffused studio lighting, photorealistic dark fantasy game character, no text"
        ),
        "negative": "text, watermark, cropped feet, cropped head, action pose, cartoon, anime, glowing neon, cluttered background",
    },
    {
        "asset_id": "CHR_C02_COMMANDER_MASTER",
        "kind": "concept_3d_input",
        "width": 1024,
        "height": 1024,
        "seed": 42002,
        "filename": "CHR_C02_COMMANDER_MASTER.png",
        "prompt": (
            "Full body veteran dark gothic dungeon commander character, scarred weathered plate armor in blackened steel, "
            "tattered deep oxblood crimson shoulder cloak, horned iron half-helm, broad leather belt with chain insignia, "
            "neutral standing A-pose, centered isolated character, flat neutral medium-dark grey studio background, "
            "even diffused lighting, photorealistic mature dark fantasy game asset, no text"
        ),
        "negative": "text, watermark, cropped feet, cropped head, cartoon, anime, bright glossy fantasy, cluttered background",
    },
    {
        "asset_id": "CHR_C03_ARCHIVIST_MASTER",
        "kind": "concept_3d_input",
        "width": 1024,
        "height": 1024,
        "seed": 42003,
        "filename": "CHR_C03_ARCHIVIST_MASTER.png",
        "prompt": (
            "Full body gothic guild archivist scholar character, heavy dark slate-black layered robes with brass clasps, "
            "high collar, leather satchel with rolled vellum scrolls and small chained grimoire at hip, "
            "pale gaunt face with subtle spectacles, neutral standing A-pose, centered isolated character, "
            "flat neutral medium-dark grey studio background, even studio lighting, photorealistic dark fantasy game character, no text"
        ),
        "negative": "text, watermark, cropped feet, cropped head, cartoon, anime, neon magic, cluttered background",
    },
    {
        "asset_id": "CHR_C05_ENVOY_MASTER",
        "kind": "concept_3d_input",
        "width": 1024,
        "height": 1024,
        "seed": 42005,
        "filename": "CHR_C05_ENVOY_MASTER.png",
        "prompt": (
            "Full body surface kingdom gothic envoy emissary character, tall slender silhouette in long bone-ivory and ash-grey "
            "embroidered inquisitorial coat with dark bronze filigree, smooth silver-iron half-mask concealing eyes, "
            "high boots, neutral standing A-pose, centered isolated character, flat neutral medium-dark grey studio background, "
            "even studio lighting, photorealistic mature dark fantasy game character, no text"
        ),
        "negative": "text, watermark, cropped feet, cropped head, cartoon, anime, neon, cluttered background",
    },
    {
        "asset_id": "CHR_C06_DEVIL_GATE_MASTER",
        "kind": "concept_3d_input",
        "width": 1024,
        "height": 1024,
        "seed": 42006,
        "filename": "CHR_C06_DEVIL_GATE_MASTER.png",
        "prompt": (
            "Original towering dark gothic demon colossus emerging from broken iron chains, monumental ancient obsidian "
            "and cracked ember-lit armor torso, curved asymmetric volcanic horns, heavy iron shackle cuffs, "
            "smoldering forge-red fissures inside chest ribs, solemn terrifying posture, centered isolated character, "
            "flat neutral dark charcoal studio background, dramatic yet readable lighting, photorealistic dark fantasy boss asset, no text"
        ),
        "negative": "text, watermark, cartoon, anime, neon purple, cluttered background, cropped head",
    },
]

KEYFRAME_JOBS: list[dict[str, Any]] = [
    {
        "asset_id": "CIN_INTRO_S01_KF",
        "kind": "cinematic_keyframe",
        "width": 1024,
        "height": 576,
        "seed": 50001,
        "filename": "CIN_INTRO_S01_KF.png",
        "prompt": (
            "Widescreen 35mm dark gothic cinema still, vast subterranean limestone cavern cathedral beneath mountain roots, "
            "monumental carved stone archways disappearing into cold blue-grey mist, distant pinpoint ember torches reflecting on wet slate floor, "
            "solemn oppressive scale, moody chiaroscuro lighting, photorealistic Unreal Engine 5.9 film frame, no text"
        ),
        "negative": "text, subtitles, watermark, cartoon, anime, bright daylight, neon sci-fi",
    },
    {
        "asset_id": "CIN_INTRO_S10_KF",
        "kind": "cinematic_keyframe",
        "width": 1024,
        "height": 576,
        "seed": 50010,
        "filename": "CIN_INTRO_S10_KF.png",
        "prompt": (
            "Widescreen 35mm dark gothic cinema still, subterranean workers hauling iron ore carts along timber-braced tunnel "
            "past glowing coal braziers, wet carved stone walls, floating dust motes in warm amber shaft lighting, "
            "gritty medieval industrial underground kingdom, photorealistic film frame, no text"
        ),
        "negative": "text, subtitles, watermark, cartoon, anime, modern hardhats, neon",
    },
    {
        "asset_id": "CIN_INTRO_S20_KF",
        "kind": "cinematic_keyframe",
        "width": 1024,
        "height": 576,
        "seed": 50020,
        "filename": "CIN_INTRO_S20_KF.png",
        "prompt": (
            "Widescreen 35mm dark gothic cinema still, subterranean archive chamber lined with towering oak and iron shelves of chained tomes, "
            "hooded archivist leaning over candlelit stone map table, cool moonless shadow contrasting warm tallow flame, "
            "atmospheric film grain, photorealistic dark fantasy cinema, no text"
        ),
        "negative": "text, subtitles, watermark, cartoon, anime, modern computers, bright lighting",
    },
    {
        "asset_id": "CIN_INTRO_S30_KF",
        "kind": "cinematic_keyframe",
        "width": 1024,
        "height": 576,
        "seed": 50030,
        "filename": "CIN_INTRO_S30_KF.png",
        "prompt": (
            "Widescreen 35mm dark gothic cinema still, underground garrison gatehouse under siege, veteran commander in blackened plate "
            "and tattered oxblood cloak gripping halberd behind lowered iron portcullis, ember sparks drifting through choking smoke, "
            "torchlight rim on wet armor, photorealistic dark fantasy war film frame, no text"
        ),
        "negative": "text, subtitles, watermark, cartoon, anime, guns, laser beams",
    },
    {
        "asset_id": "CIN_INTRO_S39_KF",
        "kind": "cinematic_keyframe",
        "width": 1024,
        "height": 576,
        "seed": 50039,
        "filename": "CIN_INTRO_S39_KF.png",
        "prompt": (
            "Widescreen 35mm dark gothic cinema climax still, colossal ancient iron portcullis gate deep beneath a volcanic cathedral vault, "
            "massive anchor chains trembling under immense weight, silhouette of a towering horned colossus emerging behind iron bars "
            "backlit by molten amber-crimson furnace glow and drifting ash, tiny lone sentry in foreground for colossal scale, "
            "photorealistic Unreal Engine 5.9 film frame, dramatic chiaroscuro, no text"
        ),
        "negative": "text, subtitles, watermark, cartoon, anime, neon purple, bright cheerful lighting",
    },
]

MESH_ASSETS = [
    "ENV_LIMESTONE_WALL_MOD_01",
    "ENV_BASALT_PILLAR_01",
    "ENV_ORE_VEIN_01",
    "PROP_GATE_COLOSSUS_BRAZIER_01",
    "CHR_C04_OVERSEER_MASTER",
    "CHR_C02_COMMANDER_MASTER",
    "CHR_C03_ARCHIVIST_MASTER",
    "CHR_C05_ENVOY_MASTER",
    "CHR_C06_DEVIL_GATE_MASTER",
]


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def run_remote_python(script: str, timeout: int = 900) -> str:
    proc = subprocess.run(
        ["ssh", "-o", "BatchMode=yes", REMOTE_HOST, "python3", "-"],
        input=script,
        text=True,
        capture_output=True,
        timeout=timeout,
    )
    if proc.returncode != 0:
        raise RuntimeError(f"Remote script failed ({proc.returncode}):\nSTDOUT:\n{proc.stdout}\nSTDERR:\n{proc.stderr}")
    return proc.stdout


def build_flux_workflow(job: dict[str, Any]) -> dict[str, Any]:
    prefix = f"devil_approaches/{job['asset_id']}"
    return {
        "1": {"class_type": "UNETLoader", "inputs": {"unet_name": "flux3-image-klein-int8-convrot.safetensors", "weight_dtype": "default"}},
        "2": {"class_type": "CLIPLoader", "inputs": {"clip_name": "qwen3vl_4b_int8_convrot.safetensors", "type": "flux3", "device": "default"}},
        "3": {"class_type": "VAELoader", "inputs": {"vae_name": "flux2-vae.safetensors"}},
        "6": {"class_type": "EmptySD3LatentImage", "inputs": {"width": job["width"], "height": job["height"], "batch_size": 1}},
        "7": {"class_type": "CLIPTextEncode", "inputs": {"text": job["prompt"], "clip": ["2", 0]}},
        "8": {"class_type": "CLIPTextEncode", "inputs": {"text": job["negative"], "clip": ["2", 0]}},
        "10": {
            "class_type": "KSampler",
            "inputs": {
                "seed": job["seed"],
                "steps": 20,
                "cfg": 1.0,
                "sampler_name": "euler",
                "scheduler": "simple",
                "denoise": 1.0,
                "model": ["1", 0],
                "positive": ["7", 0],
                "negative": ["8", 0],
                "latent_image": ["6", 0],
            },
        },
        "11": {"class_type": "VAEDecode", "inputs": {"samples": ["10", 0], "vae": ["3", 0]}},
        "12": {"class_type": "SaveImage", "inputs": {"filename_prefix": prefix, "images": ["11", 0]}},
    }


def generate_images(jobs: list[dict[str, Any]], out_dir: Path, preview_dir: Path | None) -> list[dict[str, Any]]:
    out_dir.mkdir(parents=True, exist_ok=True)
    if preview_dir:
        preview_dir.mkdir(parents=True, exist_ok=True)

    results: list[dict[str, Any]] = []
    for job in jobs:
        dest = out_dir / job["filename"]
        if dest.exists() and dest.stat().st_size > 1000:
            digest = sha256_file(dest)
            print(f"[SKIP] {job['asset_id']} already exists ({dest.stat().st_size} bytes, sha256={digest[:12]}...)")
            results.append({"asset_id": job["asset_id"], "kind": job["kind"], "path": str(dest), "sha256": digest, "seed": job["seed"], "model": "flux3-image-klein-int8-convrot.safetensors", "bytes": dest.stat().st_size})
            continue

        print(f"[GEN IMG] {job['asset_id']} ({job['width']}x{job['height']}, seed={job['seed']})...")
        wf = build_flux_workflow(job)
        remote_code = f"""
import json, time, urllib.request, urllib.parse
url = {FLUX_URL!r}
wf = json.loads({json.dumps(json.dumps(wf))})
req = urllib.request.Request(
    url + "/prompt",
    data=json.dumps({{"prompt": wf}}).encode("utf-8"),
    headers={{"Content-Type": "application/json"}},
)
resp = json.loads(urllib.request.urlopen(req, timeout=30).read())
pid = resp["prompt_id"]
for _ in range(300):
    hist = json.loads(urllib.request.urlopen(url + "/history/" + pid, timeout=30).read())
    if pid in hist:
        status = hist[pid].get("status", {{}})
        if status.get("status_str") == "error":
            raise RuntimeError(json.dumps(status))
        imgs = hist[pid].get("outputs", {{}}).get("12", {{}}).get("images", [])
        if imgs:
            print(json.dumps(imgs[0]))
            break
    time.sleep(1.5)
else:
    raise TimeoutError("ComfyUI prompt timed out: " + pid)
"""
        t0 = time.time()
        out = run_remote_python(remote_code, timeout=600).strip().splitlines()[-1]
        img_meta = json.loads(out)
        q = f"filename={img_meta['filename']}&subfolder={img_meta.get('subfolder','')}&type={img_meta.get('type','output')}"
        dl = subprocess.run(
            ["ssh", "-o", "BatchMode=yes", REMOTE_HOST, f"curl -sf '{FLUX_URL}/view?{q}'"],
            capture_output=True,
            timeout=120,
        )
        if dl.returncode != 0 or len(dl.stdout) < 1000:
            raise RuntimeError(f"Failed downloading {job['asset_id']}: rc={dl.returncode}, bytes={len(dl.stdout)}")
        dest.write_bytes(dl.stdout)
        if preview_dir:
            (preview_dir / job["filename"]).write_bytes(dl.stdout)
        digest = sha256_file(dest)
        elapsed = time.time() - t0
        print(f"  [OK] {dest.name} ({len(dl.stdout)} bytes, {elapsed:.1f}s, sha256={digest[:12]}...)")
        results.append({
            "asset_id": job["asset_id"],
            "kind": job["kind"],
            "path": str(dest),
            "sha256": digest,
            "seed": job["seed"],
            "model": "flux3-image-klein-int8-convrot.safetensors",
            "bytes": len(dl.stdout),
        })
    return results


def build_trellis_workflow(input_filename: str, prefix: str, seed: int = 42, target_faces: int = 25000, tex_size: int = 1024) -> dict[str, Any]:
    return {
        "3": {"class_type": "KSampler", "inputs": {"seed": seed + 14, "steps": 12, "cfg": 7.5, "sampler_name": "euler", "scheduler": "normal", "denoise": 1.0, "model": ["108", 0], "positive": ["314", 0], "negative": ["315", 0], "latent_image": ["87", 0]}},
        "4": {"class_type": "VoxelToMesh", "inputs": {"algorithm": "basic", "threshold": 0.6, "voxel": ["119", 0]}},
        "12": {"class_type": "KSampler", "inputs": {"seed": seed + 1, "steps": 12, "cfg": 1.0, "sampler_name": "euler", "scheduler": "normal", "denoise": 1.0, "model": ["318", 0], "positive": ["98", 0], "negative": ["98", 1], "latent_image": ["98", 2]}},
        "15": {"class_type": "CLIPVisionLoader", "inputs": {"clip_name": "dino_v3_L_naf_fp32.safetensors"}},
        "18": {"class_type": "KSampler", "inputs": {"seed": seed, "steps": 20, "cfg": 7.5, "sampler_name": "euler", "scheduler": "normal", "denoise": 1.0, "model": ["126", 0], "positive": ["91", 0], "negative": ["91", 1], "latent_image": ["91", 2]}},
        "40": {"class_type": "UNETLoader", "inputs": {"unet_name": "trellis_2_int8_convrot.safetensors", "weight_dtype": "default"}},
        "55": {"class_type": "LoadMoGeModel", "inputs": {"model_name": "moge_2_vitl_normal_fp16.safetensors"}},
        "56": {"class_type": "MoGeInference", "inputs": {"resolution_level": 9, "fov_x_degrees": 0.0, "batch_size": 4, "force_projection": True, "apply_mask": True, "refine_steps": 3, "moge_model": ["55", 0], "image": ["302", 0]}},
        "87": {"class_type": "EmptyTrellis2LatentStructure", "inputs": {"batch_size": 1}},
        "91": {"class_type": "Trellis2ShapeStage", "inputs": {"positive": ["314", 0], "negative": ["315", 0], "voxel": ["119", 0]}},
        "92": {"class_type": "VaeDecodeShapeTrellis", "inputs": {"samples": ["18", 0], "vae": ["117", 0]}},
        "93": {"class_type": "VaeDecodeTextureTrellis", "inputs": {"samples": ["12", 0], "vae": ["118", 0], "shape_subdivides": ["92", 1]}},
        "98": {"class_type": "Trellis2TextureStage", "inputs": {"positive": ["91", 0], "negative": ["91", 1], "shape_latent": ["18", 0]}},
        "108": {"class_type": "ModelSamplingSD3", "inputs": {"shift": 5.0, "model": ["125", 0]}},
        "117": {"class_type": "VAELoader", "inputs": {"vae_name": "trellis_2_shape_vae_bf16.safetensors"}},
        "118": {"class_type": "VAELoader", "inputs": {"vae_name": "trellis_2_texture_vae_bf16.safetensors"}},
        "119": {"class_type": "VaeDecodeStructureTrellis2", "inputs": {"resolution": "32", "samples": ["3", 0], "vae": ["117", 0]}},
        "122": {"class_type": "LoadImage", "inputs": {"image": input_filename}},
        "125": {"class_type": "RescaleCFG", "inputs": {"multiplier": 0.7, "model": ["199", 0]}},
        "126": {"class_type": "RescaleCFG", "inputs": {"multiplier": 0.5, "model": ["279", 0]}},
        "147": {"class_type": "BakeTextureFromVoxel", "inputs": {"texture_size": ["288", 0], "mesh": ["196", 0], "voxel_colors": ["93", 0], "reference_mesh": ["92", 0]}},
        "164": {"class_type": "PreviewImage", "inputs": {"images": ["147", 0]}},
        "186": {"class_type": "DecimateMesh", "inputs": {"target_face_count": target_faces, "placement_mode": "midpoint", "mesh": ["241", 0]}},
        "192": {"class_type": "RemoveBackground", "inputs": {"bg_removal_model": ["193", 0], "image": ["122", 0]}},
        "193": {"class_type": "LoadBackgroundRemovalModel", "inputs": {"bg_removal_name": "birefnet.safetensors"}},
        "196": {"class_type": "UnwrapMesh", "inputs": {"segmenter": "pec", "resolution": ["288", 0], "padding": 1, "weld_distance": 0.0002, "mesh": ["238", 0]}},
        "199": {"class_type": "CFGOverride", "inputs": {"cfg": 1.0, "start_percent": 0.667, "end_percent": 1.0, "model": ["318", 0]}},
        "202": {"class_type": "GetMeshInfo", "inputs": {"mesh": ["92", 0]}},
        "207": {"class_type": "PreviewImage", "inputs": {"images": ["147", 1]}},
        "208": {"class_type": "PreviewImage", "inputs": {"images": ["147", 2]}},
        "210": {"class_type": "ApplyTextureToMesh", "inputs": {"mesh": ["196", 0], "base_color": ["164", 0], "metallic": ["207", 0], "roughness": ["208", 0], "occlusion": ["235", 0], "normal_map": ["226", 0]}},
        "224": {"class_type": "BakeNormalMapFromMesh", "inputs": {"resolution": tex_size, "cage_distance": 0.05, "ignore_backfaces": True, "low_poly": ["196", 0], "high_poly": ["241", 0]}},
        "226": {"class_type": "PreviewImage", "inputs": {"images": ["224", 0]}},
        "233": {"class_type": "BakeAmbientOcclusion", "inputs": {"resolution": tex_size, "samples": 32, "max_distance": 0.71, "strength": 1.0, "bias": 0.01, "low_poly": ["196", 0], "high_poly": ["241", 0]}},
        "235": {"class_type": "PreviewImage", "inputs": {"images": ["233", 0]}},
        "238": {"class_type": "MeshSmoothNormals", "inputs": {"crease_angle": 180.0, "mesh": ["186", 0]}},
        "241": {"class_type": "RemeshMesh", "inputs": {"resolution": 512, "sign_mode": "solid", "sign_mode.fill": 20.0, "sign_mode.qef": False, "band": 1.0, "project_back": 0.0, "fix_poles": False, "smooth_iters": 16, "drop_small_components": 0.01, "precluster_max_verts": 20000000, "mesh": ["202", 0]}},
        "242": {"class_type": "MoGeGeometryToFOV", "inputs": {"axis": "horizontal", "unit": "degrees", "moge_geometry": ["56", 0]}},
        "248": {"class_type": "ComfySwitchNode", "inputs": {"switch": True, "on_false": ["122", 1], "on_true": ["192", 0]}},
        "260": {"class_type": "MeshSmoothNormals", "inputs": {"crease_angle": 180.0, "mesh": ["210", 0]}},
        "279": {"class_type": "CFGOverride", "inputs": {"cfg": 1.0, "start_percent": 0.769, "end_percent": 1.0, "model": ["318", 0]}},
        "285": {"class_type": "MeshToFile3D", "inputs": {"mesh": ["260", 0]}},
        "288": {"class_type": "PrimitiveInt", "inputs": {"value": tex_size}},
        "298": {"class_type": "Pixal3DConditioning", "inputs": {"camera_angle_x": ["242", 0], "clip_vision_model": ["15", 0], "image": ["302", 0]}},
        "299": {"class_type": "Trellis2Conditioning", "inputs": {"clip_vision_model": ["15", 0], "image": ["302", 0]}},
        "302": {"class_type": "PreviewImage", "inputs": {"images": ["312", 0]}},
        "303": {"class_type": "MaskPreview", "inputs": {"mask": ["248", 0]}},
        "312": {"class_type": "ImageCropToMask", "inputs": {"width": 1024, "height": 1024, "pad_factor": 1.1, "grow_mask": 0, "background": "#000000", "images": ["122", 0], "masks": ["303", 0]}},
        "314": {"class_type": "ComfySwitchNode", "inputs": {"switch": ["316", 0], "on_false": ["298", 0], "on_true": ["299", 0]}},
        "315": {"class_type": "ComfySwitchNode", "inputs": {"switch": ["316", 0], "on_false": ["298", 1], "on_true": ["299", 1]}},
        "316": {"class_type": "PrimitiveBoolean", "inputs": {"value": True}},
        "318": {"class_type": "ComfySwitchNode", "inputs": {"switch": ["316", 0], "on_false": ["319", 0], "on_true": ["40", 0]}},
        "319": {"class_type": "UNETLoader", "inputs": {"unet_name": "pixal3d_int8_convrot.safetensors", "weight_dtype": "default"}},
        "322": {
            "class_type": "Save3DAdvanced",
            "inputs": {
                "filename_prefix": prefix,
                "viewport_state": {
                    "image": "",
                    "mask": "",
                    "normal": "",
                    "camera_info": {
                        "position": {"x": 10, "y": 10, "z": 10},
                        "target": {"x": 0, "y": 0, "z": 0},
                        "zoom": 1,
                        "cameraType": "perspective",
                        "quaternion": {"x": -0.279848, "y": 0.364705, "z": 0.115917, "w": 0.880476},
                        "fov": 35,
                        "aspect": 1,
                        "near": 0.01,
                        "far": 10000,
                        "frustum": {"left": -5, "right": 5, "top": 5, "bottom": -5},
                    },
                    "recording": "",
                    "model_3d_info": [],
                },
                "width": 1024,
                "height": 1024,
                "model_3d": ["285", 0],
            },
        },
    }


def generate_meshes(asset_ids: list[str], img_dir: Path, mesh_dir: Path) -> list[dict[str, Any]]:
    mesh_dir.mkdir(parents=True, exist_ok=True)
    results: list[dict[str, Any]] = []

    for aid in asset_ids:
        img_path = img_dir / f"{aid}.png"
        if not img_path.exists():
            print(f"[SKIP MESH] Missing input image: {img_path}")
            continue
        glb_path = mesh_dir / f"{aid}.glb"
        if glb_path.exists() and glb_path.stat().st_size > 10000:
            digest = sha256_file(glb_path)
            print(f"[SKIP MESH] {aid}.glb already exists ({glb_path.stat().st_size} bytes, sha256={digest[:12]}...)")
            results.append({"asset_id": aid, "kind": "mesh_glb", "path": str(glb_path), "sha256": digest, "seed": 42, "model": "trellis_2_int8_convrot.safetensors", "bytes": glb_path.stat().st_size})
            continue

        print(f"[GEN 3D] {aid} via TRELLIS.2 on Alfred...")
        # Upload PNG to Alfred /tmp then POST to ComfyUI /upload/image
        up_name = f"da_{aid}.png"
        up_proc = subprocess.run(
            ["ssh", "-o", "BatchMode=yes", REMOTE_HOST, f"cat > /tmp/{up_name} && curl -sf -F 'image=@/tmp/{up_name}' -F 'overwrite=true' '{TRELLIS_URL}/upload/image'"],
            input=img_path.read_bytes(),
            capture_output=True,
            timeout=120,
        )
        if up_proc.returncode != 0:
            raise RuntimeError(f"Upload failed for {aid}: {up_proc.stderr.decode(errors='replace')}")
        uploaded_info = json.loads(up_proc.stdout.decode())
        comfy_name = uploaded_info.get("name", up_name)

        wf = build_trellis_workflow(comfy_name, f"devil_approaches/{aid}", seed=42)
        remote_code = f"""
import json, time, urllib.request
url = {TRELLIS_URL!r}
wf = json.loads({json.dumps(json.dumps(wf))})
req = urllib.request.Request(
    url + "/prompt",
    data=json.dumps({{"prompt": wf}}).encode("utf-8"),
    headers={{"Content-Type": "application/json"}},
)
resp = json.loads(urllib.request.urlopen(req, timeout=30).read())
pid = resp["prompt_id"]
for _ in range(450):
    hist = json.loads(urllib.request.urlopen(url + "/history/" + pid, timeout=30).read())
    if pid in hist:
        status = hist[pid].get("status", {{}})
        if status.get("status_str") == "error":
            raise RuntimeError(json.dumps(status))
        outs = hist[pid].get("outputs", {{}}).get("322", {{}})
        # SaveGLB outputs under '3d' or 'gltf' or 'models' depending on ComfyUI version
        for k in ("3d", "gltf", "models", "files", "images"):
            if outs.get(k):
                print(json.dumps(outs[k][0]))
                break
        else:
            print(json.dumps(outs))
        break
    time.sleep(2.0)
else:
    raise TimeoutError("TRELLIS.2 prompt timed out: " + pid)
"""
        t0 = time.time()
        out = run_remote_python(remote_code, timeout=960).strip().splitlines()[-1]
        meta = json.loads(out)
        if "filename" not in meta:
            raise RuntimeError(f"Unexpected SaveGLB output for {aid}: {meta}")
        q = f"filename={meta['filename']}&subfolder={meta.get('subfolder','')}&type={meta.get('type','output')}"
        dl = subprocess.run(
            ["ssh", "-o", "BatchMode=yes", REMOTE_HOST, f"curl -sf '{TRELLIS_URL}/view?{q}'"],
            capture_output=True,
            timeout=180,
        )
        if dl.returncode != 0 or len(dl.stdout) < 1000:
            raise RuntimeError(f"Failed downloading GLB for {aid}: rc={dl.returncode}, bytes={len(dl.stdout)}")
        glb_path.write_bytes(dl.stdout)
        digest = sha256_file(glb_path)
        elapsed = time.time() - t0
        print(f"  [OK] {glb_path.name} ({len(dl.stdout)} bytes, {elapsed:.1f}s, sha256={digest[:12]}...)")
        results.append({
            "asset_id": aid,
            "kind": "mesh_glb",
            "path": str(glb_path),
            "sha256": digest,
            "seed": 42,
            "model": "trellis_2_int8_convrot.safetensors",
            "bytes": len(dl.stdout),
        })
    return results


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--stage", choices=["images", "meshes", "all"], default="all")
    parser.add_argument("--out-root", default=os.environ.get("DEVIL_MASTERS_ROOT", r"M:\DevilApproaches_Masters"))
    parser.add_argument("--preview-dir", default="")
    parser.add_argument("--limit-meshes", type=int, default=6)
    args = parser.parse_args()

    out_root = Path(args.out_root)
    img_dir = out_root / "concepts"
    kf_dir = out_root / "keyframes"
    mesh_dir = out_root / "meshes"
    preview_dir = Path(args.preview_dir) if args.preview_dir else None

    ledger_path = out_root / "generation_ledger.json"
    records: list[dict[str, Any]] = []
    if ledger_path.exists():
        records = json.loads(ledger_path.read_text(encoding="utf-8"))

    if args.stage in ("images", "all"):
        records.extend(generate_images(CONCEPT_JOBS, img_dir, preview_dir))
        records.extend(generate_images(KEYFRAME_JOBS, kf_dir, preview_dir))

    if args.stage in ("meshes", "all"):
        records.extend(generate_meshes(MESH_ASSETS[: args.limit_meshes], img_dir, mesh_dir))

    # Deduplicate by (asset_id, kind) keeping latest
    dedup = {}
    for r in records:
        dedup[(r["asset_id"], r["kind"])] = r
    out_root.mkdir(parents=True, exist_ok=True)
    ledger_path.write_text(json.dumps(list(dedup.values()), indent=2), encoding="utf-8")
    print(f"\nSaved generation ledger to {ledger_path} ({len(dedup)} records).")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
