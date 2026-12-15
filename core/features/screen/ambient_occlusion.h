#pragma once

namespace n_fx
{
	struct frame_t;
}

namespace n_ambient_occlusion
{
	bool wanted( );
	float proxy_scale( );
	void update( const bool restore_only );
	void preload( );
	bool run( n_fx::frame_t& frame, const float ( *view_proj )[ 4 ] );
	void release( );
}
