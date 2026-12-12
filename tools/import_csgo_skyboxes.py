#!/usr/bin/env python3
"""Extract CS:GO Legacy sky faces from VPKs and prepare Source 2 cubemap inputs.

This ships code only: it reads the user's own VPKs and writes editable TGA/VTEX
sources. Compiling the VTEX source requires Valve's Source 2 resourcecompiler.
"""
from __future__ import annotations

import argparse
import json
import re
import struct
import sys
import zlib
from dataclasses import dataclass
from pathlib import Path
from typing import Iterator

VPK_SIGNATURE = 0x55AA1234
VPK_DIR_ARCHIVE = 0x7FFF
FACE_SUFFIXES = ("bk", "ft", "lf", "rt", "up", "dn")
# Source-1 sky face to a conventional Source-2 cubemap cross position (column,row).
CROSS_POS = {"lf": (0, 1), "ft": (1, 1), "rt": (2, 1), "bk": (3, 1), "up": (1, 0), "dn": (1, 2)}


@dataclass(frozen=True)
class Entry:
    path: str
    crc: int
    preload: bytes
    archive: int
    offset: int
    length: int


class Vpk:
    def __init__(self, directory_file: Path):
        self.path = directory_file
        self.base = directory_file.name[:-8] if directory_file.name.lower().endswith("_dir.vpk") else directory_file.stem
        data = directory_file.read_bytes()
        if len(data) < 12 or struct.unpack_from("<I", data)[0] != VPK_SIGNATURE:
            raise ValueError(f"not a VPK directory: {directory_file}")
        self.version, tree_size = struct.unpack_from("<II", data, 4)
        if self.version not in (1, 2):
            raise ValueError(f"unsupported VPK version {self.version}: {directory_file}")
        self.tree_offset = 12 if self.version == 1 else 28
        if self.version == 2:
            if len(data) < 28:
                raise ValueError(f"truncated VPK v2 header: {directory_file}")
            self.file_data_size = struct.unpack_from("<I", data, 12)[0]
        else:
            self.file_data_size = 0
        self.tree_end = self.tree_offset + tree_size
        if self.tree_end > len(data):
            raise ValueError(f"truncated VPK tree: {directory_file}")
        self.data_base = self.tree_end
        self._directory_bytes = data
        self.entries = self._parse_tree(data[self.tree_offset:self.tree_end])

    @staticmethod
    def _cstring(data: bytes, pos: int) -> tuple[str, int]:
        end = data.find(b"\0", pos)
        if end < 0:
            raise ValueError("unterminated VPK tree string")
        return data[pos:end].decode("utf-8", "replace"), end + 1

    @classmethod
    def _parse_tree(cls, tree: bytes) -> dict[str, Entry]:
        entries: dict[str, Entry] = {}
        pos = 0
        while pos < len(tree):
            ext, pos = cls._cstring(tree, pos)
            if not ext:
                break
            while pos < len(tree):
                folder, pos = cls._cstring(tree, pos)
                if not folder:
                    break
                while pos < len(tree):
                    filename, pos = cls._cstring(tree, pos)
                    if not filename:
                        break
                    if pos + 18 > len(tree):
                        raise ValueError("truncated VPK entry")
                    crc, preload_len, archive, offset, length, terminator = struct.unpack_from("<IHHIIH", tree, pos)
                    pos += 18
                    if terminator != 0xFFFF or pos + preload_len > len(tree):
                        raise ValueError("invalid VPK entry")
                    preload = tree[pos:pos + preload_len]
                    pos += preload_len
                    parts = [p for p in (folder, filename + "." + ext) if p and p != " "]
                    name = "/".join(parts).replace("\\", "/").lower()
                    entries[name] = Entry(name, crc, preload, archive, offset, length)
        return entries

    def read(self, entry: Entry) -> bytes:
        if entry.archive == VPK_DIR_ARCHIVE:
            raw = self._directory_bytes
            start = self.data_base + entry.offset
            end = start + entry.length
            if start < 0 or end > len(raw):
                raise ValueError(f"entry outside archive: {entry.path}")
            payload = raw[start:end]
        else:
            archive_path = self.path.with_name(f"{self.base}_{entry.archive:03d}.vpk")
            if entry.offset < 0 or entry.length < 0:
                raise ValueError(f"negative archive range: {entry.path}")
            with archive_path.open("rb") as archive:
                archive.seek(entry.offset)
                payload = archive.read(entry.length)
            if len(payload) != entry.length:
                raise ValueError(f"entry outside archive: {entry.path}")
        data = entry.preload + payload
        if entry.crc and (zlib.crc32(data) & 0xFFFFFFFF) != entry.crc:
            raise ValueError(f"VPK CRC mismatch: {entry.path}")
        return data


