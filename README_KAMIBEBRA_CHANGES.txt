Botox Kamibebra Menu — project overlay

This archive contains the current full versions of the project files touched for the Kamibebra menu port and related UI/config/HUD work in this conversation, plus the Rubik/Cloude font data headers used by the menu renderer. Paths are relative to the project root.

Apply by extracting this ZIP over the existing pyscho-tung-killer-main project root, preserving the folder structure. This is an overlay, not a standalone/full project archive and not a generated binary patch. It intentionally excludes unrelated project files and build outputs.

Highlights
- Kamibebra shell/layout and content bounds (centered 850 x 582; 200 px rail; content starts at x+208 with 634 px width).
- Existing local tabs/pages, search, accent picker, scale control, and eject confirmation.
- Menu settings/style, font registration, and related UI/config/HUD changes from this work.
- Screen Images integration and Visuals page registration.

Validation note: source-level checks were performed for the Kamibebra layout bounds and tab/page mapping. No native Windows build or runtime test was performed in the sandbox.

Files included
- botox-cs2.vcxproj
- botox-cs2.vcxproj.filters
- core/config/variables.h
- core/features/hud/hitmarker.cpp
- core/features/hud/hud.cpp
- core/features/hud/spectator_list.cpp
- core/features/hud/spectator_shim.h
- core/features/hud/watermark.cpp
- core/menu/menu.cpp
- core/menu/menu_deps.cpp
- core/menu/menu_deps.h
- core/menu/menu_esp.cpp
- core/menu/menu_internal.h
- core/menu/menu_tab_settings.cpp
- core/menu/menu_tab_visuals.cpp
- core/menu/screen_image_pure.h
- core/renderer/render.cpp
- core/renderer/render.h
- ext/fonts/spectator_fonts.h
- ext/fonts/cloude_bold.h
- ext/fonts/cloude_regular.h
- ext/fonts/rubik_medium.h
- ext/fonts/rubik_regular.h
