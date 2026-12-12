#include "hud.h"
#include "../movement/movement.h"
#include "vp_impacts.h"

<<<<<<< HEAD
=======

>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <utility>
<<<<<<< HEAD
#include <vector>

// Forward declaration for g_damage_numbers (defined elsewhere in the codebase)
struct damage_number_t {
    Vector3D origin;
    int damage;
    C_BaseEntity* victim;
    double time;
};
extern std::vector<damage_number_t> g_damage_numbers;
=======
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492


namespace
{
	std::atomic< unsigned > g_hit_serial{ 0 };

	/* render thread only */
	unsigned g_hit_seen         = 0;
	float s_hitmarker_timer     = 0.0f;
	bool s_show_hitmarker       = false;

<<<<<<< HEAD

	/* game thread only */

=======
	struct damage_number_t {
		Vector3D m_origin{ };
		int m_damage       = 0;
		const void* m_victim = nullptr;
		double m_spawn_time = 0.0;
	};

	/* game thread only */
	std::vector< damage_number_t > g_damage_numbers{ };
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

	float hit_marker_duration( )
	{
		return 0.5f;
	}

}

int n_hud::hitgroup_bone( const int hitgroup )
{
	switch ( hitgroup ) {
	case HITGROUP_HEAD: return BONE_HEAD_0;
	case HITGROUP_NECK: return BONE_NECK_0;
	case HITGROUP_STOMACH: return BONE_SPINE_1;
	case HITGROUP_LEFTARM: return BONE_ARM_UPPER_L;
	case HITGROUP_RIGHTARM: return BONE_ARM_UPPER_R;
	case HITGROUP_LEFTLEG: return BONE_LEG_UPPER_L;
	case HITGROUP_RIGHTLEG: return BONE_LEG_UPPER_R;
	default: return BONE_SPINE_2;
	}
}

void n_hud::hit_on_hurt( C_BaseEntity* victim, const int damage, const int hitgroup )
{
<<<<<<< HEAD
	++g_hit_serial;

	Movement::PlayTrickSound( Movement::trick_sound_hit );

	if ( damage <= 0 )
=======
	if ( GET_VARIABLE( g_variables.m_hit_marker, bool ) )
		++g_hit_serial;

	static bool s_logged = false;
	if ( !std::exchange( s_logged, true ) )
		MESSAGE_INFO( "[f_hud] first own hit: hit sound %d type %d volume %.2f", GET_VARIABLE( g_variables.m_hit_sound, bool ),
		              GET_VARIABLE( g_variables.m_hit_sound_type, int ), GET_VARIABLE( g_variables.m_hit_sound_volume, float ) );
	if ( GET_VARIABLE( g_variables.m_hit_sound, bool ) )
		Movement::PlayTrickSound( Movement::trick_sound_hit );

	if ( !GET_VARIABLE( g_variables.m_damage_numbers, bool ) || damage <= 0 )
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
		return;

	Vector3D origin{ };
	if ( !bone_position( victim, hitgroup_bone( hitgroup ), origin ) ) {
		CGameSceneNode* node = victim->GetSceneNode( );
		if ( !node )
			return;
		origin = node->GetAbsOrigin( );
		origin.z += 50.f;
	}

	const double current_time = now_seconds( );

<<<<<<< HEAD

=======
	if ( GET_VARIABLE( g_variables.m_damage_numbers_stack, bool ) ) {
		for ( auto& entry : g_damage_numbers ) {
			if ( entry.m_victim != victim || current_time - entry.m_spawn_time > 0.35 )
				continue;

			entry.m_damage += damage;
			entry.m_spawn_time = current_time;
			return;
		}
	}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

	if ( g_damage_numbers.size( ) >= 32 )
		g_damage_numbers.erase( g_damage_numbers.begin( ) );

	g_damage_numbers.push_back( { origin, damage, victim, current_time } );
}

