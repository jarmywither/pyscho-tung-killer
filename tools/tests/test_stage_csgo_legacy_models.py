import struct
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import stage_csgo_legacy_models as models
import import_csgo_skyboxes as skyboxes


def make_vpk(path: Path, files: dict[str, bytes]) -> None:
    tree = bytearray()
    entries = {}
    for full_path, payload in files.items():
        folder, filename = full_path.rsplit("/", 1)
        stem, ext = filename.rsplit(".", 1)
        entries.setdefault(ext, {}).setdefault(folder, []).append((stem, payload))
    data = bytearray()
    for ext in sorted(entries):
        tree += ext.encode() + b"\0"
        for folder in sorted(entries[ext]):
            tree += folder.encode() + b"\0"
            for stem, payload in sorted(entries[ext][folder]):
                tree += stem.encode() + b"\0"
                tree += struct.pack("<IHHIIH", 0, 0, skyboxes.VPK_DIR_ARCHIVE, len(data), len(payload), 0xFFFF)
                data += payload
            tree += b"\0"
        tree += b"\0"
    tree += b"\0"
    path.write_bytes(struct.pack("<III", skyboxes.VPK_SIGNATURE, 1, len(tree)) + tree + data)


class LegacyModelStagingTests(unittest.TestCase):
    def test_categories_and_companion_matching(self):
        self.assertEqual(models.category_for("models/player/ctm_sas.mdl"), "player")
        self.assertEqual(models.category_for("models/weapons/v_rif_ak47.mdl"), "weapon")
        self.assertEqual(models.category_for("models/weapons/v_models/arms/ct_arms.mdl"), "sleeve")
        candidates = {"models/player/ctm_sas.mdl", "models/player/ctm_sas.vvd",
                      "models/player/ctm_sas.dx90.vtx", "models/player/ctm_sas_extra.vvd",
                      "materials/models/player/ctm_sas.vtf"}
        self.assertEqual(models.companion_paths("models/player/ctm_sas.mdl", candidates),
                         ["models/player/ctm_sas.dx90.vtx", "models/player/ctm_sas.mdl", "models/player/ctm_sas.vvd"])

    def test_cross_vpk_model_family_staging_and_category_filter(self):
        mdl_files = {
            "models/player/ctm_sas.mdl": b"player-mdl",
            "models/weapons/v_rif_ak47.mdl": b"weapon-mdl",
            "models/weapons/v_models/arms/ct_arms.mdl": b"sleeve-mdl",
        }
        companion_files = {
            "models/player/ctm_sas.vvd": b"player-vvd",
            "models/player/ctm_sas.dx90.vtx": b"player-vtx",
            "models/weapons/v_rif_ak47.vvd": b"weapon-vvd",
            "models/weapons/v_rif_ak47.dx90.vtx": b"weapon-vtx",
            "models/weapons/v_models/arms/ct_arms.vvd": b"sleeve-vvd",
            "models/weapons/v_models/arms/ct_arms.dx90.vtx": b"sleeve-vtx",
            "materials/models/player/ctm_sas.vtf": b"material-not-included",
        }
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            first = root / "pak01_dir.vpk"
            second = root / "pak02_dir.vpk"
            make_vpk(first, mdl_files)
            make_vpk(second, companion_files)
            out = root / "stage"
            records = models.stage_from_vpks([first, second], out)
            self.assertEqual({record["category"] for record in records}, {"player", "weapon", "sleeve"})
            self.assertTrue((out / "source1_model_assets/models/player/ctm_sas.dx90.vtx").is_file())
            self.assertFalse((out / "source1_model_assets/materials/models/player/ctm_sas.vtf").exists())

            player_only = models.stage_from_vpks([first, second], root / "player-only", "player")
            self.assertEqual([record["category"] for record in player_only], ["player"])


if __name__ == "__main__":
    unittest.main()
