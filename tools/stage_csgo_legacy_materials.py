#!/usr/bin/env python3
"""Stage Source 1 VMT/VTF material inputs for a manual Source 2 material port.

Extracts VMT references from the user's own CS:GO Legacy VPKs, decodes common
VTF texture formats to TGA, and writes minimal Source 2 VTEX source templates.
It emits conservative candidate VMATs for a few basic shaders; it does not fully translate VMT behavior or bundle Valve assets.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path, PurePosixPath

from import_csgo_skyboxes import Vpk, decode_vtf, discover_vpks, write_tga

TEXTURE_KEYS = {
    "$basetexture", "$basetexture2", "$bumpmap", "$bumpmap2", "$normalmap", "$detail", "$envmap",
    "$envmapmask", "$envmapmask2", "$phongexponenttexture", "$phongwarptexture", "$lightwarptexture",
    "$blendmodulatetexture", "$selfillummask", "$maskmap", "$metalnessmap", "$roughnessmap",
    "$ambientocclusiontexture",
}


def tokenize_vmt(text: str) -> list[str]:
    tokens: list[str] = []
    i = 0
    while i < len(text):
        c = text[i]
        if c.isspace():
            i += 1
            continue
        if text.startswith("//", i):
            end = text.find("\n", i + 2)
            i = len(text) if end < 0 else end + 1
            continue
        if text.startswith("/*", i):
            end = text.find("*/", i + 2)
            if end < 0:
                raise ValueError("unterminated VMT block comment")
            i = end + 2
            continue
        if c in "{}":
            tokens.append(c)
            i += 1
            continue
        if c == '"':
            i += 1
            value = []
            while i < len(text) and text[i] != '"':
                if text[i] == "\\" and i + 1 < len(text):
                    if text[i + 1] in ('"', "\\"):
                        value.append(text[i + 1])
                    else:
                        value.extend(("\\", text[i + 1]))
                    i += 2
                    continue
                value.append(text[i])
                i += 1
            if i >= len(text):
                raise ValueError("unterminated VMT quoted string")
            tokens.append("".join(value))
            i += 1
            continue
        end = i
        while end < len(text) and not text[end].isspace() and text[end] not in "{}":
            end += 1
        tokens.append(text[i:end])
        i = end
    return tokens


def vmt_properties(text: str) -> tuple[str, dict[str, str | None]]:
    tokens = tokenize_vmt(text)
    shader = tokens[0] if tokens and tokens[0] not in ("{", "}") else ""
    properties: dict[str, str | None] = {}
    for i in range(1, len(tokens) - 1):
        key = tokens[i].lower()
        if not key.startswith("$"):
            continue
        value = tokens[i + 1]
        properties[key] = None if value in ("{", "}") else value
    return shader, properties


def referenced_textures(text: str) -> dict[str, str]:
    _, properties = vmt_properties(text)
    refs: dict[str, str] = {}
    for key, value in properties.items():
        if key in TEXTURE_KEYS and value:
            path = value.replace("\\", "/").strip().lower()
            if path and path not in ("env_cubemap", "_rt_fullframefb"):
                refs[key] = path
    return refs


_SIMPLE_SHADER_MAP = {
    "vertexlitgeneric": ("csgo_complex.vfx", "g_tColor", "g_tNormal"),
    "unlitgeneric": ("csgo_unlitgeneric.vfx", "g_tColor", "g_tNormal"),
    "lightmappedgeneric": ("csgo_environment.vfx", "g_tColor1", "g_tNormal1"),
}
_SIMPLE_PROPERTIES = {"$basetexture", "$bumpmap", "$normalmap", "$surfaceprop", "$model"}
_DEFAULT_NORMAL = "materials/default/default_normal_tga_f93ac262.vtex"


def simple_vmat_template(shader: str, properties: dict[str, str | None], textures: dict[str, str]) -> tuple[str | None, str]:
    shader_info = _SIMPLE_SHADER_MAP.get(shader.lower())
    if shader_info is None:
        return None, "unsupported shader"
    if any(key not in _SIMPLE_PROPERTIES for key in properties):
        return None, "contains shader features not covered by the simple template"
    base = textures.get("$basetexture")
    if not base:
        return None, "base texture is missing or unsupported"
    shader_name, color_param, normal_param = shader_info
    if "$bumpmap" in properties and "$bumpmap" not in textures:
        return None, "normal-map texture is missing or unsupported"
    if "$normalmap" in properties and "$normalmap" not in textures:
        return None, "normal-map texture is missing or unsupported"
    normal = textures.get("$bumpmap") or textures.get("$normalmap") or _DEFAULT_NORMAL
    source = (
        '<!-- kv3 encoding:text:version{e21c7f3c-8a33-41c5-9977-a76d3a32aa0d} '
        'format:generic:version{7412167c-06e9-4698-aff2-e63eb59037e7} -->\n{\n'
        f'  shader = "{shader_name}"\n'
        '  g_vColorTint = [1.0, 1.0, 1.0, 1.0]\n'
        f'  {color_param} = resource:"{base}"\n'
        f'  {normal_param} = resource:"{normal}"\n'
        '}\n'
    )
    return source, "candidate generated; compile and inspect before use"


def safe_material_vpk_path(path: str) -> bool:
    if not path.startswith("materials/"):
        return False
    parts = PurePosixPath(path).parts
    return all(part not in ("", ".", "..") and re.fullmatch(r"[a-z0-9_.-]+", part) for part in parts)


def vtf_entry_path(reference: str) -> str | None:
    name = reference.replace("\\", "/").strip().lower().lstrip("/")
    if name.startswith("materials/"):
        name = name[len("materials/"):]
    path = PurePosixPath(name)
    if any(part in ("", ".", "..") or not re.fullmatch(r"[a-z0-9_.-]+", part) for part in path.parts):
        return None
    if path.suffix == ".vtf":
        name = path.with_suffix("").as_posix()
    elif path.suffix:
        return None
    return "materials/" + name + ".vtf"


def vtex_2d_source(image_ref: str) -> str:
    return f'''<!-- dmx encoding keyvalues2_noids 1 format vtex 1 -->
"CDmeVtex"
{{
  "m_inputTextureArray" "element_array"
  [
    "CDmeInputTexture"
    {{
      "m_name" "string" "InputTexture0"
      "m_fileName" "string" "{image_ref}"
      "m_colorSpace" "string" "srgb"
      "m_typeString" "string" "2D"
      "m_imageProcessorArray" "element_array" [
        "CDmeImageProcessor" {{ "m_algorithm" "string" "None" "m_stringArg" "string" "" "m_vFloat4Arg" "vector4" "0 0 0 0" }}
      ]
    }}
  ]
  "m_outputTypeString" "string" "2D"
  "m_outputFormat" "string" "BC7"
  "m_outputClearColor" "vector4" "0 0 0 0"
  "m_nOutputMinDimension" "int" "0"
  "m_nOutputMaxDimension" "int" "0"
  "m_textureOutputChannelArray" "element_array" [
    "CDmeTextureOutputChannel" {{
      "m_inputTextureArray" "string_array" [ "InputTexture0" ]
      "m_srcChannels" "string" "rgba"
      "m_dstChannels" "string" "rgba"
      "m_mipAlgorithm" "CDmeImageProcessor" {{ "m_algorithm" "string" "Box" "m_stringArg" "string" "" "m_vFloat4Arg" "vector4" "0 0 0 0" }}
      "m_outputColorSpace" "string" "srgb"
    }}
  ]
  "m_vClamp" "vector3" "0 0 0"
  "m_bNoLod" "bool" "0"
}}
'''


def stage_from_vpks(vpk_paths: list[Path], output_root: Path, prefix: str = "materials", limit: int = 0) -> list[dict[str, object]]:
    archives = [Vpk(path) for path in vpk_paths]
    owners = {}
    for vpk in archives:
        for entry_path, entry in vpk.entries.items():
            owners.setdefault(entry_path, (vpk, entry))
    vmt_paths = [path for path in sorted(owners) if path.startswith(prefix.strip("/").lower() + "/") and path.endswith(".vmt")
                 and safe_material_vpk_path(path)]
    if limit > 0:
        vmt_paths = vmt_paths[:limit]

    source_root = output_root / "source1_material_assets"
    decoded_cache: dict[str, tuple[int, int, bytes] | None] = {}
    records: list[dict[str, object]] = []
    for vmt_path in vmt_paths:
        vpk, entry = owners[vmt_path]
        try:
            vmt_text = vpk.read(entry).decode("utf-8", "replace")
            shader, properties = vmt_properties(vmt_text)
            refs = referenced_textures(vmt_text)
        except (OSError, ValueError) as exc:
            print(f"skip VMT {vmt_path} in {vpk.path.name}: {exc}", file=sys.stderr)
            continue

        vmt_out = source_root / PurePosixPath(vmt_path)
        vmt_out.parent.mkdir(parents=True, exist_ok=True)
        vmt_out.write_text(vmt_text, encoding="utf-8")
        texture_records = []
        texture_resources: dict[str, str] = {}
        for key, reference in sorted(refs.items()):
            texture_path = vtf_entry_path(reference)
            if not texture_path or texture_path not in owners:
                texture_records.append({"key": key, "reference": reference, "status": "missing"})
                continue
            if texture_path not in decoded_cache:
                texture_vpk, texture_entry = owners[texture_path]
                try:
                    decoded_cache[texture_path] = decode_vtf(texture_vpk.read(texture_entry))
                except (OSError, ValueError) as exc:
                    print(f"skip VTF {texture_path} in {texture_vpk.path.name}: {exc}", file=sys.stderr)
                    decoded_cache[texture_path] = None
            decoded = decoded_cache[texture_path]
            if decoded is None:
                texture_records.append({"key": key, "reference": reference, "status": "unsupported"})
                continue
            width, height, rgba = decoded
            relative = PurePosixPath(texture_path).with_suffix("")
            tga_rel = Path("source2_material_inputs", *relative.parts).with_suffix(".tga")
            vtex_rel = tga_rel.with_suffix(".vtex")
            tga_path = output_root / tga_rel
            vtex_path = output_root / vtex_rel
            if not tga_path.exists():
                write_tga(tga_path, width, height, rgba)
            if not vtex_path.exists():
                image_ref = tga_rel.as_posix().removeprefix("source2_material_inputs/")
                vtex_path.parent.mkdir(parents=True, exist_ok=True)
                vtex_path.write_text(vtex_2d_source(image_ref), encoding="utf-8")
            resource_path = PurePosixPath(texture_path).with_suffix(".vtex").as_posix()
            texture_resources[key] = resource_path
            texture_records.append({"key": key, "reference": reference, "source_vtf": texture_path,
                                    "tga": tga_rel.as_posix(), "vtex": vtex_rel.as_posix(), "status": "staged"})

        vmat_source, vmat_status = simple_vmat_template(shader, properties, texture_resources)
        vmat_rel = Path("source2_material_inputs", *PurePosixPath(vmt_path).with_suffix(".vmat").parts)
        vmat_file = output_root / vmat_rel
        vmat_output = None
        if vmat_source:
            vmat_file.parent.mkdir(parents=True, exist_ok=True)
            vmat_file.write_text(vmat_source, encoding="utf-8")
            vmat_output = vmat_rel.as_posix()
        records.append({"source_vpk": vpk.path.name, "source_vmt": vmt_path,
                        "staged_vmt": vmt_out.relative_to(output_root).as_posix(), "textures": texture_records,
                        "shader": shader, "vmat_candidate": vmat_output, "vmat_status": vmat_status})
    return records


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="CS:GO Legacy csgo folder or a pak01_dir.vpk")
    parser.add_argument("output", type=Path, help="staging directory for source references and Source 2 texture inputs")
    parser.add_argument("--prefix", default="materials", help="VPK path prefix for VMT files (default: materials)")
    parser.add_argument("--limit", type=int, default=0, help="process only the first N VMT files (test aid)")
    args = parser.parse_args()
    vpks = discover_vpks(args.source)
    if not vpks:
        print("No *_dir.vpk found; pass the CS:GO Legacy csgo folder or a VPK directory file.", file=sys.stderr)
        return 2
    try:
        records = stage_from_vpks(vpks, args.output, args.prefix, args.limit)
    except (OSError, ValueError) as exc:
        print(f"material staging failed: {exc}", file=sys.stderr)
        return 1
    manifest = args.output / "csgo_legacy_material_inventory.json"
    manifest.parent.mkdir(parents=True, exist_ok=True)
    manifest.write_text(json.dumps(records, indent=2), encoding="utf-8")
    print(f"Staged {len(records)} VMT references and referenced texture inputs.")
    print("VTEX/VMAT outputs are conservative source candidates only; compile and validate them with the Source 2 tools before use.")
    print(f"Manifest: {manifest}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
