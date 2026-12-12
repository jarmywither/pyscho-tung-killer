#include "../movement_internal.h"
#include "f_move_compat.h"

#include "../../../menu/menu_deps.h"
#include "../../practice/practice.h"
#include "../spin360_math.h"
#include "../edgebug/edgebug_api.h"
#include "../edgebug_delta_math.h"
#include "../../../../valve/structs/c_view_setup.h"
#include "../../../../valve/structs/c_csgo_input.h"

#include <optional>

/* f_move: botox module around the movement ( Movement::Run / RunPost / RunLast / NoteSent per cmd, Paint on the game
   thread into the render stack, trick sound file names synced on the render thread ) + the trace practice still uses */
namespace
{
	std::atomic< bool > s_unload_done{ false };

	struct filter_cache_t {
		std::optional< CTraceFilter > filter{ };
		C_CSPlayerPawn* pawn     = nullptr;
		std::uint64_t mask       = 0;
		unsigned long long built = 0;

		CTraceFilter* get( const std::uint64_t want )
		{
			const unsigned long long now = GetTickCount64( );
			if ( !filter || pawn != Globals::LocalPlayerPawn || mask != want || now - built > 2000 ) {
				filter.emplace( Globals::LocalPlayerPawn, want, 3, static_cast< std::uint16_t >( 15 ) );
				pawn  = Globals::LocalPlayerPawn;
				mask  = want;
				built = now;
			}
			return &*filter;
		}
	};
	filter_cache_t s_filters[ 2 ];

	bool seh_trace( const Vector3D* from, const Vector3D* to, CHullRay* ray, CTraceFilter* filter, CGameTrace* out, bool* hit )
	{
		__try {
			*hit = TraceManager::TraceShape( *from, *to, reinterpret_cast< CRay* >( ray ), filter, out );
			return true;
		} __except ( EXCEPTION_EXECUTE_HANDLER ) {
			return false;
		}
	}

	bool shape( const Vector3D& from, const Vector3D& to, CHullRay& ray, CGameTrace& out, const std::uint64_t mask )
	{
		out = CGameTrace{ };
		if ( !Globals::LocalPlayerPawn ) {
			out.Fraction = 1.f;
			return false;
		}
		CTraceFilter* filter = s_filters[ mask == MASK_PLAYERSOLID_BRUSHONLY ? 0 : 1 ].get( mask );
		bool hit             = false;
		if ( !seh_trace( &from, &to, &ray, filter, &out, &hit ) ) {
			out          = CGameTrace{ };
			out.Fraction = 1.f;
			return false;
		}
		/* the engine returns "hit something", not "worked": false = clear path */
		if ( !hit ) {
			out          = CGameTrace{ };
			out.Fraction = 1.f;
			out.Start    = from;
			out.End      = to;
			return false;
		}
		/* start solid lives at +0xbb ( 0x180a19cc8: hit = fraction < 1 || [trace+0xbb] ), CGameTrace::AllSolid +0xb6 is not it */
		out.AllSolid = reinterpret_cast< const std::uint8_t* >( &out )[ 0xBB ] != 0;
		return true;
	}
}

namespace
{
	n_spin360::controller_t s_spin360;
	C_CSPlayerPawn* s_spin360_pawn = nullptr;
	bool s_spin360_anchored = false;
	float s_spin360_start_yaw = 0.f;
	double s_spin360_last_time = 0.0;

	void spin360_cancel( )
	{
		s_spin360.reset( );
		s_spin360_pawn = nullptr;
		s_spin360_anchored = false;
		s_spin360_start_yaw = 0.f;
		s_spin360_last_time = 0.0;
	}

	C_CSPlayerPawn* s_delta_pawn = nullptr;
	double s_delta_last_time = 0.0;
	bool s_delta_tracking = false;

	void edge_delta_cancel( )
	{
		s_delta_pawn = nullptr;
		s_delta_last_time = 0.0;
		s_delta_tracking = false;
	}

