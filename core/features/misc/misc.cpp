#include "../../menu/menu_deps.h"
#include "../features.h"
#include "misc.h"

#include <algorithm>
#include <cstring>
#include <iterator>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace
{
	/* (this, slot, command, unrestricted, delay, unknown) engine2 0x1800738d0 = CEngineClient vtable[51], 1.42.0.1 */
	using exec_fn = void( __fastcall* )( void*, int, const char*, bool, double, std::uint64_t );
	exec_fn s_exec = nullptr;

	std::mutex s_queue_mutex;
	std::vector< std::string > s_queue;

	std::atomic< bool > s_restore_done{ false };

	std::unordered_map< CConVar*, uint32_t > s_unlocked;

	using n_misc_impl::field;

	/* botox unlocked cheat | devonly | hidden; cheat stays locked here ( scope ). flags restored on eject */
	void unlock_convars( )
	{
		constexpr uint32_t k_mask = FCVAR_DEVELOPMENTONLY | FCVAR_HIDDEN;
		for ( const auto& [ hash, address ] : IEngineCvar::ConvarMap ) {
			auto* const convar = reinterpret_cast< CConVar* >( address );
			if ( !convar || !( convar->nFlags & k_mask ) )
				continue;
			s_unlocked.emplace( convar, convar->nFlags );
			convar->nFlags &= ~k_mask;
		}
		MESSAGE_INFO( "misc: unlocked %zu hidden convars", s_unlocked.size( ) );
	}

	void flush_queue( )
	{
		std::vector< std::string > queue;
		{
			std::scoped_lock lock( s_queue_mutex );
			queue.swap( s_queue );
		}
		for ( const auto& command : queue )
			n_misc_impl::exec_now( command.c_str( ) );
	}
}

CCSPlayerController* n_misc_impl::controller( const int index )
{
	if ( index < 1 || index > 64 || !EntitySystem::pEntitySystem )
		return nullptr;

	C_BaseEntity* const entity = EntitySystem::GetEntityByIndex( index );
	if ( !entity )
		return nullptr;

	const CSchemaClassBinding* const binding = entity->GetSchemaClassBinding( );
	return binding && binding->szName && !std::strcmp( binding->szName, "CCSPlayerController" ) ? reinterpret_cast< CCSPlayerController* >( entity ) : nullptr;
}

void n_misc_impl::exec_now( const char* command )
{
	if ( s_exec && Interfaces::pEngineClient && command && *command )
		s_exec( Interfaces::pEngineClient, 0, command, true, 0.0, 0 );
}

/* any thread ( menu = render thread ): queued, game thread runs it next frame */
void n_engine::engine_client_t::client_cmd_unrestricted( const char* command )
{
	if ( !command || !*command )
		return;
	std::scoped_lock lock( s_queue_mutex );
	s_queue.emplace_back( command );
}

void f_misc::setup( )
{
	if ( Interfaces::pEngineClient ) {
		void** const vtable  = *reinterpret_cast< void*** >( Interfaces::pEngineClient );
		const void* in_game  = Utils::Memory::SignatureScan( "engine2.dll", "48 8B 05 ? ? ? ? 48 85 C0 74 ? 80 B8 ? ? ? ? ? 75 ? 83 B8 ? ? ? ? ? 7C" );
		/* slot 39 = IsInGame on 1.42.0.1: a moved vtable must never call a random slot 51 */
		if ( in_game && vtable[ 39 ] == in_game )
			s_exec = reinterpret_cast< exec_fn >( vtable[ 51 ] );
		else
			MESSAGE_ERROR( "misc: engine client vtable moved ( [39] %p, IsInGame %p ), console commands off", vtable[ 39 ], in_game );
	}

	unlock_convars( );
}

void f_misc::shutdown( )
{
	/* game thread restores names + releases steam requests on its next on_paint */
	for ( int i = 0; i < 100 && !s_restore_done; i++ )
		Sleep( 10 );
	if ( !s_restore_done )
		n_misc_impl::server_browser_release( );

	for ( const auto& [ convar, flags ] : s_unlocked )
		convar->nFlags = flags;
	s_unlocked.clear( );

	n_misc_impl::names_shutdown( );
}

void f_misc::on_frame_stage( int ) { }
void f_misc::on_override_view( CViewSetup* ) { }

void f_misc::on_paint( )
{
	if ( g_ctx.m_unloading ) {
		if ( !s_restore_done ) {
			n_misc_impl::names_restore( );
			n_misc_impl::server_browser_release( );
			s_restore_done = true;
		}
		return;
	}

	static bool was_in_game = false;
	const bool in_game      = Interfaces::pEngineClient && Interfaces::pEngineClient->IsInGame( );
	if ( in_game != was_in_game ) {
		was_in_game = in_game;
		if ( in_game )
			n_misc::exec_cvars( );
	}

	flush_queue( );

	n_misc_impl::names_frame( );
	n_misc_impl::server_browser_frame( );
}

void f_misc::on_render( ImDrawList* ) { }

void f_misc::on_create_move( CUserCmd* )
{
}

void f_misc::on_event( void*, const char* ) { }

void f_misc::on_level_init( const char* ) { }

// Botox's former misc level-shutdown cleanup is now handled by the split
// f_world and f_materials modules, each of which runs its own shutdown hook.
void f_misc::on_level_shutdown( ) { }
