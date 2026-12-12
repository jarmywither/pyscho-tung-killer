#include "../../core/features/world/vp_world_gate.h"

#include <cassert>
#include <iostream>

int main( )
{
	using vp_world_gate::active;
	assert( active( true, true, false ) );
	assert( !active( false, true, false ) );
	assert( !active( true, false, false ) );
	assert( !active( true, true, true ) );
	assert( !active( false, false, true ) );
	std::cout << "PASS: lighting, exposure, fog, and material effects can be gated to live gameplay\n";
}
