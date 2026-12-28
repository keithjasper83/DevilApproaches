import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from alfred_batch import check_workflow, make_plan


class AlfredBatchTests(unittest.TestCase):
    def test_plan_holds_assets_and_orders_mesh_dependencies(self):
        jobs = make_plan()
        kinds = {}
        for job in jobs:
            self.assertNotIn(job["asset_id"], {"CHR_C06_DEVIL_GATE_MASTER", "CIN_INTRO_S39_KF"})
            self.assertNotIn(job["id"], kinds)
            if job["kind"] == "mesh":
                self.assertEqual(job["dependencies"], [job["asset_id"] + ":image"])
                self.assertEqual(kinds[job["dependencies"][0]], "image")
            kinds[job["id"]] = job["kind"]
        self.assertEqual(list(kinds.values()).count("image"), 12)
        self.assertEqual(list(kinds.values()).count("mesh"), 8)

    def test_preflight_rejects_unavailable_model(self):
        workflow = {"1": {"class_type": "UNETLoader", "inputs": {"unet_name": "model.safetensors"}}}
        info = {"UNETLoader": {"input": {"required": {"unet_name": [["other.safetensors"]]}}}}
        with self.assertRaisesRegex(RuntimeError, "UNETLoader.unet_name does not offer"):
            check_workflow("test provider", info, workflow)
        info["UNETLoader"]["input"]["required"]["unet_name"] = [["model.safetensors"]]
        check_workflow("test provider", info, workflow)

    def test_preflight_allows_image_that_will_be_uploaded(self):
        workflow = {"1": {"class_type": "LoadImage", "inputs": {"image": "preflight.png"}}}
        info = {"LoadImage": {"input": {"required": {"image": [[]]}}}}
        check_workflow("test provider", info, workflow)