<<<<<<< HEAD
=======
void n_hud::hit_paint( frame_t& frame )
{
	if ( g_damage_numbers.empty( ) )
		return;

	if ( !GET_VARIABLE( g_variables.m_damage_numbers, bool ) || !frame.m_game.m_in_game ) {
		g_damage_numbers.clear( );
		return;
	}

	const float duration = GET_VARIABLE( g_variables.m_damage_numbers_duration, float );
	const float rise     = GET_VARIABLE( g_variables.m_damage_numbers_speed, float );
	const auto color     = GET_VARIABLE( g_variables.m_damage_numbers_color, c_color );

	const double current_time = now_seconds( );

	for ( auto it = g_damage_numbers.begin( ); it != g_damage_numbers.end( ); ) {
		const float elapsed = static_cast< float >( current_time - it->m_spawn_time );

		if ( elapsed < 0.f || elapsed >= duration || duration <= 0.f ) {
			it = g_damage_numbers.erase( it );
			continue;
		}

		Vector3D position = it->m_origin;
		position.z += elapsed * rise;

		ImVec2 out{ };
		if ( world_to_screen( position, out ) ) {
			const float fraction = elapsed / duration;
			const float alpha    = fraction < 0.7f ? 1.f : 1.f - ( fraction - 0.7f ) / 0.3f;
			frame.m_texts.push_back( { out, color.get_u32( alpha ), c_color( 0.f, 0.f, 0.f, 1.f ).get_u32( alpha ), std::to_string( it->m_damage ) } );
		}

		++it;
	}
}

>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
void n_hud::hit_level_change( )
{
	g_damage_numbers.clear( );
}

void n_hud::hit_render( )
{
	n_vp_impacts::render( );

	if ( const unsigned serial = g_hit_serial; serial != g_hit_seen ) {
		g_hit_seen        = serial;
		s_show_hitmarker  = true;
		s_hitmarker_timer = hit_marker_duration( );
	}

	if ( !GET_VARIABLE( g_variables.m_hit_marker, bool ) )
		return;
	constexpr float speed = 1.f;
	const float hitmarkerDuration  = hit_marker_duration( );
	const float extensionTime      = 0.1f / speed;
	constexpr float full_length = 10.f;
	const float move_distance      = 5.0f;
	const float angle              = 45.0f;
	constexpr float thickness = 1.f;
	if ( s_show_hitmarker ) {
		ImDrawList* drawList = ImGui::GetForegroundDrawList( );

		float elapsed_time   = hitmarkerDuration - s_hitmarker_timer;
		float current_length = 0.0f;
		float alpha          = 0.0f;
		float offset         = 0.0f;
		if ( elapsed_time < extensionTime ) {
			float progress = extensionTime > 0.f ? elapsed_time / extensionTime : 1.f;
			current_length = progress * full_length;
			alpha          = 1.0f;
		} else {
			current_length      = full_length;
			float fade_progress = ( elapsed_time - extensionTime ) / ( hitmarkerDuration - extensionTime );
			alpha               = 1.0f - fade_progress;
			offset              = fade_progress * move_distance;
		}
		const ImU32 color         = c_color( 255, 255, 255, 255 ).get_u32( alpha );
		float centerX   = g_ctx.m_width / 2.0f;
		float centerY   = g_ctx.m_height / 2.0f;
		float rad_angle = angle * 3.1415926535f / 180.0f;
		float dx        = cos( rad_angle );
		float dy        = sin( rad_angle );

		const ImVec2 line_points[ 4 ][ 2 ] = {
			{ ImVec2( centerX + offset * dx, centerY + offset * dy ), ImVec2( centerX + offset * dx + current_length * dx, centerY + offset * dy + current_length * dy ) },
			{ ImVec2( centerX - offset * dx, centerY - offset * dy ), ImVec2( centerX - offset * dx - current_length * dx, centerY - offset * dy - current_length * dy ) },
			{ ImVec2( centerX + offset * dy, centerY - offset * dx ), ImVec2( centerX + offset * dy + current_length * dy, centerY - offset * dx - current_length * dx ) },
			{ ImVec2( centerX - offset * dy, centerY + offset * dx ), ImVec2( centerX - offset * dy - current_length * dy, centerY + offset * dx + current_length * dx ) },
		};


		for ( const auto& line : line_points )
			drawList->AddLine( line[ 0 ], line[ 1 ], color, thickness );

		s_hitmarker_timer -= ImGui::GetIO( ).DeltaTime;
		if ( s_hitmarker_timer <= 0.0f ) {
			s_show_hitmarker = false;
		}
	}
}
