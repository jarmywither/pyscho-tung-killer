#include "extras.h"
#include "../misc/misc.h"

#include <cstring>
#include <format>

namespace
{
	/* ---- performance ( csgo misc.cpp performance( ) ): only the knobs cs2 still has ---- */
	struct knob_t {
		const char* m_name;
		bool* m_variable;
		int m_value;
		bool m_captured = false;
		std::string m_stored{ };
	};

	std::string convar_text( CConVar* convar )
	{
		CConVar* const ref = Interfaces::pConVar ? Interfaces::pConVar->GetConVar( "viewmodel_fov" ) : nullptr;
		if ( ref && convar->nType == ref->nType )
			return std::format( "{}", convar->value.fl );
		return std::format( "{}", convar->value.i32 );
	}

	void performance( const bool restore )
	{
		const bool enabled = !restore && GET_VARIABLE( g_variables.m_performance, bool );

		/* engine sleeps while unfocused ( recording tabbed out ); csgo's cl_threaded_bone_setup / cl_forcepreload / mat_queue_mode are gone */
		static knob_t knobs[] = { { "engine_no_focus_sleep", &GET_VARIABLE( g_variables.m_performance_no_focus_sleep, bool ), 0 } };

		for ( knob_t& knob : knobs ) {
			CConVar* const convar = Interfaces::pConVar ? Interfaces::pConVar->GetConVar( knob.m_name ) : nullptr;
			if ( !convar )
				continue;
			if ( !enabled || !*knob.m_variable ) {
				if ( knob.m_captured ) {
					n_misc_impl::exec_now( std::format( "{} {}", knob.m_name, knob.m_stored ).c_str( ) );
					knob.m_captured = false;
				}
				continue;
			}
			if ( !knob.m_captured ) {
				knob.m_stored   = convar_text( convar );
				knob.m_captured = true;
				n_extras::log( "performance: %s was %s ( type %u ), setting %d", knob.m_name, knob.m_stored.c_str( ), convar->nType, knob.m_value );
				n_misc_impl::exec_now( std::format( "{} {}", knob.m_name, knob.m_value ).c_str( ) );
			}
		}

		/* stream / recorder hook in Present: high priority can starve its encoder process */
		static bool capture             = false;
		static double capture_next      = 0.0;
		if ( const double now = n_extras::now( ); now >= capture_next ) {
			capture_next   = now + 1.0;
			const bool was = capture;
			capture        = GetModuleHandleA( "DiscordHook64.dll" ) || GetModuleHandleA( "graphics-hook64.dll" ) || GetModuleHandleA( "nvspcap64.dll" );
			if ( capture != was )
				n_extras::log( "PERF: capture hook %s", capture ? "loaded ( high priority held off )" : "gone" );
		}

		const HANDLE process      = GetCurrentProcess( );
		static DWORD stored_class = 0;
		if ( enabled && GET_VARIABLE( g_variables.m_performance_high_priority, bool ) && !capture ) {
			if ( !stored_class && ( stored_class = GetPriorityClass( process ) ) != 0 )
				SetPriorityClass( process, HIGH_PRIORITY_CLASS );
		} else if ( stored_class ) {
			SetPriorityClass( process, stored_class );
			stored_class = 0;
		}

		static bool fast_cores = false;
		if ( const bool want = enabled && GET_VARIABLE( g_variables.m_performance_fast_cores, bool ); want != fast_cores ) {
			PROCESS_POWER_THROTTLING_STATE state{ };
			state.Version     = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
			state.ControlMask = want ? PROCESS_POWER_THROTTLING_EXECUTION_SPEED | PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION : 0;
			if ( !SetProcessInformation( process, ProcessPowerThrottling, &state, sizeof( state ) ) && want ) {
				state.ControlMask = PROCESS_POWER_THROTTLING_EXECUTION_SPEED;
				SetProcessInformation( process, ProcessPowerThrottling, &state, sizeof( state ) );
			}
			fast_cores = want;
		}
	}

	std::atomic< bool > s_restore_done{ false };
}

void n_extras_system::setup( ) { }

void n_extras_system::shutdown( )
{
	/* game thread restores convars on its next on_paint */
	for ( int i = 0; i < 100 && !s_restore_done; i++ )
		Sleep( 10 );
}

void n_extras_system::on_frame_stage( int ) { }
void n_extras_system::on_override_view( CViewSetup* ) { }

void n_extras_system::on_paint( )
{
	if ( g_ctx.m_unloading ) {
		if ( !s_restore_done ) {
			performance( true );
			s_restore_done = true;
		}
		return;
	}
	performance( false );
}

void n_extras_system::on_render( ImDrawList* ) { }

void n_extras_system::on_create_move( CUserCmd* ) { }

void n_extras_system::on_event( void*, const char* ) { }

void n_extras_system::on_level_init( const char* ) { }
void n_extras_system::on_level_shutdown( ) { }
