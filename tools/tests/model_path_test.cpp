#include "../../core/features/skins/model_path.h"

#include <cassert>
#include <iostream>

int main( )
{
	using skins_model_path::safe_vmdl_path;
	assert( safe_vmdl_path( "agents/models/custom/agent.vmdl" ) );
	assert( safe_vmdl_path( "weapons/models/custom/arms.vmdl" ) );
	assert( !safe_vmdl_path( "models/../outside.vmdl" ) );
	assert( !safe_vmdl_path( "materials/weapon.vmdl" ) );
	assert( !safe_vmdl_path( "weapons/models/custom/arms.vmdl_c" ) );
	assert( !safe_vmdl_path( "weapons/models/custom/bad;path.vmdl" ) );
	std::cout << "PASS: sleeve model paths are Source 2 VMDL-only and traversal-safe\n";
}
