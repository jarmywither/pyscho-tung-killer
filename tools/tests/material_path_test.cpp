#include "../../core/features/materials/material_path.h"

#include <cassert>
#include <iostream>

int main( )
{
	using material_path::safe_vmat_name;
	assert( safe_vmat_name( "materials/botox/custom/wall" ) );
	assert( safe_vmat_name( "materials/de_dust/wall_01.vmat" ) );
	assert( !safe_vmat_name( "../materials/wall" ) );
	assert( !safe_vmat_name( "materials/../outside" ) );
	assert( !safe_vmat_name( "materials/a/../../outside" ) );
	assert( !safe_vmat_name( "materials//wall" ) );
	assert( !safe_vmat_name( "materials/" ) );
	assert( !safe_vmat_name( "materials/a;exec" ) );
	assert( !safe_vmat_name( "materials/a\\b" ) );
	std::cout << "PASS: custom VMAT names stay inside the materials namespace and reject unsafe paths\n";
}
