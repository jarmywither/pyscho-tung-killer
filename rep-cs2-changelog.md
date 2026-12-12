# Changelog

## 2026-11-14 — HUD, menu, recorder, and movement update

### Added / changed
- **Cloude native menu port:** ported the supplied `gut7899/Other/Cloude/Library.lua` interaction and presentation model to the native ImGui/DX9 menu. The port maps the original page/subpage/section model and flag-backed controls (toggles, buttons, sliders, ranges, dropdowns, textboxes, color pickers, keybinds, tooltips), plus notifications, themes/configs and popup lifecycle to project-native rendering and config storage. Existing rep feature pages are mapped into that model. The Cloude theme palette/accent values are from the upstream palette definitions. Roblox-only services, Instances, downloaded assets/fonts and TweenService cannot run in this process, so those are represented by native equivalents rather than executing Lua.
- **Cloude window behavior:** style 9 uses the Cloude window name, allows window dragging and resizing, and keeps resized dimensions in its menu settings.
- **rep.ceo watermark:** style 28 uses a subtle inset Clarity-style outline instead of a filled inset panel; the rep logo is darkened and drawn behind the watermark text/content.
- **360 bind:** placed under Misc → Game (not Misc → Other).
- **Bot clan tags:** the active animated local clantag is applied to bot display fields through the controller rebuild path. This changes only the local presentation, not server-visible tags.
- **Movement recorder yaw:** selected playback yaw is enabled only while its hold key is held; releasing returns toward the original route yaw. A yaw turn-speed setting is available. Silent mode leaves the camera unchanged.
- **Texturebug / Pixelsurf routing:** Texturebug is exposed as an optional Pixelsurf strategy, sharing Pixelsurf’s enable state and bind; the retained Pixelsurf route remains higher priority when it owns the command.
- **WallClimb:** added a separately bindable movement feature with wall-face and standable-ledge probes, bounded native one-tick movement trials, basic/advanced route search, a configurable search allowance, command replay/write ownership, and a keybind-indicator entry. The movement decision is heuristic and still needs in-game validation against real maps and server movement.
- **Build-log fixes:** parenthesized `std::min`/`std::max` and `numeric_limits::max` uses in WallClimb to avoid Windows `min`/`max` macros, and made the spectator-header color ternary return `ImU32` consistently.

### Validation notes / outstanding
- Source-level checks cover the Visual Studio project XML/source registration, Cloude/native menu wiring, configuration and UI integration, Texturebug/Pixelsurf bind routing, recorder hold semantics, the 360 bind’s placement, and the reported MSVC source fixes.
- The supplied MSVC log has not yet been followed by a rebuild result. Cloude visual/input parity and resized-window behavior need in-app confirmation.
- The reported default avatar on the first bot in the top HUD strip remains unresolved/unverified. Existing profile-XUID/avatar-ready handling is present, but its effect on the HUD’s cached portrait has not been confirmed.
- The new WallClimb logic and the existing movement changes have not been confirmed in live CS2 gameplay; prediction and map geometry can affect outcomes.
