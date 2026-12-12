# Staging CS:GO Legacy material and texture inputs

`stage_csgo_legacy_materials.py` reads VMT files from the user's own CS:GO Legacy VPKs, extracts common texture references (`$basetexture`, `$bumpmap`, `$detail`, `$envmapmask`, and related maps), decodes supported VTF formats, and writes editable TGA inputs with minimal Source 2 `.vtex` source templates. For a deliberately narrow set of simple `VertexLitGeneric`, `UnlitGeneric`, and `LightmappedGeneric` materials, it also emits an experimental `.vmat` candidate. The original VMTs and a JSON inventory are retained separately for reference.

```powershell
py tools\stage_csgo_legacy_materials.py "D:\SteamLibrary\steamapps\common\Counter-Strike Global Offensive\csgo" "D:\work\kisak-port"
```

For a quick test, add `--limit 10`. Source 2 texture inputs are written under `source2_material_inputs/`; treat that folder as the content root when compiling the emitted VTEX sources with the installed Workshop Tools `resourcecompiler`. The manifest records missing or unsupported texture references.

**The `.vmat` output is only a best-effort candidate, not a validated conversion.** It is emitted only when the source VMT uses a supported basic shader and contains no detected advanced `$` properties outside the narrow template whitelist. Phong, envmaps, alpha tests, detail blending, masks, proxies, and many shader-specific render states are intentionally not translated; those materials are recorded without a candidate. Compile the VTEX and VMAT sources with the installed Workshop Tools, inspect compiler output, then verify each result in CS2 before using it. No Valve assets are included in the project.
