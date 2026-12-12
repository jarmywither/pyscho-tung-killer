#pragma once

#include <string_view>

namespace material_path
{
	/* User-defined texture overrides resolve only under the game's Source 2 materials namespace. */
	constexpr bool safe_vmat_name( const std::string_view path )
	{
		constexpr std::string_view prefix = "materials/";
		if ( path.size( ) <= prefix.size( ) || path.substr( 0, prefix.size( ) ) != prefix || path.size( ) > 200 ||
		     path.find( "//" ) != std::string_view::npos || path.back( ) == '/' )
			return false;
		for ( const char c : path ) {
			const bool ascii_alpha = ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' );
			const bool digit       = c >= '0' && c <= '9';
			if ( !ascii_alpha && !digit && c != '/' && c != '_' && c != '-' && c != '.' )
				return false;
		}
		std::size_t begin = prefix.size( );
		while ( begin < path.size( ) ) {
			const std::size_t end = path.find( '/', begin );
			const std::string_view part = path.substr( begin, ( end == std::string_view::npos ? path.size( ) : end ) - begin );
			if ( part.empty( ) || part == "." || part == ".." )
				return false;
			if ( end == std::string_view::npos )
				break;
			begin = end + 1;
		}
		return true;
	}
}
