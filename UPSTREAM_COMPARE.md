# Botox-CS2 upstream comparison

## Result

GitHub's `main` currently shows **35 commits** and identifies `e36b5c9` (`Update pixelsurf_classic.cpp`) as its latest commit. The repository page associates that commit with `gumballpanties-sudo`.

The local `/home/user/rep-cs2` directory has no Git metadata, so its exact original download commit cannot be proven. Comparing the local files against the public history, the closest match among the available commits is `7dfebf6` (`head surf2`). On that best-fit baseline, GitHub has four later commits that touch **24 unique paths** (25 file-change entries because `pixelsurf_classic.cpp` is touched twice). This is an inference, not a verified original commit ID.

**Date inconsistency:** GitHub labels the newest changes Dec 10, 2026, while the session date is Nov 14, 2026. Those dates are in the future relative to the session clock, so the chronology should be treated cautiously.

## Changes after the best-fit baseline

### `7c40568` — “surf” — 16 files

- **Head surf / edge policy:** added next-command catch/gap look-ahead, more detailed client/server movement-state comparisons, and head-lip scan timing diagnostics; changed when lip scans run and how search-time budget is reported.
- **Bhop / jump bug / prediction:** records hop commands and adds a re-press path for a hop that appears to be lost when the server runs a substitute command. Added server movement-field diff and jump-error synchronization diagnostics. Network queue code recognizes integer, unsigned, float, and double CVar types.
- **Ladder edge jump:** changes the jump timing to focus on the final ladder-exit tick; tests possible movement keys and jump timings rather than waiting for a later landing jump.
- **Pixel surf:** adds detection/measurement of a ledge face ahead of the hull as it crosses the ledge height.
- **HUD scripts:** adjusts weapon-art dimensions, death-notice sizing/spacing/icons, and health/armor bar dimensions and hurt feedback; updates the embedded Scaleform script bundle to match.

Files:
- `core/features/movement/head_surf/head_lips.cpp`
- `core/features/movement/head_surf/head_surf.cpp`
- `core/features/movement/jump/bhop.cpp`
- `core/features/movement/jump/jump_bug.cpp`
- `core/features/movement/ladder/ladder_edge_jump.cpp`
- `core/features/movement/pixelsurf/pixelsurf_classic.cpp`
- `core/features/movement/shared/edge_policy.cpp`
- `core/features/movement/shared/edge_policy.h`
- `core/features/prediction/net_queue.h`
- `core/features/prediction/prediction.cpp`
- `core/features/prediction/prediction.h`
- `core/features/prediction/run_command_trial.cpp`
- `core/features/scaleform/js/art.js`
- `core/features/scaleform/js/deathnotices.js`
- `core/features/scaleform/js/healtharmor.js`
- `core/features/scaleform/sf_scripts.h`

### `945a7bc` — “waaaa” — 5 files

- Adds `jump_stamina_core.h` and derives modern-jump stamina feedback from modern-jump landing data when legacy jump is disabled.
- Removes WallClimb from the movement-detection enum/menu and deletes the related WallClimb success indicator logic.
- Adds resolution-spoof/stretch/aspect state to an Edgebug key diagnostic.

Files:
- `core/config/variables.h`
- `core/features/indicators/indicators.cpp`
- `core/features/indicators/jump_stamina_core.h` (new)
- `core/features/movement/edgebug/edgebug.cpp`
- `core/menu/menu_tab_movement.cpp`

### `8f2e200` — “stuf” — 3 files

- Refines LegSurf ride validation and diagnostics: records solve reasons and wall/leg-line evidence, handles the mid-duck pose comparison more carefully, and tightens when a surf result counts as a confirmed hit.

Files:
- `core/features/movement/leg_surf/leg_surf.cpp`
- `core/features/movement/leg_surf/leg_surf_internal.h`
- `core/features/movement/leg_surf/solver.cpp`

### `e36b5c9` — “Update pixelsurf_classic.cpp” — 1 file

- Adds listen-server diagnostics comparing PixelSurf’s locally predicted command starts with the server-run movement state during and shortly after a ride. This change is diagnostic-focused.

File:
- `core/features/movement/pixelsurf/pixelsurf_classic.cpp`

## Don’t confuse upstream additions with local cleanup removals

The current working tree differs from upstream for many other reasons: it has been edited during the requested cleanup and has no Git baseline. The grenade ESP source was accidentally deleted during review, then restored from the matching baseline before packaging. Other upstream files absent from the cleaned tree include deliberately removed features such as `discord_rpc.cpp`, `slow_walk.cpp`, `fast_ladder.cpp`, `ladder_glide.cpp`, `legit_strafe.cpp`, `null_strafes.cpp`, `dist_calc.cpp`, `points_hud.cpp`, `minesweeper.*`, and `screen_image_pure.h`; `media_audio_bands.h` is also absent with the waveform removal. The font headers under `ext/fonts`, which were missing from the initial workspace, have now been restored from public upstream for the full-source snapshot.

## Source links

- [Repository main page](https://github.com/gumballpanties-sudo/botox-cs2)
- [Best-fit baseline `7dfebf6`](https://github.com/gumballpanties-sudo/botox-cs2/commit/7dfebf65dc2590447ff4497f1597a653e68d9ec7)
- [Commit `7c40568`](https://github.com/gumballpanties-sudo/botox-cs2/commit/7c40568c67effeabe7b33c38f68126dd028b8896)
- [Commit `945a7bc`](https://github.com/gumballpanties-sudo/botox-cs2/commit/945a7bc333ba574a3ff6187fc5ca7a40acba5ee4)
- [Commit `8f2e200`](https://github.com/gumballpanties-sudo/botox-cs2/commit/8f2e200d36517412cbc795788c0f23761e861794)
- [Commit `e36b5c9` (current latest)](https://github.com/gumballpanties-sudo/botox-cs2/commit/e36b5c9ded6045ee84c28200ba351ffa4a526755)

## Merge applied

The four post-baseline commits have now been merged into the cleaned local source without importing unrelated removed features. Twenty-three upstream-touched files were updated; the remaining detection-menu change was already present in the local cleanup. Conflict resolution preserved the local Cloude multiselect and existing removal of WallClimb detection, while combining the local PixelSurf include with the upstream prediction include. The grenade ESP source and its menu/project wiring, which had been removed accidentally during an earlier review, were restored from the matching upstream baseline. They are retained in the final update.

Post-merge checks: both Visual Studio project XML files parse; delimiter sanity passed across edited C++ files; cleanup-target searches still pass; and Node.js syntax checks passed for the three changed Scaleform JavaScript sources. No native C++ build or CS2 runtime test was possible in this workspace.