	bool edge_delta_update( Vector3D& camera )
	{
		if ( g_ctx.m_unloading || !GET_VARIABLE( g_variables.m_mv_edge_bug_delta_strafe, bool ) ||
		     !GET_VARIABLE( g_variables.m_mv_edge_bug, bool ) || GET_VARIABLE( g_variables.m_mv_edge_bug_detection_mode, int ) != 0 ||
		     s_spin360_anchored || !Interfaces::pEngineClient || !Interfaces::pEngineClient->IsInGame( ) ||
		     !Globals::LocalPlayerPawn || !Globals::LocalPlayerPawn->IsEntityAlive( ) || !std::isfinite( camera.y ) ) {
			edge_delta_cancel( );
			return false;
		}
		C_CSPlayerPawn* const pawn = Globals::LocalPlayerPawn;
		key_bind_t key = GET_VARIABLE( g_variables.m_mv_edge_bug_key, key_bind_t );
		if ( !n_practice::bind_active( key ) ) {
			edge_delta_cancel( );
			return false;
		}
		float target = 0.f;
		if ( !n_edgebug::follow_yaw( target ) ) {
			edge_delta_cancel( );
			return false;
		}
		const double now = std::chrono::duration< double >( std::chrono::steady_clock::now( ).time_since_epoch( ) ).count( );
		if ( !std::isfinite( now ) ) {
			edge_delta_cancel( );
			return false;
		}
		if ( !s_delta_tracking || pawn != s_delta_pawn ) {
			s_delta_pawn = pawn;
			s_delta_last_time = now;
			s_delta_tracking = true;
			return false;
		}
		if ( now < s_delta_last_time || now - s_delta_last_time > 0.25 ) {
			s_delta_last_time = now;
			return false;
		}
		const double elapsed = now - s_delta_last_time;
		s_delta_last_time = now;
		camera.y = static_cast< float >( n_edgebug_delta::follow( camera.y, target, elapsed, GET_VARIABLE( g_variables.m_mv_edge_bug_delta_speed, float ) ) );
		return true;
	}

	bool spin360_update( Vector3D& live )
	{
		if ( g_ctx.m_unloading || !GET_VARIABLE( g_variables.m_360_bind, bool ) || !Interfaces::pEngineClient ||
		     !Interfaces::pEngineClient->IsInGame( ) || !Interfaces::pCSGOInput || !Globals::LocalPlayerPawn ||
		     !Globals::LocalPlayerPawn->IsEntityAlive( ) || !std::isfinite( live.x ) || !std::isfinite( live.y ) || !std::isfinite( live.z ) ) {
			spin360_cancel( );
			return false;
		}

		C_CSPlayerPawn* const pawn = Globals::LocalPlayerPawn;
		if ( s_spin360_anchored && pawn != s_spin360_pawn ) {
			spin360_cancel( );
			return false;
		}

		key_bind_t bind = GET_VARIABLE( g_variables.m_360_bind_key, key_bind_t );
		bind.m_key_style = 1; // this control is deliberately hold-only
		const bool held = n_practice::bind_active( bind );
		const double now = std::chrono::duration< double >( std::chrono::steady_clock::now( ).time_since_epoch( ) ).count( );
		if ( !std::isfinite( now ) ) {
			spin360_cancel( );
			return false;
		}
		const n_spin360::settings_t settings{
			GET_VARIABLE( g_variables.m_360_bind_speed, float ),
			static_cast< n_spin360::easing_t >( n_spin360::clamp_easing( GET_VARIABLE( g_variables.m_360_bind_easing, int ) ) ),
			GET_VARIABLE( g_variables.m_360_bind_easing_speed, float )
		};

		if ( !s_spin360_anchored ) {
			if ( !held )
				return false;
			s_spin360_start_yaw = static_cast< float >( n_spin360::normalize_yaw( live.y ) );
			s_spin360_last_time = now;
			s_spin360_pawn = pawn;
			s_spin360_anchored = true;
			s_spin360.start( settings );
			live.y = s_spin360_start_yaw;
			return true;
		}

		if ( now < s_spin360_last_time ) {
			spin360_cancel( );
			return false;
		}
		const double elapsed = now - s_spin360_last_time;
		s_spin360_last_time = now;
		if ( !s_spin360.active( ) && !held ) {
			spin360_cancel( );
			return false;
		}
		const n_spin360::step_t step = s_spin360.update( elapsed, held, settings );
		live.y = s_spin360.active( ) ? static_cast< float >( n_spin360::normalize_yaw( static_cast< double >( s_spin360_start_yaw ) + s_spin360.phase_degrees( ) ) )
		                              : s_spin360_start_yaw;
		if ( !step.active && !held )
			spin360_cancel( );
		return true;
	}
}

