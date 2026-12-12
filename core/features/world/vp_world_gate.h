#pragma once

namespace vp_world_gate
{
	/* Visual overrides are transient match effects. Keep menu/loading scenes native and never touch engine state while unloading. */
	constexpr bool active( const bool requested, const bool in_game, const bool unloading )
	{
		return requested && in_game && !unloading;
	}
}
