#include "../../core/features/world/vp_sky_gate.h"

#include <cassert>
#include <iostream>

int main( )
{
	constexpr int mask_3d = vp_sky_gate::bit( 0 );
	constexpr int mask_2d = vp_sky_gate::bit( 1 );

	static_assert( vp_sky_gate::remove_3d( mask_3d, true, false ) );
	static_assert( !vp_sky_gate::remove_2d( mask_3d, true, false ) );
	static_assert( !vp_sky_gate::remove_3d( mask_2d, true, false ) );
	static_assert( vp_sky_gate::remove_2d( mask_2d, true, false ) );
	static_assert( !vp_sky_gate::remove_3d( mask_3d | mask_2d, false, false ) );
	static_assert( !vp_sky_gate::remove_2d( mask_3d | mask_2d, true, true ) );
	static_assert( !vp_sky_gate::remove_3d( 0, true, false ) );
	static_assert( !vp_sky_gate::remove_2d( 0, true, false ) );

	for ( int mask = 0; mask < 4; ++mask ) {
		assert( vp_sky_gate::remove_3d( mask, true, false ) == ( ( mask & mask_3d ) != 0 ) );
		assert( vp_sky_gate::remove_2d( mask, true, false ) == ( ( mask & mask_2d ) != 0 ) );
	}

	std::cout << "PASS: 2D/3D sky removal remains independent and is inert outside active gameplay or during unload\n";
}