void Movement::Spin360( CUserCmd* cmd )
{
	if ( !cmd )
		return;
	Vector3D* const view = cmd->GetViewAngles( );
	if ( !view ) {
		spin360_cancel( );
		return;
	}
	Vector3D angles = *view;
	if ( !spin360_update( angles ) )
		return;
	view->y = angles.y;
	if ( Interfaces::pCSGOInput )
		Interfaces::pCSGOInput->SetViewAngles( angles );
}

void Movement::Spin360View( CViewSetup* setup )
{
	if ( !setup || !Interfaces::pCSGOInput )
		return;
	const Vector3D* const current = Interfaces::pCSGOInput->GetViewAngles( );
	if ( !current )
		return;
	Vector3D angles = *current;
	if ( !spin360_update( angles ) )
		return;
	Interfaces::pCSGOInput->SetViewAngles( angles );
	setup->Angles.y = angles.y;
}

void Movement::EdgeBugDelta( CUserCmd* cmd )
{
	if ( !cmd )
		return;
	Vector3D* const view = cmd->GetViewAngles( );
	if ( !view ) {
		edge_delta_cancel( );
		return;
	}
	Vector3D angles = *view;
	if ( !edge_delta_update( angles ) )
		return;
	view->y = angles.y;
	if ( Interfaces::pCSGOInput )
		Interfaces::pCSGOInput->SetViewAngles( angles );
}

void Movement::EdgeBugDeltaView( CViewSetup* setup )
{
	if ( !setup || !Interfaces::pCSGOInput )
		return;
	const Vector3D* const current = Interfaces::pCSGOInput->GetViewAngles( );
	if ( !current )
		return;
	Vector3D angles = *current;
	if ( !edge_delta_update( angles ) )
		return;
	Interfaces::pCSGOInput->SetViewAngles( angles );
	setup->Angles.y = angles.y;
}

void f_move::setup( )
{
	MESSAGE_INFO( "[movement] movement up: AirMove hook %p, trials %s", reinterpret_cast< void* >( AirProbe::oAirMove ),
	              AirProbe::oAirMove ? "with the air probe" : "without the air probe (texturebug wide search off)" );
}

void f_move::shutdown( )
{
	/* the game thread puts cl_tickpacket_desired_queuelength back on its next on_paint ( risebug ) */
	for ( int i = 0; i < 100 && !s_unload_done; i++ )
		Sleep( 10 );
	Movement::StopTrickSounds( );
}

void f_move::on_frame_stage( int ) { }
void f_move::on_override_view( CViewSetup* ) { }

void f_move::on_paint( )
{
	if ( g_ctx.m_unloading ) {
		if ( !s_unload_done ) {
			Variables::Misc::RiseBug = false;
			s_unload_done = true;
		}
		return;
	}

	MoveVars::Sync( );
	Movement::Paint( );
}

void f_move::on_render( ImDrawList* )
{
	if ( g_ctx.m_unloading )
		return;
	Movement::SyncTrickSoundFiles( );
}

void f_move::on_create_move( CUserCmd* cmd )
{
	if ( g_ctx.m_unloading || !cmd )
		return;

	/* recorder live replay: binds read in here come from a playing route, and are noted while recording */
	n_practice::rec_feat_scope_t feat_scope;
	MoveVars::Sync( );
	Movement::Run( cmd );
	Movement::RunPost( cmd );
	Movement::RunLast( cmd );
}

void f_move::on_event( void*, const char* ) { }
void f_move::on_level_init( const char* ) { }
void f_move::on_level_shutdown( ) { }

/* ---- practice compat ---- */

bool f_move::trace_line( const Vector3D& from, const Vector3D& to, CGameTrace& out, const std::uint64_t mask )
{
	CHullRay ray{ };
	return shape( from, to, ray, out, mask );
}

