#pragma once

namespace vp_sky_gate
{
	constexpr int bit( const int index ) { return 1 << index; }

	constexpr bool active( const int mask, const int index, const bool in_game, const bool unloading )
	{
		return in_game && !unloading && ( mask & bit( index ) ) != 0;
	}

	constexpr bool remove_3d( const int mask, const bool in_game, const bool unloading )
	{
		return active( mask, 0, in_game, unloading );
	}

	constexpr bool remove_2d( const int mask, const bool in_game, const bool unloading )
	{
		return active( mask, 1, in_game, unloading );
	}
}
