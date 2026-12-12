#!/usr/bin/env python3
"""Inventory and stage user-owned CS:GO Legacy Source 1 model families from VPKs.

This does not convert Source 1 MDL files into Source 2 models. Staged files
are inputs for a separate, licensed Source 1 decompile / Source 2 ModelDoc workflow.
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path, PurePosixPath

from import_csgo_skyboxes import Vpk, discover_vpks

MODEL_PREFIXES = ("models/player/", "models/weapons/")
MODEL_SUFFIXES = (".mdl", ".vvd", ".vtx", ".phy", ".ani", ".vvc")
SLEEVE_MARKERS = ("arm", "sleeve")


def category_for(path: str) -> str | None:
    normalized = path.replace("\\", "/").lower()
    if not normalized.startswith(MODEL_PREFIXES) or not normalized.endswith(".mdl"):
        return None
    basename = PurePosixPath(normalized).name
    if any(marker in basename for marker in SLEEVE_MARKERS):
        return "sleeve"
    if normalized.startswith("models/player/"):
        return "player"
    if normalized.startswith("models/weapons/"):
        return "weapon"
    return None


def companion_paths(model_path: str, available: set[str]) -> list[str]:
    base = model_path[:-4]
    # VTX variants such as .dx90.vtx and .sw.vtx share the MDL stem.
    related = []
    for candidate in available:
        if candidate == model_path:
            related.append(candidate)
            continue
        if not candidate.startswith(base + "."):
            continue
        suffix = candidate[len(base):]
        if any(suffix.endswith(ext) for ext in MODEL_SUFFIXES if ext != ".mdl"):
            related.append(candidate)
    return sorted(related)


def stage_from_vpks(vpk_paths: list[Path], output_root: Path, category: str = "all") -> list[dict[str, str | int]]:
    archives = [Vpk(path) for path in vpk_paths]
    owners = {}
    for vpk in archives:
        for entry_path, entry in vpk.entries.items():
            owners.setdefault(entry_path, (vpk, entry))
    available = set(owners)
    selected = []
    for model_path in sorted(available):
        model_category = category_for(model_path)
        if not model_category or (category != "all" and category != model_category):
            continue
        selected.append((model_path, model_category, companion_paths(model_path, available)))

    records: list[dict[str, str | int]] = []
    base_out = output_root / "source1_model_assets"
    for model_path, model_category, files in selected:
        staged_files = []
        for source_path in files:
            destination_rel = PurePosixPath(source_path)
            if any(part in ("", ".", "..") for part in destination_rel.parts):
                continue
            destination = base_out.joinpath(*destination_rel.parts)
            if destination.exists():
                staged_files.append(destination_rel.as_posix())
                continue
            vpk, entry = owners[source_path]
            try:
                payload = vpk.read(entry)
            except (OSError, ValueError) as exc:
                print(f"skip model component {source_path} in {vpk.path.name}: {exc}", file=sys.stderr)
                continue
            destination.parent.mkdir(parents=True, exist_ok=True)
            destination.write_bytes(payload)
            staged_files.append(destination_rel.as_posix())
        records.append({"category": model_category, "source_vpk": owners[model_path][0].path.name,
                        "model_path": model_path, "staged_files": staged_files})
    return records


def stage_from_vpk(vpk_path: Path, output_root: Path, category: str = "all") -> list[dict[str, str | int]]:
    """Single-VPK wrapper kept for tests and direct callers."""
    return stage_from_vpks([vpk_path], output_root, category)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="CS:GO Legacy csgo folder or a pak01_dir.vpk")
    parser.add_argument("output", type=Path, help="staging directory; files go under source1_model_assets/")
    parser.add_argument("--category", choices=("all", "player", "weapon", "sleeve"), default="all")
    args = parser.parse_args()
    vpks = discover_vpks(args.source)
    if not vpks:
        print("No *_dir.vpk found; pass the CS:GO Legacy csgo folder or a VPK directory file.", file=sys.stderr)
        return 2
    try:
        records = stage_from_vpks(vpks, args.output, args.category)
    except (OSError, ValueError) as exc:
        print(f"model staging failed: {exc}", file=sys.stderr)
        return 1
    manifest = args.output / "csgo_legacy_model_inventory.json"
    manifest.parent.mkdir(parents=True, exist_ok=True)
    manifest.write_text(json.dumps(records, indent=2), encoding="utf-8")
    print(f"Staged {len(records)} Source 1 model families under {args.output / 'source1_model_assets'}.")
    print("These MDL/VVD/VTX assets are not loadable in CS2. Convert and rebuild them with appropriate Source 1/Source 2 tools.")
    print(f"Manifest: {manifest}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
