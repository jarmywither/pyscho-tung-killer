#pragma once

#include <string_view>

namespace skins_model_path
{
	constexpr bool safe_vmdl_path( const std::string_view path )
	{
		if ( path.empty( ) || path.size( ) > 255 || path.find( "//" ) != std::string_view::npos || path.back( ) == '/' )
			return false;
		constexpr std::string_view roots[] = { "agents/models/", "characters/models/", "weapons/models/", "models/" };
		bool root_ok = false;
		for ( const auto root : roots )
			if ( path.substr( 0, root.size( ) ) == root ) {
				root_ok = true;
				break;
			}
		if ( !root_ok || path.size( ) < 5 || path.substr( path.size( ) - 5 ) != ".vmdl" )
			return false;
		for ( const char c : path ) {
			const bool alpha = ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' );
			if ( !alpha && !( c >= '0' && c <= '9' ) && c != '/' && c != '_' && c != '-' && c != '.' )
				return false;
		}
		std::size_t begin = 0;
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
