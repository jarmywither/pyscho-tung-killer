#pragma once

namespace n_fx
{
	struct frame_t;
}

namespace n_scene_depth
{
	struct view_t;
}

namespace n_motion_blur
{
	void set_view_proj( const float ( *view_proj )[ 4 ] );
	bool wants_depth( );
	bool wanted( );
	float last_weight( );
	void preload( );
	void on_override_view( const float origin[ 3 ], const float angles[ 3 ], const float fov );
	bool run( n_fx::frame_t& frame );
	void release( );
}
