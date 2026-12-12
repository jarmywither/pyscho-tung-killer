# Importing a CS:GO Legacy skybox into the CS2 skybox picker

The importer is source-only and does not bundle Valve assets. It reads sky faces from the user's own CS:GO Legacy VPK files, decodes common VTF formats, and emits a Source 2 cubemap cross plus `.vtex` source. A Source 2 `resourcecompiler` is still required to create the `.vtex_c` that CS2 loads.

```powershell
py tools\import_csgo_skyboxes.py "D:\SteamLibrary\steamapps\common\Counter-Strike Global Offensive\csgo" "D:\SteamLibrary\steamapps\common\Counter-Strike Global Offensive\csgo"
```

For another Source 2 content/addon root, use that directory as the second argument. The command writes generated files under `materials\skybox\` and a JSON manifest. Compile each generated `.vtex` using Valve's Source 2 `resourcecompiler` with the appropriate game/content paths for the installed Workshop Tools. Copy the compiled `csgo_legacy_*.vtex_c` files into CS2's mounted `csgo\materials\skybox\` resource path, restart CS2 if the resource was already loaded, open **Visuals → World → Skybox changer → settings**, choose **CSGO Legacy (converted)**, and select a listed sky.

The picker scans the active CS2 game directory for compiled `.vtex_c` resources; the importer intentionally does not copy game files or ship converted assets. The decoder currently handles DXT1/DXT3/DXT5 plus common 24/32-bit RGB(A); unsupported VTF pixel formats are skipped per sky rather than aborting the rest of that VPK. Synthetic VPK/VTF tests exercise the parser and conversion path, but are not a substitute for testing against an actual game VPK. The six-face cross placement is unit-tested; face orientation and compiled texture appearance still need an in-game check.
