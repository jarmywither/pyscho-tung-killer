# Staging CS:GO Legacy model families

`stage_csgo_legacy_models.py` inventories and copies Source 1 `.mdl` files and same-stem `.vvd`, `.vtx` (including `.dx90.vtx`), `.phy`, `.ani`, and `.vvc` companions from the user's own CS:GO Legacy VPKs. It can filter `player`, `weapon`, or `sleeve` families and writes an inventory JSON. Inputs are staged under `source1_model_assets/` so they are not mistaken for CS2-ready resources.

```powershell
py tools\stage_csgo_legacy_models.py "D:\SteamLibrary\steamapps\common\Counter-Strike Global Offensive\csgo" "D:\work\kisak-port" --category sleeve
```

**This does not convert models or materials.** CS2 cannot load the staged Source 1 model files as `.vmdl_c`. A separate conversion workflow must decompile/exchange the model, rebuild the rig and animations for Source 2 ModelDoc, convert referenced materials/textures, and compile through the appropriate tools. Validate skeletons, attachments, hitboxes, viewmodel alignment, and animation behavior in CS2 before enabling any converted model. The staging tool intentionally does not bundle Valve assets or put Source 1 files into a CS2 runtime folder.

The cheat also has a custom Source 2 agent-model path and built-in knife model swapping. A new custom arms/sleeve model field accepts an already-installed Source 2 `.vmdl` path under supported model roots and restores the previous arms model when disabled/unloaded. This is only a runtime attempt: it does not convert the staged Source 1 sleeves, and a candidate needs a compatible first-person arms skeleton/attachments.
