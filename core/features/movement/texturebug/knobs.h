#pragma once
// Texturebug knobs (config + menu).
#include "../shared/move_vars.h"

namespace TextureBugVars
{
	inline float SearchMs = 7.9f;     // "search ms", clamp 0.5 .. 50
	inline bool AutoCrouch = true;    // "auto crouch"
	inline bool Diagnostics = false;  // Settings::Debug::TextureBugLog (debug.log lines -> MESSAGE_INFO)
}

// Internal search budget shared by rise/head/texturebug planning; the standalone feature was removed.
namespace AirStuckVars
{
	inline bool Enabled = false;          // "airstuck"
	inline Keybind Key;                   // "airstuck key"
	inline bool Silent = true;            // "silent"
	inline constexpr float SearchMs = 7.9f;  // "search allowance", 0.5 .. 50 ms
}