def _rgb565(v: int) -> tuple[int, int, int]:
    r, g, b = (v >> 11) & 31, (v >> 5) & 63, v & 31
    return (r * 255 + 15) // 31, (g * 255 + 31) // 63, (b * 255 + 15) // 31


def _color_block(block: bytes, allow_transparency: bool) -> list[tuple[int, int, int, int]]:
    c0, c1, bits = struct.unpack_from("<HHI", block)
    a, b = _rgb565(c0), _rgb565(c1)
    colors = [(*a, 255), (*b, 255)]
    if c0 > c1 or not allow_transparency:
        colors += [tuple((2 * a[i] + b[i]) // 3 for i in range(3)) + (255,),
                   tuple((a[i] + 2 * b[i]) // 3 for i in range(3)) + (255,)]
    else:
        colors += [tuple((a[i] + b[i]) // 2 for i in range(3)) + (255,), (0, 0, 0, 0)]
    return [colors[(bits >> (2 * i)) & 3] for i in range(16)]


def decode_dxt(data: bytes, width: int, height: int, fmt: int) -> bytes:
    block_bytes = 8 if fmt == 13 else 16
    out = bytearray(width * height * 4)
    src = 0
    for by in range((height + 3) // 4):
        for bx in range((width + 3) // 4):
            block = data[src:src + block_bytes]
            if len(block) != block_bytes:
                raise ValueError("truncated DXT image")
            src += block_bytes
            if fmt == 13:
                colors = _color_block(block, True)
            else:
                alpha = [255] * 16
                if fmt == 14:
                    bits = int.from_bytes(block[:8], "little")
                    alpha = [((bits >> (4 * i)) & 0xF) * 17 for i in range(16)]
                    color_data = block[8:]
                elif fmt == 15:
                    a0, a1 = block[0], block[1]
                    table = [a0, a1]
                    if a0 > a1:
                        table += [((7 - i) * a0 + i * a1) // 7 for i in range(1, 7)]
                    else:
                        table += [((5 - i) * a0 + i * a1) // 5 for i in range(1, 5)] + [0, 255]
                    bits = int.from_bytes(block[2:8], "little")
                    alpha = [table[(bits >> (3 * i)) & 7] for i in range(16)]
                    color_data = block[8:]
                else:
                    raise ValueError(f"unsupported VTF image format {fmt}")
                colors = _color_block(color_data, False)
                colors = [(*color[:3], alpha[i]) for i, color in enumerate(colors)]
            for py in range(4):
                y = by * 4 + py
                if y >= height:
                    continue
                for px in range(4):
                    x = bx * 4 + px
                    if x >= width:
                        continue
                    i = py * 4 + px
                    dst = (y * width + x) * 4
                    out[dst:dst + 4] = bytes(colors[i])
    return bytes(out)


def decode_vtf(data: bytes) -> tuple[int, int, bytes]:
    if len(data) < 64 or data[:4] != b"VTF\0":
        raise ValueError("invalid/truncated VTF")
    major, minor, header_size = struct.unpack_from("<III", data, 4)
    if major != 7 or minor > 5 or header_size > len(data):
        raise ValueError(f"unsupported VTF version {major}.{minor}")
    width, height = struct.unpack_from("<HH", data, 16)
    frames = struct.unpack_from("<H", data, 24)[0]
    high_fmt = struct.unpack_from("<I", data, 52)[0]
    mip_count = data[56]
    low_fmt = struct.unpack_from("<I", data, 57)[0]
    low_w, low_h = data[61], data[62]
    depth = struct.unpack_from("<H", data, 63)[0] if header_size >= 65 else 1
    if not width or not height or not frames:
        raise ValueError("invalid VTF dimensions/frames")

    # VTF 7.3+ stores resource entries; the IMAGE resource identifies the pixel block.
    image_offset = None
    if minor >= 3 and header_size >= 80:
        resources = struct.unpack_from("<I", data, 68)[0]
        rpos = 80
        for _ in range(resources):
            if rpos + 8 > header_size:
                break
            tag = data[rpos:rpos + 3]
            off = struct.unpack_from("<I", data, rpos + 4)[0]
            if tag == b"\x30\0\0":
                image_offset = off
                break
            rpos += 8
    if image_offset is None:
        image_offset = header_size
        if low_fmt != 0xFFFFFFFF and low_w and low_h:
            image_offset += _image_size(low_fmt, low_w, low_h, 1)
    if image_offset < header_size or image_offset >= len(data):
        raise ValueError("VTF image offset is invalid")

    # VTF stores lower-resolution mip levels before the largest mip.
    offset = image_offset
    for level in range(mip_count - 1, 0, -1):
        mw, mh = max(1, width >> level), max(1, height >> level)
        offset += _image_size(high_fmt, mw, mh, 1)
    size = _image_size(high_fmt, width, height, 1)
    image = data[offset:offset + size]
    if len(image) != size:
        raise ValueError("truncated VTF pixels")
    if high_fmt in (13, 14, 15):
        rgba = decode_dxt(image, width, height, high_fmt)
    elif high_fmt in (0, 12):
        rgba = bytes(image)
        if high_fmt == 12:
            rgba = b"".join(rgba[i:i + 4][2::-1] + rgba[i + 4 - 1:i + 4] for i in range(0, len(rgba), 4))
    elif high_fmt in (2, 3):
        rgb = bytes(image)
        rgba = bytearray(width * height * 4)
        for i in range(width * height):
            pixel = rgb[i * 3:i * 3 + 3]
            if high_fmt == 3:
                pixel = pixel[::-1]
            rgba[i * 4:i * 4 + 4] = pixel + b"\xff"
        rgba = bytes(rgba)
    else:
        raise ValueError(f"unsupported VTF image format {high_fmt}")
    return width, height, rgba


def _image_size(fmt: int, width: int, height: int, depth: int) -> int:
    if fmt == 13:
        return ((width + 3) // 4) * ((height + 3) // 4) * 8 * depth
    if fmt in (14, 15):
        return ((width + 3) // 4) * ((height + 3) // 4) * 16 * depth
    bpp = {0: 32, 1: 32, 2: 24, 3: 24, 4: 16, 5: 8, 6: 16, 8: 8, 12: 32}.get(fmt)
    if bpp is None:
        raise ValueError(f"unsupported VTF image format {fmt}")
    return width * height * depth * (bpp // 8)


def make_cubemap_cross(decoded: dict[str, tuple[int, int, bytes]]) -> tuple[int, int, bytes]:
    if any(face not in decoded for face in FACE_SUFFIXES):
        raise ValueError("cubemap needs all six faces")
    dimensions = {(decoded[face][0], decoded[face][1]) for face in FACE_SUFFIXES}
    if len(dimensions) != 1:
        raise ValueError("cubemap faces must have identical dimensions")
    size, height = next(iter(dimensions))
    if size != height or size < 1:
        raise ValueError("cubemap faces must be square")
    cross_w, cross_h = size * 4, size * 3
    cross = bytearray(cross_w * cross_h * 4)
    for face, (col, row) in CROSS_POS.items():
        _, _, rgba = decoded[face]
        if len(rgba) != size * size * 4:
            raise ValueError(f"invalid decoded pixel count for {face}")
        for y in range(size):
            src = y * size * 4
            dst = ((row * size + y) * cross_w + col * size) * 4
            cross[dst:dst + size * 4] = rgba[src:src + size * 4]
    return cross_w, cross_h, bytes(cross)


def write_tga(path: Path, width: int, height: int, rgba: bytes) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    # TGA stores BGRA. Top-left origin avoids a vertical image flip in the compiler.
    header = struct.pack("<BBBHHBHHHHBB", 0, 0, 2, 0, 0, 0, 0, 0, width, height, 32, 0x28)
    bgra = bytearray(len(rgba))
    for i in range(0, len(rgba), 4):
        bgra[i:i + 4] = bytes((rgba[i + 2], rgba[i + 1], rgba[i], rgba[i + 3]))
    path.write_bytes(header + bgra)


def vtex_source(name: str, image_rel: str, resolution: int) -> str:
    # Source 2 VTEX accepts a 4x3 cubemap cross for CUBE output.
    return f'''<!-- dmx encoding keyvalues2_noids 1 format vtex 1 -->
"CDmeVtex"
{{
  "m_inputTextureArray" "element_array"
  [
    "CDmeInputTexture"
    {{
      "m_name" "string" "InputTexture0"
      "m_fileName" "string" "{image_rel}"
      "m_colorSpace" "string" "srgb"
      "m_typeString" "string" "CUBE"
      "m_imageProcessorArray" "element_array" [
        "CDmeImageProcessor" {{ "m_algorithm" "string" "None" "m_stringArg" "string" "" "m_vFloat4Arg" "vector4" "0 0 0 0" }}
      ]
    }}
  ]
  "m_outputTypeString" "string" "CUBE"
  "m_outputFormat" "string" "BC7"
  "m_outputClearColor" "vector4" "0 0 0 0"
  "m_nOutputMinDimension" "int" "{resolution}"
  "m_nOutputMaxDimension" "int" "{resolution}"
  "m_textureOutputChannelArray" "element_array" [
    "CDmeTextureOutputChannel" {{
      "m_inputTextureArray" "string_array" [ "InputTexture0" ]
      "m_srcChannels" "string" "rgba"
      "m_dstChannels" "string" "rgba"
      "m_mipAlgorithm" "CDmeImageProcessor" {{ "m_algorithm" "string" "Box" "m_stringArg" "string" "" "m_vFloat4Arg" "vector4" "0 0 0 0" }}
      "m_outputColorSpace" "string" "srgb"
    }}
  ]
  "m_vClamp" "vector3" "1 1 1"
  "m_bNoLod" "bool" "0"
}}
'''


def _face_name(path: str) -> tuple[str, str] | None:
    stem = Path(path).stem.lower()
    for suffix in FACE_SUFFIXES:
        for sep in ("", "_"):
            ending = sep + suffix
            if stem.endswith(ending) and len(stem) > len(ending):
                return stem[:-len(ending)], suffix
    return None


def discover_vpks(root: Path) -> list[Path]:
    if root.is_file() and root.name.lower().endswith("_dir.vpk"):
        return [root]
    return sorted(root.rglob("*_dir.vpk")) if root.is_dir() else []


def import_from_vpk(vpk_path: Path, output: Path, limit: int = 0) -> list[dict[str, str]]:
    vpk = Vpk(vpk_path)
    groups: dict[str, dict[str, Entry]] = {}
    for path, entry in vpk.entries.items():
        if not path.startswith("materials/skybox/") or not path.endswith(".vtf"):
            continue
        found = _face_name(path)
        if found:
            sky, face = found
            groups.setdefault(sky, {})[face] = entry
    complete = [(name, faces) for name, faces in sorted(groups.items()) if all(face in faces for face in FACE_SUFFIXES)]
    if limit:
        complete = complete[:limit]
    imported: list[dict[str, str]] = []
    for source_name, faces in complete:
        out_name = "csgo_legacy_" + re.sub(r"[^a-z0-9_]+", "_", source_name).strip("_")
        decoded: dict[str, tuple[int, int, bytes]] = {}
        try:
            for face in FACE_SUFFIXES:
                decoded[face] = decode_vtf(vpk.read(faces[face]))
            cross_w, cross_h, cross = make_cubemap_cross(decoded)
        except (OSError, ValueError) as exc:
            print(f"skip sky {source_name} in {vpk_path.name}: {exc}", file=sys.stderr)
            continue
        size = decoded[FACE_SUFFIXES[0]][0]
        if size < 4 or size > 8192:
            continue
        asset_dir = output / "materials" / "skybox"
        image_path = asset_dir / f"{out_name}_cross.tga"
        write_tga(image_path, cross_w, cross_h, cross)
        vtex_path = asset_dir / f"{out_name}.vtex"
        rel = f"materials/skybox/{out_name}_cross.tga"
        vtex_path.write_text(vtex_source(out_name, rel, size), encoding="utf-8")
        imported.append({"source": source_name, "name": out_name, "vtex": str(vtex_path)})
    return imported


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="CS:GO Legacy csgo folder or a pak01_dir.vpk")
    parser.add_argument("output", type=Path, help="Source 2 content/game root to write under materials/skybox")
    parser.add_argument("--limit", type=int, default=0, help="only import the first N complete skies (test aid)")
    args = parser.parse_args()
    vpks = discover_vpks(args.source)
    if not vpks:
        print("No *_dir.vpk found; pass the CS:GO Legacy csgo folder or a VPK directory file.", file=sys.stderr)
        return 2
    results: list[dict[str, str]] = []
    for path in vpks:
        try:
            results.extend(import_from_vpk(path, args.output, args.limit))
        except (OSError, ValueError) as exc:
            print(f"skip {path}: {exc}", file=sys.stderr)
    manifest = args.output / "csgo_legacy_skyboxes.json"
    manifest.parent.mkdir(parents=True, exist_ok=True)
    manifest.write_text(json.dumps(results, indent=2), encoding="utf-8")
    print(f"Prepared {len(results)} cubemaps. VTEX sources and TGA inputs are in {args.output / 'materials' / 'skybox'}.")
    print("Compile each .vtex with Valve's Source 2 resourcecompiler, then place resulting .vtex_c resources in CS2's mounted materials/skybox path.")
    print(f"Manifest: {manifest}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
