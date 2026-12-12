import struct
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import stage_csgo_legacy_materials as materials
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


def make_rgba_vtf(width: int, height: int, color: tuple[int, int, int, int]) -> bytes:
    header = bytearray(64)
    header[:4] = b"VTF\0"
    struct.pack_into("<III", header, 4, 7, 2, 64)
    struct.pack_into("<HH", header, 16, width, height)
    struct.pack_into("<H", header, 24, 1)
    struct.pack_into("<I", header, 52, 0)
    header[56] = 1
    struct.pack_into("<I", header, 57, 0xFFFFFFFF)
    return bytes(header) + bytes(color) * width * height


class LegacyMaterialStagingTests(unittest.TestCase):
    def test_vmt_tokenizer_and_texture_reference_extraction(self):
        vmt = '''"VertexLitGeneric" { // comment
            "$basetexture" "models/test/base"
            "$bumpmap" "models/test/normal"
            "$envmap" "env_cubemap"
            "nested" { "$detail" "models/test/detail" }
        }'''
        self.assertEqual(materials.referenced_textures(vmt), {
            "$basetexture": "models/test/base",
            "$bumpmap": "models/test/normal",
            "$detail": "models/test/detail",
        })
        backslash_path = r'"VertexLitGeneric" { "$basetexture" "models\\test\\base" }'
        self.assertEqual(materials.referenced_textures(backslash_path)["$basetexture"], "models/test/base")

    def test_simple_vmat_template_maps_only_supported_shaders(self):
        base = {"$basetexture": "materials/models/test/base.vtex"}
        cases = {
            "VertexLitGeneric": ("csgo_complex.vfx", "g_tColor"),
            "UnlitGeneric": ("csgo_unlitgeneric.vfx", "g_tColor"),
            "LightmappedGeneric": ("csgo_environment.vfx", "g_tColor1"),
        }
        for shader, (shader_name, color_slot) in cases.items():
            with self.subTest(shader=shader):
                template, status = materials.simple_vmat_template(shader, {"$basetexture": "models/test/base"}, base)
                self.assertIsNotNone(template)
                self.assertIn(f'shader = "{shader_name}"', template)
                self.assertIn(f'{color_slot} = resource:"materials/models/test/base.vtex"', template)
                self.assertIn("candidate generated", status)

    def test_simple_vmat_template_refuses_untranslated_shader_features(self):
        properties = {"$basetexture": "models/test/base", "$phong": "1"}
        template, status = materials.simple_vmat_template("VertexLitGeneric", properties,
                                                         {"$basetexture": "materials/models/test/base.vtex"})
        self.assertIsNone(template)
        self.assertIn("not covered", status)

    def test_unsafe_vpk_material_paths_are_rejected(self):
        self.assertFalse(materials.safe_material_vpk_path("materials/../outside.vmt"))
        self.assertFalse(materials.safe_material_vpk_path('materials/x/bad\".vmt'))
        self.assertTrue(materials.safe_material_vpk_path("materials/props/test.vmt"))

    def test_texture_path_traversal_rejected(self):
        self.assertIsNone(materials.vtf_entry_path("../../escape"))
        self.assertIsNone(materials.vtf_entry_path('models/test/evil\"\\n.vtf'))
        self.assertEqual(materials.vtf_entry_path("materials/models/test/base.vtf"), "materials/models/test/base.vtf")
        self.assertEqual(materials.vtf_entry_path("models/test/base"), "materials/models/test/base.vtf")

    def test_stage_vmt_and_referenced_vtfs_as_2d_vtex_sources(self):
        files = {
            "materials/models/test/body.vmt": b'''"VertexLitGeneric" { "$basetexture" "models/test/base" "$bumpmap" "models/test/normal" "$surfaceprop" "metal" }''',
            "materials/models/test/base.vtf": make_rgba_vtf(2, 1, (20, 40, 60, 255)),
            "materials/models/test/normal.vtf": make_rgba_vtf(1, 1, (128, 128, 255, 255)),
        }
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            archive = root / "pak01_dir.vpk"
            make_vpk(archive, files)
            output = root / "staged"
            records = materials.stage_from_vpks([archive], output)
            self.assertEqual(len(records), 1)
            self.assertEqual(len(records[0]["textures"]), 2)
            self.assertTrue((output / "source1_material_assets/materials/models/test/body.vmt").is_file())
            self.assertEqual(records[0]["vmat_candidate"], "source2_material_inputs/materials/models/test/body.vmat")
            vmat = output / records[0]["vmat_candidate"]
            self.assertIn('shader = "csgo_complex.vfx"', vmat.read_text())
            self.assertIn('g_tColor = resource:"materials/models/test/base.vtex"', vmat.read_text())
            vtex = output / "source2_material_inputs/materials/models/test/base.vtex"
            tga = output / "source2_material_inputs/materials/models/test/base.tga"
            self.assertTrue(vtex.is_file())
            self.assertTrue(tga.is_file())
            source = vtex.read_text()
            self.assertIn('"m_outputTypeString" "string" "2D"', source)
            self.assertIn('"m_fileName" "string" "materials/models/test/base.tga"', source)
            self.assertEqual(struct.unpack_from("<HH", tga.read_bytes(), 12), (2, 1))


if __name__ == "__main__":
    unittest.main()
