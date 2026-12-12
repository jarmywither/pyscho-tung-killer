#include "menu_internal.h"
<<<<<<< HEAD
#include "gui/widgets.h"
=======
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
#include "names_pure.h"
#include "particle_shapes.h"

#include <shellapi.h>
#include <commdlg.h>
#include <winhttp.h>

#include <atomic>
#include <cctype>
#include <fstream>

void menu_vp_removals_third_person( );
#include <mutex>
#include <unordered_map>

#pragma comment( lib, "comdlg32.lib" )
#pragma comment( lib, "winhttp.lib" )

namespace
{
	/* one pick at a time: box that asked + its variable, result lands in image_pick_apply */
	std::mutex s_pick_mutex;
	ImGuiID s_pick_id          = 0;
	std::string* s_pick_target = nullptr;
	std::string s_pick_result, s_pick_status;
	bool s_pick_done = false;

	std::atomic< DWORD > s_pick_thread{ 0 };
	std::atomic< HINTERNET > s_pick_session{ nullptr };

	void pick_finish( const std::string& status, const std::string& result )
	{
		std::lock_guard< std::mutex > lock( s_pick_mutex );
		s_pick_status = status;
		s_pick_result = result;
		s_pick_done   = true;
	}

	/* discord fetches the image itself, so a local file needs a public url. freeimage.host public key (their api page).
	   not catbox: discord proxy gets 502 from files.catbox.moe = "?" image */
	std::string image_upload( const std::string& path )
	{
		std::ifstream file( path, std::ios::binary );
		const std::string data( ( std::istreambuf_iterator< char >( file ) ), std::istreambuf_iterator< char >( ) );
		if ( data.empty( ) || data.size( ) > 20u * 1024u * 1024u )
			return { };

		/* only the extension leaves the pc, not the file name */
		std::string extension = path.substr( path.find_last_of( "\\/" ) + 1 );
		const auto dot        = extension.find_last_of( '.' );
		extension             = dot == std::string::npos ? "" : extension.substr( dot );
		std::erase_if( extension, []( const char c ) { return !isalnum( static_cast< unsigned char >( c ) ) && c != '.'; } );

		const std::string boundary = std::format( "----botox{:08x}{:08x}", GetTickCount( ), GetCurrentThreadId( ) );
		std::string body = "--" + boundary + "\r\nContent-Disposition: form-data; name=\"key\"\r\n\r\n6d207e02198a847aa98d0a2a901485a5\r\n--" + boundary +
		                   "\r\nContent-Disposition: form-data; name=\"format\"\r\n\r\ntxt\r\n--" + boundary +
		                   "\r\nContent-Disposition: form-data; name=\"source\"; filename=\"image" + extension +
		                   "\"\r\nContent-Type: application/octet-stream\r\n\r\n";
		body += data;
		body += "\r\n--" + boundary + "--\r\n";

		HINTERNET session = WinHttpOpen( L"botox", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0 );
		if ( !session )
			return { };

		s_pick_session = session;
		WinHttpSetTimeouts( session, 5000, 5000, 30000, 30000 );

		std::string out;
		HINTERNET connection = WinHttpConnect( session, L"freeimage.host", INTERNET_DEFAULT_HTTPS_PORT, 0 );
		HINTERNET request    = connection ? WinHttpOpenRequest( connection, L"POST", L"/api/1/upload", nullptr, WINHTTP_NO_REFERER,
		                                                        WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE )
		                                  : nullptr;

		const std::wstring header = L"Content-Type: multipart/form-data; boundary=" + std::wstring( boundary.begin( ), boundary.end( ) );

		if ( request &&
		     WinHttpSendRequest( request, header.c_str( ), static_cast< DWORD >( -1 ), body.data( ), static_cast< DWORD >( body.size( ) ),
		                         static_cast< DWORD >( body.size( ) ), 0 ) &&
		     WinHttpReceiveResponse( request, nullptr ) ) {
			char buffer[ 1024 ]{ };
			DWORD read = 0;
			while ( out.size( ) < 4096 && WinHttpReadData( request, buffer, sizeof( buffer ), &read ) && read )
				out.append( buffer, read );
		}

		if ( request )
			WinHttpCloseHandle( request );
		if ( connection )
			WinHttpCloseHandle( connection );

		HINTERNET mine = session;
		if ( s_pick_session.compare_exchange_strong( mine, nullptr ) )
			WinHttpCloseHandle( session );

		while ( !out.empty( ) && isspace( static_cast< unsigned char >( out.back( ) ) ) )
			out.pop_back( );

		return out.starts_with( "https://" ) && out.size( ) < 256 ? out : std::string{ };
	}

	unsigned long __stdcall pick_thread( void* upload )
	{
		const HRESULT com = CoInitializeEx( nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE );

		char path[ MAX_PATH ]{ };
		OPENFILENAMEA dialog{ };
		dialog.lStructSize = sizeof( dialog );
		dialog.lpstrFilter = "images\0*.png;*.jpg;*.jpeg;*.gif;*.bmp\0all files\0*.*\0";
		dialog.lpstrFile   = path;
		dialog.nMaxFile    = MAX_PATH;
		dialog.lpstrTitle  = upload ? "pick image (uploads to freeimage.host)" : "pick image";
		dialog.Flags       = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;

		s_pick_thread = GetCurrentThreadId( );
		const bool picked = GetOpenFileNameA( &dialog ) && !g_ctx.m_unloading;
		s_pick_thread = 0;

		if ( !picked )
			pick_finish( "", "" );
		else if ( !upload )
			pick_finish( "", path );
		else {
			{
				std::lock_guard< std::mutex > lock( s_pick_mutex );
				s_pick_status = "uploading...";
			}

			const std::string url = image_upload( path );
			pick_finish( url.empty( ) ? "upload failed" : "uploaded", url );
		}

		if ( SUCCEEDED( com ) )
			CoUninitialize( );

		g_image_pick_alive = false;
		return 0;
	}
}

void image_path_input( const char* label, const char* hint, std::string& value, const bool upload )
{
	static std::unordered_map< ImGuiID, std::array< char, 260 > > buffers;

	const ImGuiID id = ImGui::GetID( label );
	auto& buffer     = buffers[ id ];

	std::string status;
	{
		std::lock_guard< std::mutex > lock( s_pick_mutex );
		if ( s_pick_id == id )
			status = s_pick_status;
	}

	if ( ImGui::InputTextWithHint( label, hint, buffer.data( ), buffer.size( ) ) )
		value = buffer.data( );
	else if ( !ImGui::IsItemActive( ) && value != buffer.data( ) )
		strncpy_s( buffer.data( ), buffer.size( ), value.c_str( ), _TRUNCATE );

	const bool busy = g_image_pick_alive;

	ImGui::BeginDisabled( busy );
	if ( ImGui::Button( std::format( "{}##pick {}", upload ? "upload from pc" : "browse", label ).c_str( ), ImVec2( -1.f, 15.f ) ) && !busy ) {
		{
			std::lock_guard< std::mutex > lock( s_pick_mutex );
			s_pick_id     = id;
			s_pick_target = &value;
			s_pick_status = "picking...";
			s_pick_result.clear( );
			s_pick_done = false;
		}

		g_image_pick_alive = true; // before the thread runs: an eject right now must still wait for it
		g_utilities.create_thread( pick_thread, upload ? reinterpret_cast< void* >( 1 ) : nullptr );
	}
	ImGui::EndDisabled( );

	if ( !status.empty( ) )
		ImGui::Label( "%s", status.c_str( ) );
}

void image_pick_apply( )
{
	std::lock_guard< std::mutex > lock( s_pick_mutex );
	if ( !s_pick_done )
		return;

	if ( s_pick_target && !s_pick_result.empty( ) )
		*s_pick_target = s_pick_result;

	s_pick_result.clear( );
	s_pick_done = false;
}

void image_pick_cancel( )
{
	if ( const DWORD thread = s_pick_thread )
		EnumThreadWindows(
			thread,
			[]( HWND window, LPARAM ) -> BOOL {
				char name[ 16 ]{ };
				if ( GetClassNameA( window, name, sizeof( name ) ) && !strcmp( name, "#32770" ) )
					PostMessageA( window, WM_COMMAND, IDCANCEL, 0 );
				return TRUE;
			},
			0 );

	if ( HINTERNET session = s_pick_session.exchange( nullptr ) )
		WinHttpCloseHandle( session );
}

void n_menu::impl_t::tab_inventory( )
{
	g_skins.init_parser( );

	const auto copy_to_buffer = []( char* buffer, std::size_t size, const std::string& value ) {
		const std::size_t len = value.size( ) < size - 1 ? value.size( ) : size - 1;
		std::memcpy( buffer, value.c_str( ), len );
		buffer[ len ] = '\0';
	};

	const auto skin_selector = []( const char* label, const std::vector< n_skins::paint_kit_entry_t >& kits, int* paint_kit,
	                               ImGuiTextFilter& filter ) {
		if ( kits.empty( ) ) {
			menu_widgets::slider_int( label, paint_kit, 0, 1200, "%d" );
			return;
		}

		const char* current = "default";
		for ( const auto& kit : kits ) {
			if ( kit.m_id == *paint_kit ) {
				current = kit.m_name.c_str( );
				break;
			}
		}

		ImGui::Label( "%s: %s", label, current );

		ImGui::PushID( label );

		filter.Draw( "search##skin filter" );

		if ( ImGui::BeginListBox( "##skin list", ImVec2( 0.f, 90.f ) ) ) {
			if ( filter.PassFilter( "default" ) ) {
				if ( ImGui::Selectable( "default", *paint_kit == 0 ) )
					*paint_kit = 0;
			}

			static std::vector< int > matches{ };
			matches.clear( );

			for ( int i = 0; i < static_cast< int >( kits.size( ) ); i++ ) {
				if ( filter.PassFilter( kits[ i ].m_name.c_str( ) ) )
					matches.push_back( i );
			}

			ImGuiListClipper clipper{ };
			clipper.Begin( static_cast< int >( matches.size( ) ) );

			while ( clipper.Step( ) ) {
				for ( int row = clipper.DisplayStart; row < clipper.DisplayEnd; row++ ) {
					const auto& kit = kits[ matches[ row ] ];

					ImGui::PushID( kit.m_id );

					if ( ImGui::Selectable( kit.m_name.c_str( ), kit.m_id == *paint_kit ) )
						*paint_kit = kit.m_id;

					ImGui::PopID( );
				}
			}

			ImGui::EndListBox( );
		}

		ImGui::PopID( );
	};

	// Built-in CS2 agent and glove selectors.
	const auto name_selector = []( const char* label, const char* const* names, int count, int* index, ImGuiTextFilter& filter ) {
		ImGui::Label( "%s: %s", label, ( *index >= 0 && *index < count ) ? names[ *index ] : "?" );

		ImGui::PushID( label );

		filter.Draw( "search##name filter" );

		if ( ImGui::BeginListBox( "##name list", ImVec2( 0.f, 90.f ) ) ) {
			for ( int i = 0; i < count; i++ ) {
				if ( !filter.PassFilter( names[ i ] ) )
					continue;

				ImGui::PushID( i );

				if ( ImGui::Selectable( names[ i ], *index == i ) ) {
					*index = i;
				}

				ImGui::PopID( );
			}


			ImGui::EndListBox( );
		}

		ImGui::PopID( );
	};

	const auto color_row = []( const char* id, c_color* colors[ 4 ] ) {
		const ImVec2 next_position = ImGui::GetCursorPos( );

		for ( int i = 0; i < 4; i++ ) {
			ImGui::SameLine( );

			const std::string label = std::string( "##" ) + id + " color " + std::to_string( i );

			if ( menu_widgets::color( label.c_str( ), colors[ i ], color_picker_no_alpha_flags, 3 - i ) )
				g_skins.m_forcing_update = true;
		}

		ImGui::SetCursorPos( next_position );
	};

	const auto seed_actual_colors = []( int paint_kit, std::array< c_color*, 4 > colors ) {
		n_skins::paint_colors_t actual{ };
		if ( !n_skins::get_actual_colors( paint_kit, actual ) )
			return;

		for ( int i = 0; i < 4; i++ )
			*colors[ i ] = c_color( static_cast< int >( actual.m_rgb[ i ][ 0 ] ), static_cast< int >( actual.m_rgb[ i ][ 1 ] ),
			                        static_cast< int >( actual.m_rgb[ i ][ 2 ] ) );
	};

	const auto update_button = []( ) {
<<<<<<< HEAD
		if ( ImGui::Button( "refresh", ImVec2( -1.f, 15.f ) ) )
=======
		if ( ImGui::Button( "update", ImVec2( -1.f, 15.f ) ) )
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
			g_skins.m_full_update = true;
	};

	static bool edit_t = false;

	const auto team_bar = []( std::uint32_t same_var, const auto& copy_from_other ) {
		bool& same = GET_VARIABLE( same_var, bool );

		if ( !same ) {
			for ( const bool t : { false, true } ) {
				const bool on = edit_t == t;
				if ( on )
					ImGui::PushStyleColor( ImGuiCol_Text, ImGui::GetStyleColorVec4( ImGuiCol_Accent ) );
				if ( ImGui::Button( t ? "terrorist" : "counter terrorist", ImVec2( -1.f, 15.f ) ) )
					edit_t = t;
				if ( on )
					ImGui::PopStyleColor( );
			}
		}

		menu_widgets::checkbox( "same skins on both teams", &same );

		if ( !same && ImGui::Button( edit_t ? "copy from counter terrorist" : "copy from terrorist", ImVec2( -1.f, 15.f ) ) )
			copy_from_other( edit_t );
	};

	// GET_VARIABLE( dst ) = GET_VARIABLE( src ): same size vectors keep their buffer, frame stage holds refs
	const auto copy_team = []( auto* type, std::uint32_t ct, std::uint32_t t, bool to_t ) {
		using T = std::remove_pointer_t< decltype( type ) >;
		GET_VARIABLE( to_t ? t : ct, T ) = GET_VARIABLE( to_t ? ct : t, T );
	};

#define TV( name ) ( tside ? g_variables.name##_tside : g_variables.name )
#define COPY_TEAM( name, type ) copy_team( static_cast< type* >( nullptr ), g_variables.name, g_variables.name##_tside, to_t )

	switch ( this->m_subtab ) {
	case 0: {
		const bool tside = !GET_VARIABLE( g_variables.m_skins_same_weapons, bool ) && edit_t;

		menu_columns_begin( );

		if ( menu_group_begin( "weapons" ) ) {
			team_bar( g_variables.m_skins_same_weapons, [ & ]( bool to_t ) {
				COPY_TEAM( m_weapon_skins_enable, bool );
				COPY_TEAM( m_weapon_skins_paint_kit, std::vector< int > );
				COPY_TEAM( m_weapon_skins_wear, std::vector< float > );
				COPY_TEAM( m_weapon_skins_seed, std::vector< int > );
				COPY_TEAM( m_weapon_skins_stattrak, std::vector< bool > );
				COPY_TEAM( m_weapon_skins_stattrak_kills, std::vector< int > );
				COPY_TEAM( m_weapon_skins_stattrak_custom_color, std::vector< bool > );
				COPY_TEAM( m_weapon_skins_stattrak_color, std::vector< c_color > );
				COPY_TEAM( m_weapon_skins_custom_name, std::vector< std::string > );
				COPY_TEAM( m_weapon_skins_custom_color, std::vector< bool > );
				COPY_TEAM( m_weapon_skins_color_1, std::vector< c_color > );
				COPY_TEAM( m_weapon_skins_color_2, std::vector< c_color > );
				COPY_TEAM( m_weapon_skins_color_3, std::vector< c_color > );
				COPY_TEAM( m_weapon_skins_color_4, std::vector< c_color > );
				COPY_TEAM( m_weapon_skins_sticker_kit, std::vector< int > );
				COPY_TEAM( m_weapon_skins_sticker_wear, std::vector< float > );
				COPY_TEAM( m_weapon_skins_sticker_scale, std::vector< float > );
				COPY_TEAM( m_weapon_skins_sticker_rotation, std::vector< float > );
				COPY_TEAM( m_weapon_skins_sticker_image, std::vector< std::string > );
				COPY_TEAM( m_knife_enable, bool );
				COPY_TEAM( m_knife_model, int );
				COPY_TEAM( m_knife_fix_view, bool );
				COPY_TEAM( m_knife_anims_enable, bool );
				COPY_TEAM( m_knife_anims_model, int );
				COPY_TEAM( m_knife_paint_kit, int );
				COPY_TEAM( m_knife_wear, float );
				COPY_TEAM( m_knife_seed, int );
				COPY_TEAM( m_knife_stattrak, bool );
				COPY_TEAM( m_knife_stattrak_kills, int );
				COPY_TEAM( m_knife_custom_name, std::string );
				COPY_TEAM( m_knife_custom_color, bool );
				COPY_TEAM( m_knife_color_1, c_color );
				COPY_TEAM( m_knife_color_2, c_color );
				COPY_TEAM( m_knife_color_3, c_color );
				COPY_TEAM( m_knife_color_4, c_color );
				g_skins.m_forcing_update = true;
			} );

			menu_widgets::checkbox( "enable weapon skins", &GET_VARIABLE( TV( m_weapon_skins_enable ), bool ) );
			menu_widgets::combo( "weapon", &GET_VARIABLE( g_variables.m_weapon_skins_selected, int ),
			              "usp-s\0p2000\0glock-18\0p250\0five-seven\0tec-9\0cz75-auto\0dual berettas\0deagle\0r8 revolver\0famas\0galil "
			              "ar\0m4a4\0m4a1-s\0ak-47\0sg 553\0aug\0ssg 08\0awp\0scar-20\0g3sg1\0sawed-off\0m249\0negev\0mag-7\0xm1014\0nova\0pp-"
			              "bizon\0mp5-sd\0mp7\0mp9\0mac-10\0p90\0ump-45\0zeus x27\0" );

			const int sel        = GET_VARIABLE( g_variables.m_weapon_skins_selected, int );
			auto& paint_kits     = GET_VARIABLE( TV( m_weapon_skins_paint_kit ), std::vector< int > );
			auto& wears          = GET_VARIABLE( TV( m_weapon_skins_wear ), std::vector< float > );
			auto& seeds          = GET_VARIABLE( TV( m_weapon_skins_seed ), std::vector< int > );
			auto& stattraks      = GET_VARIABLE( TV( m_weapon_skins_stattrak ), std::vector< bool > );
			auto& stattrak_kills = GET_VARIABLE( TV( m_weapon_skins_stattrak_kills ), std::vector< int > );
			auto& custom_names   = GET_VARIABLE( TV( m_weapon_skins_custom_name ), std::vector< std::string > );

			if ( sel >= 0 && sel < static_cast< int >( paint_kits.size( ) ) && sel < static_cast< int >( wears.size( ) ) &&
			     sel < static_cast< int >( seeds.size( ) ) && sel < static_cast< int >( stattraks.size( ) ) &&
			     sel < static_cast< int >( stattrak_kills.size( ) ) && sel < static_cast< int >( custom_names.size( ) ) ) {
				static ImGuiTextFilter weapon_skin_filter{ };
				skin_selector( "paint kit", g_skins.m_parser_skins, &paint_kits[ sel ], weapon_skin_filter );

				menu_widgets::slider_float( "wear", &wears[ sel ], 0.0001f, 1.f, "%.4f" );
				menu_widgets::slider_int( "pattern", &seeds[ sel ], 0, 1023, "%d" );

				bool stattrak = stattraks[ sel ];
				if ( menu_widgets::checkbox( "stattrak", &stattrak ) )
					stattraks[ sel ] = stattrak;

				if ( stattrak )
					menu_widgets::slider_int( "kills", &stattrak_kills[ sel ], 0, 99999, "%d" );

				static char weapon_name[ 41 ] = { };
				static int last_selected      = -1;

				if ( last_selected != sel ) {
					last_selected = sel;
					copy_to_buffer( weapon_name, sizeof( weapon_name ), custom_names[ sel ] );
				}

				if ( ImGui::InputText( "name tag", weapon_name, sizeof( weapon_name ) ) )
					custom_names[ sel ] = weapon_name;
				else if ( !ImGui::IsItemActive( ) && custom_names[ sel ] != weapon_name )
					copy_to_buffer( weapon_name, sizeof( weapon_name ), custom_names[ sel ] );

				auto& custom_colors = GET_VARIABLE( TV( m_weapon_skins_custom_color ), std::vector< bool > );
				auto& colors_1      = GET_VARIABLE( TV( m_weapon_skins_color_1 ), std::vector< c_color > );
				auto& colors_2      = GET_VARIABLE( TV( m_weapon_skins_color_2 ), std::vector< c_color > );
				auto& colors_3      = GET_VARIABLE( TV( m_weapon_skins_color_3 ), std::vector< c_color > );
				auto& colors_4      = GET_VARIABLE( TV( m_weapon_skins_color_4 ), std::vector< c_color > );

				if ( sel < static_cast< int >( custom_colors.size( ) ) && sel < static_cast< int >( colors_1.size( ) ) &&
				     sel < static_cast< int >( colors_2.size( ) ) && sel < static_cast< int >( colors_3.size( ) ) &&
				     sel < static_cast< int >( colors_4.size( ) ) ) {
					bool custom_color = custom_colors[ sel ];
					if ( menu_widgets::checkbox( "custom color", &custom_color ) ) {
						custom_colors[ sel ]     = custom_color;
						g_skins.m_forcing_update = true;

						if ( custom_color )
							seed_actual_colors( paint_kits[ sel ], { &colors_1[ sel ], &colors_2[ sel ], &colors_3[ sel ], &colors_4[ sel ] } );
					}

					if ( custom_color ) {
						c_color* weapon_colors[ 4 ] = { &colors_1[ sel ], &colors_2[ sel ], &colors_3[ sel ], &colors_4[ sel ] };
						color_row( "weapon", weapon_colors );
					}
				}

				auto& sticker_kits      = GET_VARIABLE( TV( m_weapon_skins_sticker_kit ), std::vector< int > );
				auto& sticker_wears     = GET_VARIABLE( TV( m_weapon_skins_sticker_wear ), std::vector< float > );
				auto& sticker_scales    = GET_VARIABLE( TV( m_weapon_skins_sticker_scale ), std::vector< float > );
				auto& sticker_rotations = GET_VARIABLE( TV( m_weapon_skins_sticker_rotation ), std::vector< float > );

				menu_widgets::combo( "sticker slot", &GET_VARIABLE( g_variables.m_weapon_skins_sticker_slot, int ),
				              "slot 1\0slot 2\0slot 3\0slot 4\0slot 5\0" );

				const int slot    = GET_VARIABLE( g_variables.m_weapon_skins_sticker_slot, int );
				const int sticker = sel * 5 + slot;

				if ( slot >= 0 && slot < 5 && sticker < static_cast< int >( sticker_kits.size( ) ) &&
				     sticker < static_cast< int >( sticker_wears.size( ) ) && sticker < static_cast< int >( sticker_scales.size( ) ) &&
				     sticker < static_cast< int >( sticker_rotations.size( ) ) ) {
					static ImGuiTextFilter sticker_filter{ };
					skin_selector( "sticker", g_skins.m_parser_stickers, &sticker_kits[ sticker ], sticker_filter );

					if ( sticker_kits[ sticker ] > 0 ) {
						menu_widgets::slider_float( "sticker wear", &sticker_wears[ sticker ], 0.f, 1.f, "%.4f" );
						menu_widgets::slider_float( "sticker scale", &sticker_scales[ sticker ], 0.1f, 5.f, "%.2f" );
						menu_widgets::slider_float( "sticker rotation", &sticker_rotations[ sticker ], 0.f, 360.f, "%.0f" );
					}
				}
			}

			update_button( );

			static bool open_reset_popup = false;
			if ( ImGui::Button( "reset skins", ImVec2( -1.f, 15.f ) ) )
				open_reset_popup = true;

			if ( open_reset_popup ) {
				save_popup( "reset all weapon skins", open_reset_popup, ImVec2( 220.f, -1.f ), []( ) {
					if ( ImGui::Button( "yes", ImVec2( ( ImGui::GetRowFrameWidth( ) - 14.f ) * 0.5f, 15.f ) ) ) {
						for ( const std::uint32_t variable : { g_variables.m_weapon_skins_paint_kit, g_variables.m_weapon_skins_paint_kit_tside,
						                                       g_variables.m_weapon_skins_seed, g_variables.m_weapon_skins_seed_tside,
						                                       g_variables.m_weapon_skins_stattrak_kills, g_variables.m_weapon_skins_stattrak_kills_tside,
						                                       g_variables.m_weapon_skins_sticker_kit, g_variables.m_weapon_skins_sticker_kit_tside } )
							g_config.reset< std::vector< int > >( variable );

						for ( const std::uint32_t variable : { g_variables.m_weapon_skins_wear, g_variables.m_weapon_skins_wear_tside,
						                                       g_variables.m_weapon_skins_sticker_wear, g_variables.m_weapon_skins_sticker_wear_tside,
						                                       g_variables.m_weapon_skins_sticker_scale, g_variables.m_weapon_skins_sticker_scale_tside,
						                                       g_variables.m_weapon_skins_sticker_rotation, g_variables.m_weapon_skins_sticker_rotation_tside } )
							g_config.reset< std::vector< float > >( variable );

						for ( const std::uint32_t variable : { g_variables.m_weapon_skins_stattrak, g_variables.m_weapon_skins_stattrak_tside,
						                                       g_variables.m_weapon_skins_custom_color, g_variables.m_weapon_skins_custom_color_tside,
						                                       g_variables.m_weapon_skins_stattrak_custom_color, g_variables.m_weapon_skins_stattrak_custom_color_tside } )
							g_config.reset< std::vector< bool > >( variable );

						for ( const std::uint32_t variable : { g_variables.m_weapon_skins_stattrak_color, g_variables.m_weapon_skins_stattrak_color_tside,
						                                       g_variables.m_weapon_skins_color_1, g_variables.m_weapon_skins_color_1_tside,
						                                       g_variables.m_weapon_skins_color_2, g_variables.m_weapon_skins_color_2_tside,
						                                       g_variables.m_weapon_skins_color_3, g_variables.m_weapon_skins_color_3_tside,
						                                       g_variables.m_weapon_skins_color_4, g_variables.m_weapon_skins_color_4_tside } )
							g_config.reset< std::vector< c_color > >( variable );

						g_config.reset< std::vector< std::string > >( g_variables.m_weapon_skins_custom_name );
						g_config.reset< std::vector< std::string > >( g_variables.m_weapon_skins_custom_name_tside );
						g_config.reset< std::vector< std::string > >( g_variables.m_weapon_skins_sticker_image );
						g_config.reset< std::vector< std::string > >( g_variables.m_weapon_skins_sticker_image_tside );

						g_logger.print( "reset all weapon skins" );
						open_reset_popup = false;
					}

					ImGui::SameLine( );

					if ( ImGui::Button( "no", ImVec2( -1.f, 15.f ) ) )
						open_reset_popup = false;
				} );
			}
		}
		menu_group_end( );

		menu_columns_next( );

		if ( menu_group_begin( "knife" ) ) {
			menu_widgets::checkbox( "enable knife", &GET_VARIABLE( TV( m_knife_enable ), bool ) );
			if ( GET_VARIABLE( TV( m_knife_enable ), bool ) ) {
				auto& knife_model = GET_VARIABLE( TV( m_knife_model ), int );
				int knife_menu_index = knife_model == 17 ? 0 : knife_model > 17 ? knife_model - 1 : knife_model;
				if ( menu_widgets::combo( "knife model", &knife_menu_index,
				              "default\0bayonet\0m9 bayonet\0karambit\0bowie\0butterfly\0falchion\0flip\0gut\0huntsman\0shadow "
				              "daggers\0navaja\0stiletto\0talon\0ursus\0default ct\0default t\0css "
				              "knife\0outdoor\0canis\0cord\0skeleton\0kukri\0" ) )
					knife_model = knife_menu_index >= 17 ? knife_menu_index + 1 : knife_menu_index;

				if ( GET_VARIABLE( TV( m_knife_model ), int ) == 10 )
					menu_widgets::checkbox( "fix view", &GET_VARIABLE( TV( m_knife_fix_view ), bool ) );

				static ImGuiTextFilter knife_skin_filter{ };
				skin_selector( "paint kit", g_skins.m_parser_skins, &GET_VARIABLE( TV( m_knife_paint_kit ), int ),
				               knife_skin_filter );

				menu_widgets::slider_float( "knife wear", &GET_VARIABLE( TV( m_knife_wear ), float ), 0.0001f, 1.f, "%.4f" );
				menu_widgets::slider_int( "knife pattern", &GET_VARIABLE( TV( m_knife_seed ), int ), 0, 1023, "%d" );

				menu_widgets::checkbox( "knife stattrak", &GET_VARIABLE( TV( m_knife_stattrak ), bool ) );
				if ( GET_VARIABLE( TV( m_knife_stattrak ), bool ) ) {
					menu_widgets::slider_int( "knife kills", &GET_VARIABLE( TV( m_knife_stattrak_kills ), int ), 0, 99999, "%d" );
				}

				static char knife_name[ 41 ] = { };
				auto& knife_name_var         = GET_VARIABLE( TV( m_knife_custom_name ), std::string );

				if ( ImGui::InputText( "knife name tag", knife_name, sizeof( knife_name ) ) )
					knife_name_var = knife_name;
				else if ( !ImGui::IsItemActive( ) && knife_name_var != knife_name )
					copy_to_buffer( knife_name, sizeof( knife_name ), knife_name_var );

				if ( menu_widgets::checkbox( "custom color##knife", &GET_VARIABLE( TV( m_knife_custom_color ), bool ) ) ) {
					g_skins.m_forcing_update = true;

					if ( GET_VARIABLE( TV( m_knife_custom_color ), bool ) )
						seed_actual_colors( GET_VARIABLE( TV( m_knife_paint_kit ), int ),
						                     { &GET_VARIABLE( TV( m_knife_color_1 ), c_color ),
						                       &GET_VARIABLE( TV( m_knife_color_2 ), c_color ),
						                       &GET_VARIABLE( TV( m_knife_color_3 ), c_color ),
						                       &GET_VARIABLE( TV( m_knife_color_4 ), c_color ) } );
				}
				if ( GET_VARIABLE( TV( m_knife_custom_color ), bool ) ) {
					c_color* knife_colors[ 4 ] = {
						&GET_VARIABLE( TV( m_knife_color_1 ), c_color ), &GET_VARIABLE( TV( m_knife_color_2 ), c_color ),
						&GET_VARIABLE( TV( m_knife_color_3 ), c_color ), &GET_VARIABLE( TV( m_knife_color_4 ), c_color )
					};

					color_row( "knife", knife_colors );
				}
			}

			update_button( );
		}
		menu_group_end( );

		menu_columns_end( );
		break;
	}
	case 1: {
		const bool same  = GET_VARIABLE( g_variables.m_skins_same_player, bool );
		const bool tside = !same && edit_t;

		menu_columns_begin( );

		if ( menu_group_begin( "agents" ) ) {
			team_bar( g_variables.m_skins_same_player, [ & ]( bool to_t ) {
				COPY_TEAM( m_gloves_enable, bool );
				COPY_TEAM( m_gloves_model, int );
				COPY_TEAM( m_gloves_paint_kit, int );
				COPY_TEAM( m_gloves_wear, float );
				COPY_TEAM( m_gloves_seed, int );
				COPY_TEAM( m_gloves_custom_color, bool );
				COPY_TEAM( m_gloves_colors, std::vector< c_color > );
				// agents were always per team: m_agent_t / m_agent_ct
				copy_team( static_cast< int* >( nullptr ), g_variables.m_agent_ct, g_variables.m_agent_t, to_t );
				g_skins.m_forcing_update = true;
			} );

			menu_widgets::checkbox( "enable agents", &GET_VARIABLE( g_variables.m_agent_enable, bool ) );
			if ( GET_VARIABLE( g_variables.m_agent_enable, bool ) ) {
				static ImGuiTextFilter t_agent_filter{ }, ct_agent_filter{ };
				if ( same || edit_t )
					name_selector( "t agent", n_skins::AGENT_NAMES, n_skins::AGENT_NAME_COUNT, &GET_VARIABLE( g_variables.m_agent_t, int ), t_agent_filter );
				if ( same || !edit_t )
					name_selector( "ct agent", n_skins::AGENT_NAMES, n_skins::AGENT_NAME_COUNT, &GET_VARIABLE( g_variables.m_agent_ct, int ), ct_agent_filter );
			}

			update_button( );
		}
		menu_group_end( );

		menu_columns_next( );

		if ( menu_group_begin( "gloves" ) ) {
			menu_widgets::checkbox( "enable gloves", &GET_VARIABLE( TV( m_gloves_enable ), bool ) );
			if ( GET_VARIABLE( TV( m_gloves_enable ), bool ) ) {
				static const char* const glove_models[] = { "default", "broken fang", "bloodhound", "sport", "slick",
					                                        "leather wrap", "moto", "specialist", "hydra" };
				static ImGuiTextFilter glove_model_filter{ };
				name_selector( "glove model", glove_models, IM_ARRAYSIZE( glove_models ), &GET_VARIABLE( TV( m_gloves_model ), int ),
				               glove_model_filter );

				static ImGuiTextFilter glove_skin_filter{ };
				skin_selector( "paint kit", g_skins.m_parser_gloves, &GET_VARIABLE( TV( m_gloves_paint_kit ), int ),
				               glove_skin_filter );

				menu_widgets::slider_float( "glove wear", &GET_VARIABLE( TV( m_gloves_wear ), float ), 0.0001f, 1.f, "%.4f" );
				menu_widgets::slider_int( "glove pattern", &GET_VARIABLE( TV( m_gloves_seed ), int ), 0, 1023, "%d" );
			}

			update_button( );
		}
		menu_group_end( );

		menu_columns_end( );
		break;
	}
	}

#undef TV
#undef COPY_TEAM
}

void n_menu::impl_t::tab_fonts( )
{
	/* indicators + esp share one layout: font settings | file list */
	const auto render_font_page = [ ]( const char* name, const std::uint32_t settings_var, const std::uint32_t flags_var,
	                                   const e_custom_font_names custom_font, const e_font_names default_font, ImGuiTextFilter& filter ) {
		menu_columns_begin( );

		if ( menu_group_begin( name ) ) {
			menu_widgets::slider_int( "size", &GET_VARIABLE( settings_var, font_setting_t ).m_size, 0, 50, "%d" );

			menu_widgets::multiselect( "font flags", GET_VARIABLE( flags_var, std::vector< bool > ),
<<<<<<< HEAD
			                   { "no antialias", "dropshadow", "outline", "monospace" },
=======
			                   { "no antialias", "dropshadow", "outline", "monospace", "bold" },
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
			                   GET_VARIABLE( flags_var, std::vector< bool > ).size( ) );

			if ( ImGui::Button( "reset to default", ImVec2( -1.f, 15.f ) ) )
				g_render.m_custom_fonts[ custom_font ] = g_render.m_fonts[ default_font ];

			if ( ImGui::Button( "reload fonts", ImVec2( -1.f, 15.f ) ) )
				g_render.m_reload_fonts = true;
		}
		menu_group_end( );

		menu_columns_next( );

		if ( menu_group_begin( "font list" ) ) {
			filter.Draw( "search for a font" );

			if ( ImGui::BeginListBox( "##font list", ImVec2( 0.f, 300.f ) ) ) {
				for ( const auto& iterator : g_fonts.m_font_file_names ) {
					if ( filter.PassFilter( iterator.c_str( ) ) )
						if ( ImGui::Selectable( iterator.c_str( ),
						                        HASH_RT( GET_VARIABLE( settings_var, font_setting_t ).m_name.c_str( ) ) == HASH_RT( iterator.c_str( ) ) ) )
							GET_VARIABLE( settings_var, font_setting_t ).m_name = iterator;
				}
				ImGui::EndListBox( );
			}
		}
		menu_group_end( );

		menu_columns_end( );
	};

	switch ( this->m_subtab ) {
	case 0: {
		static ImGuiTextFilter indicator_font_search_filter{ };
		render_font_page( "indicator font", g_variables.m_indicator_font_settings, g_variables.m_indicator_font_flags,
		                  e_custom_font_names::custom_font_name_indicator, e_font_names::font_name_indicator_29, indicator_font_search_filter );
		break;
	}
	case 1: {
		static ImGuiTextFilter esp_font_search_filter{ };
		render_font_page( "esp font", g_variables.m_esp_font_settings, g_variables.m_esp_font_flags, e_custom_font_names::custom_font_name_esp,
		                  e_font_names::font_name_verdana_bd_11, esp_font_search_filter );
		break;
	}
	case 2: {
<<<<<<< HEAD
		auto& font_var = GET_VARIABLE( g_variables.m_def_hud_font, std::string );
=======
		auto& font_var = GET_VARIABLE( g_variables.m_chud_hud_font_custom, std::string );
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

		static char chud_font_buffer[ 64 ] = { };
		static ImGuiTextFilter chud_font_search_filter{ };

		menu_columns_begin( );

<<<<<<< HEAD
		if ( menu_group_begin( "didy hud font" ) ) {
			/* live like the default hud page: picked FILE -> fontconfig via g_hud_font queue, chud rebuilds */
			text_buffer_sync( "font file", font_var, chud_font_buffer, sizeof( chud_font_buffer ) );

			menu_widgets::slider_float( "font scale", &GET_VARIABLE( g_variables.m_def_hud_font_scale, float ), 50.f, 150.f, "%.0f%%" );
			menu_widgets::slider_float( "text nudge x", &GET_VARIABLE( g_variables.m_def_hud_font_nudge_x, float ), -20.f, 20.f, "%.0f" );
			menu_widgets::slider_float( "text nudge y", &GET_VARIABLE( g_variables.m_def_hud_font_nudge_y, float ), -20.f, 20.f, "%.0f" );
=======
		if ( menu_group_begin( "chud hud font" ) ) {
			/* live like the default hud page: picked FILE -> fontconfig via g_hud_font queue, chud rebuilds */
			text_buffer_sync( "font file", font_var, chud_font_buffer, sizeof( chud_font_buffer ) );

			menu_widgets::slider_float( "font scale", &GET_VARIABLE( g_variables.m_chud_hud_font_scale, float ), 50.f, 150.f, "%.0f%%" );
			menu_widgets::slider_float( "text nudge x", &GET_VARIABLE( g_variables.m_chud_hud_font_nudge_x, float ), -20.f, 20.f, "%.0f" );
			menu_widgets::slider_float( "text nudge y", &GET_VARIABLE( g_variables.m_chud_hud_font_nudge_y, float ), -20.f, 20.f, "%.0f" );
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

			/* same var as the default hud page: hinting is panorama wide */
			menu_widgets::combo( "text quality", &GET_VARIABLE( g_variables.m_def_hud_font_quality, int ), "stock\0sharp (full hinting)\0smooth (light hinting)\0unhinted\0" );

			if ( ImGui::Button( "apply again", ImVec2( -1.f, 15.f ) ) )
				g_chud.reapply_font( );

			if ( ImGui::Button( "back to stratum2", ImVec2( -1.f, 15.f ) ) ) {
				font_var.clear( );
<<<<<<< HEAD
				GET_VARIABLE( g_variables.m_def_hud_font_quality, int ) = 0;
=======
				GET_VARIABLE( g_variables.m_chud_hud_font, int ) = 0;
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
				chud_font_buffer[ 0 ] = '\0';
			}

			if ( ImGui::Button( "restore stock fonts.conf", ImVec2( -1.f, 15.f ) ) )
				g_chud.restore_fonts_conf( );
		}
		menu_group_end( );

		menu_columns_next( );

		if ( menu_group_begin( "font list" ) ) {
			chud_font_search_filter.Draw( "search for a font" );

			if ( ImGui::BeginListBox( "##font list", ImVec2( 0.f, 300.f ) ) ) {
				for ( const auto& iterator : g_fonts.m_font_file_names ) {
					if ( chud_font_search_filter.PassFilter( iterator.c_str( ) ) )
						if ( ImGui::Selectable( iterator.c_str( ), HASH_RT( font_var.c_str( ) ) == HASH_RT( iterator.c_str( ) ) ) ) {
							font_var             = iterator;
							const std::size_t len = ImMin( font_var.size( ), sizeof( chud_font_buffer ) - 1 );
							std::memcpy( chud_font_buffer, font_var.c_str( ), len );
							chud_font_buffer[ len ] = '\0';
						}
				}
				ImGui::EndListBox( );
			}
		}
		menu_group_end( );

		menu_columns_end( );
		break;
	}
	case 3: {
		auto& font_var = GET_VARIABLE( g_variables.m_def_hud_font, std::string );

		static char def_font_buffer[ 64 ] = { };
		static ImGuiTextFilter def_font_search_filter{ };

		menu_columns_begin( );

		if ( menu_group_begin( "default hud font" ) ) {
			/* live: picking a FILE ( same list as the other pickers ) applies in game within ~0.5 s, no fonts.conf
			   edit, no restart ( g_hud_font ) */
			text_buffer_sync( "font file", font_var, def_font_buffer, sizeof( def_font_buffer ) );

			menu_widgets::slider_float( "font scale", &GET_VARIABLE( g_variables.m_def_hud_font_scale, float ), 50.f, 150.f, "%.0f%%" );
			menu_widgets::slider_float( "text nudge x", &GET_VARIABLE( g_variables.m_def_hud_font_nudge_x, float ), -20.f, 20.f, "%.0f" );
			menu_widgets::slider_float( "text nudge y", &GET_VARIABLE( g_variables.m_def_hud_font_nudge_y, float ), -20.f, 20.f, "%.0f" );

			/* FT_Load_Glyph hinting for every panorama glyph, stock font included ( g_hud_font.glyph_flags ) */
			menu_widgets::combo( "text quality", &GET_VARIABLE( g_variables.m_def_hud_font_quality, int ), "stock\0sharp (full hinting)\0smooth (light hinting)\0unhinted\0" );

			if ( ImGui::Button( "apply again", ImVec2( -1.f, 15.f ) ) )
				g_hud_font.apply_now( );

			if ( ImGui::Button( "back to stratum2", ImVec2( -1.f, 15.f ) ) ) {
				font_var.clear( );
				def_font_buffer[ 0 ] = '\0';
			}

			if ( ImGui::Button( "restore stock fonts.conf", ImVec2( -1.f, 15.f ) ) )
				g_chud.restore_fonts_conf( );
		}
		menu_group_end( );

		menu_columns_next( );

		if ( menu_group_begin( "font list" ) ) {
			def_font_search_filter.Draw( "search for a font" );

			if ( ImGui::BeginListBox( "##font list", ImVec2( 0.f, 300.f ) ) ) {
				for ( const auto& iterator : g_fonts.m_font_file_names ) {
					if ( def_font_search_filter.PassFilter( iterator.c_str( ) ) )
						if ( ImGui::Selectable( iterator.c_str( ), HASH_RT( font_var.c_str( ) ) == HASH_RT( iterator.c_str( ) ) ) ) {
							font_var             = iterator;
							const std::size_t len = ImMin( font_var.size( ), sizeof( def_font_buffer ) - 1 );
							std::memcpy( def_font_buffer, font_var.c_str( ), len );
							def_font_buffer[ len ] = '\0';
							g_hud_font.apply_now( ); /* click = on the hud next frame */
						}
				}
				ImGui::EndListBox( );
			}
		}
		menu_group_end( );

		menu_columns_end( );
		break;
	}
<<<<<<< HEAD
=======
	case 4: {
		static ImGuiTextFilter net_graph_font_search_filter{ };
		render_font_page( "net graph font", g_variables.m_net_graph_font_settings, g_variables.m_net_graph_font_flags,
		                  e_custom_font_names::custom_font_name_net_graph, e_font_names::font_name_legendware_lucida_10, net_graph_font_search_filter );
		break;
	}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
	}
}

static void player_list_scrollbar( )
{
	ImGuiWindow* const window = ImGui::GetCurrentWindow( );
	const ImVec2 pos = ImGui::GetWindowPos( );
	const ImVec2 size = ImGui::GetWindowSize( );
	const float max_scroll = ImGui::GetScrollMaxY( );
	const float width = 19.f;
	const float arrow_h = ImMin( 25.f, ImMax( 12.f, ( size.y - 8.f ) * 0.5f ) );
	if ( max_scroll <= 0.5f || size.y <= arrow_h * 2.f + 8.f )
		return;

	const ImVec2 bar_min( pos.x + size.x - width, pos.y );
	const ImVec2 bar_max( pos.x + size.x, pos.y + size.y );
	const float track_top = bar_min.y + arrow_h;
	const float track_bottom = bar_max.y - arrow_h;
	const float track_h = track_bottom - track_top;
	const float thumb_h = ImClamp( track_h * size.y / ( size.y + max_scroll ), width, track_h );
	const float thumb_y = track_top + ( track_h - thumb_h ) * ImSaturate( ImGui::GetScrollY( ) / max_scroll );
	const ImVec2 thumb_min( bar_min.x, thumb_y );
	const ImVec2 thumb_max( bar_max.x, thumb_y + thumb_h );

	static bool dragging = false;
	static float drag_offset = 0.f;
	ImGuiWindow* const current = ImGui::GetCurrentWindow( );
	const ImVec2 saved_cursor = current->DC.CursorPos;
	const ImVec2 saved_cursor_max = current->DC.CursorMaxPos;
	ImGui::SetCursorScreenPos( bar_min );
	ImGui::InvisibleButton( "##player-list-scrollbar", ImVec2( width, size.y ) );
	const bool clicked = ImGui::IsItemClicked( ImGuiMouseButton_Left );
	const bool active = ImGui::IsItemActive( );
	const ImVec2 mouse = ImGui::GetIO( ).MousePos;
	if ( clicked ) {
		if ( ImGui::IsMouseHoveringRect( thumb_min, thumb_max, false ) ) {
			dragging = true;
			drag_offset = mouse.y - thumb_y;
		} else if ( mouse.y < track_top ) {
			ImGui::SetScrollY( ImMax( 0.f, ImGui::GetScrollY( ) - 80.f ) );
		} else if ( mouse.y >= track_bottom ) {
			ImGui::SetScrollY( ImMin( max_scroll, ImGui::GetScrollY( ) + 80.f ) );
		} else if ( mouse.y < thumb_y ) {
			ImGui::SetScrollY( ImMax( 0.f, ImGui::GetScrollY( ) - size.y ) );
		} else {
			ImGui::SetScrollY( ImMin( max_scroll, ImGui::GetScrollY( ) + size.y ) );
		}
	}
	if ( dragging ) {
		if ( active && ImGui::IsMouseDown( ImGuiMouseButton_Left ) ) {
			const float span = track_h - thumb_h;
			const float ratio = span > 0.f ? ImSaturate( ( mouse.y - drag_offset - track_top ) / span ) : 0.f;
			ImGui::SetScrollY( ratio * max_scroll );
		} else {
			dragging = false;
		}
	}
	current->DC.CursorPos = saved_cursor;
	current->DC.CursorMaxPos = saved_cursor_max;

	ImDrawList* const draw = ImGui::GetWindowDrawList( );
	const ImU32 lit = IM_COL32( 128, 128, 128, 255 );
	const ImU32 dim = IM_COL32( 40, 46, 34, 255 );
	const ImU32 fill = IM_COL32( 76, 88, 68, 255 );
	draw->AddRectFilled( bar_min, bar_max, IM_COL32( 90, 106, 80, 255 ) );
	draw->AddRectFilled( thumb_min, thumb_max, fill );
	draw->AddRectFilled( thumb_min, ImVec2( thumb_max.x, thumb_min.y + 1.f ), lit );
	draw->AddRectFilled( thumb_min, ImVec2( thumb_min.x + 1.f, thumb_max.y ), lit );
	draw->AddRectFilled( ImVec2( thumb_min.x, thumb_max.y - 1.f ), thumb_max, dim );
	draw->AddRectFilled( ImVec2( thumb_max.x - 1.f, thumb_min.y ), thumb_max, dim );
	for ( int arrow = 0; arrow < 2; ++arrow ) {
		const float y0 = arrow == 0 ? bar_min.y : bar_max.y - arrow_h;
		const ImVec2 a( bar_min.x, y0 ), b( bar_max.x, y0 + arrow_h );
		draw->AddRectFilled( ImVec2( a.x + 1.f, a.y + 1.f ), ImVec2( b.x - 1.f, b.y - 1.f ), fill );
		draw->AddRectFilled( a, ImVec2( b.x, a.y + 1.f ), lit );
		draw->AddRectFilled( a, ImVec2( a.x + 1.f, b.y ), lit );
		draw->AddRectFilled( ImVec2( a.x, b.y - 1.f ), b, dim );
		draw->AddRectFilled( ImVec2( b.x - 1.f, a.y ), b, dim );
		const float cx = ( a.x + b.x ) * 0.5f;
		const float cy = ( a.y + b.y ) * 0.5f;
		const ImU32 color = IM_COL32( 160, 170, 149, 255 );
		for ( int row = 0; row < 4; ++row ) {
			const float half = static_cast< float >( row );
			const float yy = arrow == 0 ? cy - 2.f + row : cy + 2.f - row;
			draw->AddRectFilled( ImVec2( cx - half, yy ), ImVec2( cx + half + 1.f, yy + 1.f ), color );
		}
	}
}

void n_menu::impl_t::player_list_page( )
{
	const std::vector< menu_player_t > players = menu_players( );
	static int selected_player = -1;
	int shown = 0;

	if ( ImGui::BeginChild( "players", ImVec2( 0.f, -menu_bottom_band_height ), false, ImGuiWindowFlags_NoScrollbar, true ) ) {
		const ImVec2 panel_min = ImGui::GetWindowPos( );
		const ImVec2 panel_size = ImGui::GetWindowSize( );
		const ImVec2 panel_max( panel_min.x + panel_size.x, panel_min.y + panel_size.y );
		ImDrawList* const draw = ImGui::GetWindowDrawList( );
		if ( g_gui_demo_style ) {
			draw->AddRectFilled( panel_min, panel_max, IM_COL32( 76, 88, 68, 255 ) );
			draw->AddRectFilled( panel_min, ImVec2( panel_max.x, panel_min.y + 1.f ), IM_COL32( 128, 128, 128, 255 ) );
			draw->AddRectFilled( panel_min, ImVec2( panel_min.x + 1.f, panel_max.y ), IM_COL32( 128, 128, 128, 255 ) );
			draw->AddRectFilled( ImVec2( panel_min.x, panel_max.y - 1.f ), panel_max, IM_COL32( 40, 46, 34, 255 ) );
			draw->AddRectFilled( ImVec2( panel_max.x - 1.f, panel_min.y ), panel_max, IM_COL32( 40, 46, 34, 255 ) );
		}

		ImGui::Text( "players (%d)", static_cast< int >( players.size( ) ) );
		ImGui::Separator( );
		ImGui::BeginChild( "##player list rows", ImVec2( 0.f, ImMax( 92.f, ImGui::GetContentRegionAvail( ).y - 132.f ) ), false,
		                   ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar, false );
		ImDrawList* const rows_draw = ImGui::GetWindowDrawList( );
		for ( const menu_player_t& player : players ) {
			const int index = player.m_index;
			if ( index < 0 || index >= IM_ARRAYSIZE( g_player_list ) )
				continue;
			std::string name = player.m_name.substr( 0, 28 );
			if ( player.m_bot ) name = "BOT  " + name;
			if ( player.m_local ) name += "  (you)";
			const bool is_selected = selected_player == index;
			ImGui::PushID( index );
			const ImVec2 row_min = ImGui::GetCursorScreenPos( );
			const float row_width = ImMax( 1.f, ImGui::GetContentRegionAvail( ).x - 19.f );
			const float row_height = 29.f;
			ImGui::InvisibleButton( "##player row", ImVec2( row_width, row_height ) );
			if ( ImGui::IsItemClicked( ) ) selected_player = index;
			const ImVec2 row_max( row_min.x + row_width, row_min.y + row_height );
			rows_draw->AddRectFilled( ImVec2( row_min.x + 1.f, row_min.y + 1.f ), ImVec2( row_max.x - 1.f, row_max.y - 1.f ),
			                          is_selected ? IM_COL32( 90, 106, 80, 255 ) : IM_COL32( 62, 70, 55, 255 ) );
			rows_draw->AddRectFilled( row_min, ImVec2( row_max.x, row_min.y + 1.f ), IM_COL32( 128, 128, 128, 255 ) );
			rows_draw->AddRectFilled( row_min, ImVec2( row_min.x + 1.f, row_max.y ), IM_COL32( 128, 128, 128, 255 ) );
			rows_draw->AddRectFilled( ImVec2( row_min.x, row_max.y - 1.f ), row_max, IM_COL32( 40, 46, 34, 255 ) );
			rows_draw->AddRectFilled( ImVec2( row_max.x - 1.f, row_min.y ), row_max, IM_COL32( 40, 46, 34, 255 ) );
			const ImU32 name_color = is_selected ? IM_COL32( 196, 181, 80, 255 ) : IM_COL32( 255, 255, 255, 255 );
			const ImVec2 text_pos( row_min.x + 8.f, row_min.y + ( row_height - ImGui::GetTextLineHeight( ) ) * 0.5f );
			rows_draw->AddText( ImVec2( text_pos.x + 1.f, text_pos.y + 1.f ), IM_COL32( 0, 0, 0, 255 ), name.c_str( ) );
			rows_draw->AddText( text_pos, name_color, name.c_str( ) );
			const char* team_text = player.m_team == 2 ? "T" : player.m_team == 3 ? "CT" : "-";
			const ImVec2 team_size = ImGui::CalcTextSize( team_text );
			const ImVec2 team_pos( row_max.x - team_size.x - 10.f, text_pos.y );
			const ImU32 team_color = player.m_team == 2 ? IM_COL32( 235, 191, 84, 255 )
			                           : player.m_team == 3 ? IM_COL32( 92, 140, 218, 255 )
			                                               : IM_COL32( 160, 170, 149, 255 );
			rows_draw->AddText( team_pos, team_color, team_text );
			ImGui::Dummy( ImVec2( 1.f, 4.f ) );
			ImGui::PopID( );
			shown++;
		}
		if ( shown == 0 ) ImGui::TextDisabled( "no players" );
		player_list_scrollbar( );
		ImGui::EndChild( );

		const auto selected = std::find_if( players.begin( ), players.end( ), [ & ]( const menu_player_t& p ) {
			return p.m_index == selected_player && p.m_index >= 0 && p.m_index < IM_ARRAYSIZE( g_player_list );
		} );
		if ( selected != players.end( ) ) {
			const int index = selected->m_index;
			auto& entry = g_player_list[ index ];
			ImGui::PushID( "selected player detail" );
			ImGui::BeginChild( "##selected player detail", ImVec2( 0.f, 112.f ), false,
			                   ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse, false );
			const ImVec2 detail_min = ImGui::GetWindowPos( );
			const ImVec2 detail_size = ImGui::GetWindowSize( );
			const ImVec2 detail_max( detail_min.x + detail_size.x, detail_min.y + detail_size.y );
			ImDrawList* const detail_draw = ImGui::GetWindowDrawList( );
			detail_draw->AddRectFilled( ImVec2( detail_min.x + 1.f, detail_min.y + 1.f ), ImVec2( detail_max.x - 1.f, detail_max.y - 1.f ),
			                            IM_COL32( 62, 70, 55, 255 ) );
			detail_draw->AddRectFilled( detail_min, ImVec2( detail_max.x, detail_min.y + 1.f ), IM_COL32( 0, 0, 0, 255 ) );
			detail_draw->AddRectFilled( detail_min, ImVec2( detail_min.x + 1.f, detail_max.y ), IM_COL32( 0, 0, 0, 255 ) );
			detail_draw->AddRectFilled( ImVec2( detail_min.x, detail_max.y - 1.f ), detail_max, IM_COL32( 40, 46, 34, 255 ) );
			detail_draw->AddRectFilled( ImVec2( detail_max.x - 1.f, detail_min.y ), detail_max, IM_COL32( 128, 128, 128, 255 ) );
			ImGui::Text( "%s", selected->m_name.c_str( ) );
			ImGui::SameLine( );
			ImGui::TextDisabled( "%s%s%s", selected->m_team == 2 ? "T" : selected->m_team == 3 ? "CT" : "no team",
			                     selected->m_bot ? "  / bot" : "", selected->m_local ? "  / local player" : "" );
			ImGui::TextDisabled( "custom name (blank = original)" );
			ImGui::SetNextItemWidth( -1.f );
			if ( ImGui::InputTextWithHint( "##custom name", selected->m_bot ? "bot name (not saved)" : "custom name", entry.m_name,
			                               sizeof( entry.m_name ) ) )
				player_list_save( *selected );
			ImGui::EndChild( );
			ImGui::PopID( );
		}
	}
	ImGui::EndChild( );
}

/* 0 down, 1 up, 2 delete: glyphs sit at different heights in the font, so draw them */
static bool icon_button( const char* id, const int icon, const float height )
{
	const bool pressed = ImGui::Button( id, ImVec2( 16.f, height ) );
	if ( ImGui::IsSearchHidden( ) )
		return false;
	const ImVec2 min = ImGui::GetItemRectMin( ), max = ImGui::GetItemRectMax( );
	const float cx = ImFloor( ( min.x + max.x ) * 0.5f ) + 0.5f, cy = ImFloor( ( min.y + max.y ) * 0.5f ) + 0.5f;
	const ImU32 color = ImGui::GetColorU32( ImGuiCol_Text );
	ImDrawList* draw  = ImGui::GetWindowDrawList( );

	if ( icon == 2 ) {
		/* close-small svg: 24 box, arms +-4.32 from center, stroke 2, square ends */
		const float s = height / 24.f, arm = 4.32f * s;
		draw->AddLine( ImVec2( cx - arm, cy - arm ), ImVec2( cx + arm, cy + arm ), color, 2.f * s );
		draw->AddLine( ImVec2( cx + arm, cy - arm ), ImVec2( cx - arm, cy + arm ), color, 2.f * s );
	}
	else {
		const float tip = icon == 0 ? 2.f : -2.f;
		draw->AddLine( ImVec2( cx - 3.f, cy - tip ), ImVec2( cx, cy + tip ), color );
		draw->AddLine( ImVec2( cx, cy + tip ), ImVec2( cx + 3.f, cy - tip ), color );
	}
	return pressed;
}

/* fpsoverlay MenuEntryList 1:1 (custom names cycle lists): a box + x per row, "+ add" under them while room is
   left. custom InputText only narrows inside a table cell (cvars_page numbers) */
void name_entry_list( const char* id, const std::uint32_t rows_var, const std::uint32_t count_var, const char* add_label )
{
	constexpr float k_frame = 17.f, k_input_lift = 10.f, k_remove = 16.f;
	auto& rows  = GET_VARIABLE( rows_var, std::vector< std::string > );
	int& count  = GET_VARIABLE( count_var, int );
	count       = std::clamp( count, 0, ( std::min )( n_names::kMaxNames, static_cast< int >( rows.size( ) ) ) );

	static std::unordered_map< ImGuiID, std::array< std::array< char, 64 >, n_names::kMaxNames > > s_buffers;
	ImGui::PushID( id );
	auto& buffers = s_buffers[ ImGui::GetID( "##buffers" ) ];

	int remove = -1;
	if ( count > 0 ) {
		ImGui::PushStyleVar( ImGuiStyleVar_CellPadding, ImVec2( ImGui::GetStyle( ).CellPadding.x, 0.f ) );
		const bool open = ImGui::BeginTable( "##rows", 2 );
		ImGui::PopStyleVar( );
		if ( open ) {
			ImGui::TableSetupColumn( "##text", ImGuiTableColumnFlags_WidthStretch );
			ImGui::TableSetupColumn( "##x", ImGuiTableColumnFlags_WidthFixed, k_remove + 4.f );
			for ( int i = 0; i < count; ++i ) {
				ImGui::PushID( i );
				ImGui::TableNextRow( ImGuiTableRowFlags_None, k_frame + 4.f );
				ImGui::TableNextColumn( );
				ImGui::SetCursorPosY( ImGui::GetCursorPosY( ) - k_input_lift );
				text_buffer_sync( "##entry", rows[ i ], buffers[ i ].data( ), buffers[ i ].size( ) );
				ImGui::TableNextColumn( );
				ImGui::SetCursorPosY( ImGui::GetCursorPosY( ) + 2.f );
				if ( icon_button( "##delete", 2, k_frame - 4.f ) )
					remove = i;
				ImGui::PopID( );
			}
			ImGui::EndTable( );
		}
	}

	/* buffers re-sync from rows next frame (text_buffer_sync), no shuffle needed */
	if ( remove >= 0 ) {
		rows.erase( rows.begin( ) + remove );
		rows.emplace_back( );
		--count;
	}
	if ( count < n_names::kMaxNames && count < static_cast< int >( rows.size( ) ) && ImGui::Button( add_label, ImVec2( -1.f, 15.f ) ) )
		rows[ count++ ].clear( );
	ImGui::PopID( );
}

void n_menu::impl_t::cvars_page( )
{
	static char input[ 512 ] = { };
	static std::vector< std::array< char, 256 > > rows;
	static std::string synced = "\x01";
	auto& list_var            = GET_VARIABLE( g_variables.m_cvar_list, std::string );

	const auto push_row = []( const std::string& command ) {
		auto& row = rows.emplace_back( );
		strncpy_s( row.data( ), row.size( ), command.c_str( ), _TRUNCATE );
	};

	if ( list_var != synced ) {
		rows.clear( );
		for ( const auto& command : n_misc::split_cvars( list_var, '\n' ) )
			push_row( command );
		synced = list_var;
	}

	/* custom InputText spans to WorkRect.Max.x, only a table cell narrows it; it also pushes itself 10 px down, frame 17 tall.
	   button frame = bb + 2 px each side */
	constexpr float k_button = 16.f, k_gap = 7.f, k_side = k_button * 3.f + k_gap * 2.f + 4.f, k_frame = 17.f, k_input_lift = 10.f;
	const float spacing = ImGui::GetStyle( ).WindowPadding.x;

	const auto begin_row_table = [ & ]( const char* id ) {
		ImGui::PushStyleVar( ImGuiStyleVar_CellPadding, ImVec2( ImGui::GetStyle( ).CellPadding.x, 0.f ) );
		const bool open = ImGui::BeginTable( id, 2 );
		ImGui::PopStyleVar( );
		if ( !open )
			return false;
		ImGui::TableSetupColumn( "##text", ImGuiTableColumnFlags_WidthStretch );
		ImGui::TableSetupColumn( "##side", ImGuiTableColumnFlags_WidthFixed, k_side );
		return true;
	};
	const auto next_row = [ & ]( const float height ) {
		ImGui::TableNextRow( ImGuiTableRowFlags_None, height );
		ImGui::TableNextColumn( );
		ImGui::SetCursorPosY( ImGui::GetCursorPosY( ) - k_input_lift );
	};
	const auto side_column = [ ]( ) {
		ImGui::TableNextColumn( );
		ImGui::SetCursorPosY( ImGui::GetCursorPosY( ) + 2.f );
	};
	bool changed = false, execute = false;

	if ( ImGui::BeginChild( "cvars", ImVec2( 0.f, -menu_bottom_band_height ), true, 0, true ) ) {
		const float top = ImGui::GetCursorPosY( );

		if ( begin_row_table( "##cvar add" ) ) {
			next_row( k_frame );
			const bool enter = ImGui::InputTextWithHint( "##cvar input", "sensitivity 1; noclip; mp_roundtime 999", input, sizeof( input ),
			                                             ImGuiInputTextFlags_EnterReturnsTrue );
			if ( enter )
				ImGui::SetKeyboardFocusHere( -1 );

			side_column( );
			const bool add = ImGui::Button( "add", ImVec2( -1.f, k_frame - 4.f ) );
			ImGui::EndTable( );

			if ( enter || add ) {
				for ( const auto& command : n_misc::split_cvars( input, ';' ) )
					push_row( command );
				input[ 0 ] = '\0';
				changed    = true;
			}
		}

		const float line_y = top + k_frame + spacing;
		ImGui::SetCursorPosY( line_y );
		const ImVec2 line = ImGui::GetCursorScreenPos( );
		ImGui::GetWindowDrawList( )->AddLine( line, ImVec2( line.x + ImGui::GetContentRegionAvail( ).x, line.y ),
		                                      ImGui::GetColorU32( ImGuiCol_Separator ) );
		ImGui::SetCursorPosY( line_y + 1.f + spacing );

		/* bottom = execute: standard 15 px button, frame 19 */
		if ( ImGui::BeginChild( "##cvar rows", ImVec2( 0.f, -( 15.f + 4.f + spacing ) ), false, 0, false ) ) {
			const int count = static_cast< int >( rows.size( ) );
			int move_from = -1, move_to = -1, remove = -1;

			if ( !count )
				ImGui::TextDisabled( "no commands, run top to bottom on map load / server join" );
			else if ( begin_row_table( "##cvar list" ) ) {
				for ( int i = 0; i < count; i++ ) {
					ImGui::PushID( i );
					next_row( k_frame + spacing );
					changed |= ImGui::InputText( "##command", rows[ i ].data( ), rows[ i ].size( ) );

					side_column( );
					ImGui::BeginDisabled( i == count - 1 );
					if ( icon_button( "##down", 0, k_frame - 4.f ) )
						move_from = i, move_to = i + 1;
					ImGui::EndDisabled( );
					ImGui::SameLine( 0.f, k_gap );
					ImGui::BeginDisabled( i == 0 );
					if ( icon_button( "##up", 1, k_frame - 4.f ) )
						move_from = i, move_to = i - 1;
					ImGui::EndDisabled( );
					ImGui::SameLine( 0.f, k_gap );
					if ( icon_button( "##delete", 2, k_frame - 4.f ) )
						remove = i;
					ImGui::PopID( );
				}
				ImGui::EndTable( );
			}

			if ( move_from >= 0 ) {
				std::swap( rows[ move_from ], rows[ move_to ] );
				changed = true;
			}
			if ( remove >= 0 ) {
				rows.erase( rows.begin( ) + remove );
				changed = true;
			}
		}
		ImGui::EndChild( );

		ImGui::SetCursorScreenPos( ImVec2( ImGui::GetCursorScreenPos( ).x, ImGui::GetItemRectMax( ).y + spacing + 2.f ) );
		ImGui::BeginDisabled( rows.empty( ) );
		execute = ImGui::Button( "execute", ImVec2( -1.f, 15.f ) );
		ImGui::EndDisabled( );
	}
	ImGui::EndChild( );

	if ( changed ) {
		std::string joined;
		for ( const auto& row : rows ) {
			if ( !joined.empty( ) )
				joined += '\n';
			joined += row.data( );
		}
		list_var = synced = joined;
	}

	if ( execute )
		n_misc::exec_cvars( );
}

/* both csgo app ids, one list, vac hidden while insecure ( server_browser.cpp ); double click or join = connect on the
   main thread */
void n_menu::impl_t::servers_page( )
{
	using n_server_browser::server_t;

	static std::vector< server_t > servers;
	static n_server_browser::status_t status;
	static unsigned generation = 0;
	static std::vector< int > rows;
	static ImGuiTextFilter filter;
	static bool cybershoke_only = false, hide_full = false, asked = false, stale = false;
	static int hidden = 0;
	static std::string selected;
	static double copied_at = -1.0;

	if ( !asked ) {
		asked = true;
		g_server_browser.refresh( );
	}

	/* a running refresh bumps the list per reply: copy 4x a second, not every frame. stale survives a clipped child */
	const double now = ImGui::GetTime( );
	if ( ( !status.m_refreshing || now - copied_at > 0.25 ) && g_server_browser.snapshot( servers, status, generation ) ) {
		copied_at = now;
		stale     = true;
	}

	/* same row as cvars_page: custom InputText only narrows inside a table cell, pushes itself 10 px down */
	constexpr float k_frame = 17.f, k_input_lift = 10.f, k_side = 66.f;
	const float spacing = ImGui::GetStyle( ).WindowPadding.x;
	bool join           = false;

	if ( ImGui::BeginChild( "servers", ImVec2( 0.f, -menu_bottom_band_height ), true, 0, true ) ) {
		const float top = ImGui::GetCursorPosY( );

		ImGui::PushStyleVar( ImGuiStyleVar_CellPadding, ImVec2( ImGui::GetStyle( ).CellPadding.x, 0.f ) );
		const bool open = ImGui::BeginTable( "##server search", 2 );
		ImGui::PopStyleVar( );
		if ( open ) {
			ImGui::TableSetupColumn( "##text", ImGuiTableColumnFlags_WidthStretch );
			ImGui::TableSetupColumn( "##side", ImGuiTableColumnFlags_WidthFixed, k_side );
			ImGui::TableNextRow( ImGuiTableRowFlags_None, k_frame );
			ImGui::TableNextColumn( );
			ImGui::SetCursorPosY( ImGui::GetCursorPosY( ) - k_input_lift );
			if ( ImGui::InputTextWithHint( "##server filter", "filter name / map", filter.InputBuf, IM_ARRAYSIZE( filter.InputBuf ) ) ) {
				filter.Build( );
				stale = true;
			}
			ImGui::TableNextColumn( );
			ImGui::SetCursorPosY( ImGui::GetCursorPosY( ) + 2.f );
			if ( ImGui::Button( "refresh", ImVec2( -1.f, k_frame - 4.f ) ) )
				g_server_browser.refresh( );
			ImGui::EndTable( );
		}

		const float line_y = top + k_frame + spacing;
		ImGui::SetCursorPosY( line_y );
		const ImVec2 line = ImGui::GetCursorScreenPos( );
		ImGui::GetWindowDrawList( )->AddLine( line, ImVec2( line.x + ImGui::GetContentRegionAvail( ).x, line.y ),
		                                      ImGui::GetColorU32( ImGuiCol_Separator ) );
		ImGui::SetCursorPosY( line_y + 1.f + spacing );

		stale |= menu_widgets::checkbox( "cybershoke only", &cybershoke_only );
		ImGui::SameLine( 0.f, 12.f );
		stale |= menu_widgets::checkbox( "hide full", &hide_full );

		if ( stale ) {
			stale = false;
			rows.clear( );
			hidden = 0;
			bool kept = false;
			for ( int i = 0; i < static_cast< int >( servers.size( ) ); i++ ) {
				const server_t& server = servers[ i ];
				/* one string: a "-word" exclude must hit name and map together */
				if ( ( cybershoke_only && !server.m_cybershoke ) || !filter.PassFilter( ( server.m_name + ' ' + server.m_map ).c_str( ) ) )
					continue;
				/* full = no free slot for a human: bots give theirs up */
				if ( hide_full && server.m_max_players > 0 && server.m_players - server.m_bots >= server.m_max_players )
					continue;
				if ( server.m_secure && !status.m_secure_allowed ) {
					hidden++;
					continue;
				}
				rows.push_back( i );
				kept |= server.m_address == selected;
			}
			if ( !kept )
				selected.clear( ); /* join must never hit a row the list doesn't show */

			const auto humans = []( const server_t& server ) { return ImMax( server.m_players - server.m_bots, 0 ); };
			std::sort( rows.begin( ), rows.end( ), [ & ]( const int a, const int b ) {
				const server_t &l = servers[ a ], &r = servers[ b ];
				if ( humans( l ) != humans( r ) )
					return humans( l ) > humans( r );
				if ( l.m_ping != r.m_ping )
					return l.m_ping < r.m_ping;
				return l.m_name < r.m_name;
			} );
		}

		if ( status.m_no_steam )
			ImGui::TextDisabled( "steam server list unavailable" );
		else
			ImGui::TextDisabled( "%s", std::format( "{} servers{}{}", rows.size( ), status.m_refreshing ? "   searching..." : "",
			                                        status.m_secure_allowed ? std::string( ) : std::format( "   {} vac hidden ( insecure )", hidden ) )
			                                   .c_str( ) );

		/* no ScrollY table: its inner child is a fork BeginChild = name drawn as a title. headers sit above a plain
		   scroll child; both tables leave the scrollbar's width free so they line up with or without it */
		constexpr float k_scrollbar = 12.f; /* menu-wide 8 = 2 px grab after the fork's 3 px inset, unseen on a long list */
		const float map_width = ImGui::CalcTextSize( "de_mirage_xxxx" ).x, players_width = ImGui::CalcTextSize( "players" ).x + 8.f,
		            ping_width = ImGui::CalcTextSize( "ping" ).x + 8.f;
		const auto setup_columns = [ & ]( ) {
			ImGui::TableSetupColumn( "name", ImGuiTableColumnFlags_WidthStretch );
			ImGui::TableSetupColumn( "map", ImGuiTableColumnFlags_WidthFixed, map_width );
			ImGui::TableSetupColumn( "players", ImGuiTableColumnFlags_WidthFixed, players_width );
			ImGui::TableSetupColumn( "ping", ImGuiTableColumnFlags_WidthFixed, ping_width );
		};

		if ( ImGui::BeginTable( "##server head", 4, ImGuiTableFlags_SizingFixedFit, ImVec2( ImGui::GetContentRegionAvail( ).x - k_scrollbar, 0.f ) ) ) {
			setup_columns( );
			ImGui::TableNextRow( );
			for ( int column = 0; column < 4; column++ ) {
				ImGui::TableSetColumnIndex( column );
				ImGui::Label( "%s", ImGui::TableGetColumnName( column ) );
			}
			ImGui::EndTable( );
		}

		/* bottom = join: standard 15 px button, frame 19 ( cvars_page execute ). scrollbar style is read inside Begin, pop right after */
		ImGui::PushStyleVar( ImGuiStyleVar_ScrollbarSize, k_scrollbar );
		ImGui::PushStyleVar( ImGuiStyleVar_GrabMinSize, 20.f );
		const bool rows_open = ImGui::BeginChild( "##server rows", ImVec2( 0.f, -( 15.f + 4.f + spacing ) ), false, 0, false );
		ImGui::PopStyleVar( 2 );
		if ( rows_open ) {
			if ( rows.empty( ) )
				ImGui::TextDisabled( status.m_refreshing ? "searching..." : "no servers" );
			else if ( ImGui::BeginTable( "##server list", 4, ImGuiTableFlags_SizingFixedFit, ImVec2( ImGui::GetWindowWidth( ) - k_scrollbar, 0.f ) ) ) {
				setup_columns( );

				ImGuiListClipper clipper;
				clipper.Begin( static_cast< int >( rows.size( ) ) );
				while ( clipper.Step( ) ) {
					for ( int row = clipper.DisplayStart; row < clipper.DisplayEnd; row++ ) {
						const server_t& server = servers[ rows[ row ] ];

						/* hostname is the imgui label: defuse "##", id = address ( stable across re-sorts, the fork's
						   Selectable keeps 2 never-freed animation slots per id ) */
						std::string label = server.m_password ? "(pw) " + server.m_name : server.m_name;
						for ( std::size_t at; ( at = label.find( "##" ) ) != std::string::npos; )
							label.replace( at, 2, "# " );
						label += "###" + server.m_address;

						ImGui::TableNextRow( );
						ImGui::TableNextColumn( );
						/* double click joins only the row the first click picked: the list re-sorts under the cursor while it loads */
						const bool was_selected = selected == server.m_address;
						if ( ImGui::Selectable( label.c_str( ), was_selected, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick ) ) {
							join |= was_selected && ImGui::IsMouseDoubleClicked( ImGuiMouseButton_Left );
							selected = server.m_address;
						}

						ImGui::TableNextColumn( );
						ImGui::TextUnformatted( server.m_map.c_str( ) );
						ImGui::TableNextColumn( );
						ImGui::Text( "%d/%d", ImMax( server.m_players - server.m_bots, 0 ), server.m_max_players );
						ImGui::TableNextColumn( );
						ImGui::Text( "%d", server.m_ping );
					}
				}
				ImGui::EndTable( );
			}
		}
		ImGui::EndChild( );

		ImGui::SetCursorScreenPos( ImVec2( ImGui::GetCursorScreenPos( ).x, ImGui::GetItemRectMax( ).y + spacing + 2.f ) );
		ImGui::BeginDisabled( selected.empty( ) );
		join |= ImGui::Button( "join", ImVec2( -1.f, 15.f ) );
		ImGui::EndDisabled( );
	}
	ImGui::EndChild( );

	if ( join && !selected.empty( ) )
		g_server_browser.join( selected );
}

void n_menu::impl_t::tab_aimbot( )
{
	static const std::vector< const char* > k_aim_hitbox_names = { "head", "neck", "chest", "stomach" };
	menu_columns_begin( );
	if ( menu_group_begin( "aimbot" ) ) {
		menu_widgets::checkbox( "enable aimbot", &GET_VARIABLE( g_variables.m_aimbot_enable, bool ) );
		menu_widgets::keybind( "aimbot key", &GET_VARIABLE( g_variables.m_aimbot_key, key_bind_t ) );
		menu_widgets::checkbox( "silent aim", &GET_VARIABLE( g_variables.m_aimbot_silent, bool ) );
		menu_widgets::checkbox( "Auto Knife", &GET_VARIABLE( g_variables.m_auto_knife, bool ) );
		if ( GET_VARIABLE( g_variables.m_auto_knife, bool ) ) {
			menu_widgets::keybind( "Auto Knife key", &GET_VARIABLE( g_variables.m_auto_knife_key, key_bind_t ) );
			static const std::vector< const char* > knife_types = { "backstab", "stab" };
			menu_widgets::multiselect( "attack types##auto knife", GET_VARIABLE( g_variables.m_auto_knife_types, std::vector< bool > ), knife_types, 2 );
			menu_widgets::slider_float( "fov##auto knife", &GET_VARIABLE( g_variables.m_auto_knife_fov, float ), 0.f, 180.f, "%.1f deg" );
		}
		auto& selected = GET_VARIABLE( g_variables.m_aimbot_weapon_settings, int );
		selected       = ImClamp( selected, 0, 7 );
		menu_widgets::combo( "weapon settings##aimbot", &selected, "general\0pistols\0heavy pistols\0rifles\0smg\0sniper\0scout\0heavy\0" );
		if ( selected == 0 ) {
			menu_widgets::slider_float( "fov##aimbot", &GET_VARIABLE( g_variables.m_aimbot_fov, float ), 0.5f, 180.f, "%.1f deg" );
			menu_widgets::slider_float( "smooth##aimbot", &GET_VARIABLE( g_variables.m_aimbot_smooth, float ), 1.f, 30.f, "%.1f" );
			auto& hb = GET_VARIABLE( g_variables.m_aimbot_hitboxes, std::vector< bool > );
			std::vector< bool > hb_shown( hb.begin( ), hb.begin( ) + 4 );
			if ( menu_widgets::multiselect( "hitboxes##aimbot", hb_shown, k_aim_hitbox_names, 4 ) )
				for ( int s = 0; s < 4; ++s )
					hb[ s ] = hb_shown[ s ];
<<<<<<< HEAD
			// unified bodypart selector for aimbot
			{
				static const char* bp_names[ ] = { "head", "neck", "spine", "pelvis", "chest", "stomach", "left arm", "right arm", "left leg", "right leg", "left foot", "right foot", "left hand", "right hand" };
				int bp_sel = GET_VARIABLE( g_variables.m_bodypart_selector, int );
				int bp_mask = 0;
				for ( int i = 0; i < 14; ++i ) bp_mask |= GET_VARIABLE( g_variables.m_bodyparts, std::vector< bool > )[ i ] ? ( 1 << i ) : 0;
				gui_bodypart_selector( "aimbot_bodypart", ImGui::GetCursorPosX( ), ImGui::GetCursorPosY( ), 200.f, &bp_sel, &bp_mask, bp_names, 14 );
				GET_VARIABLE( g_variables.m_bodypart_selector, int ) = bp_sel;
				for ( int i = 0; i < 14; ++i ) GET_VARIABLE( g_variables.m_bodyparts, std::vector< bool > )[ i ] = ( bp_mask & ( 1 << i ) ) != 0;
				ImGui::Dummy( ImVec2( 0.f, 4.f ) );
			}

=======
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
			menu_widgets::checkbox( "recoil control (rcs)", &GET_VARIABLE( g_variables.m_aimbot_rcs, bool ) );
			if ( GET_VARIABLE( g_variables.m_aimbot_rcs, bool ) )
				menu_widgets::slider_float( "rcs scale", &GET_VARIABLE( g_variables.m_aimbot_rcs_scale, float ), 0.f, 2.f, "%.2f" );
		} else {
			const int c         = selected - 1;
			auto& overrides     = GET_VARIABLE( g_variables.m_aimbot_class_override, std::vector< bool > );
			bool override_on    = overrides[ c ];
			if ( menu_widgets::checkbox( "override general##aimbot class", &override_on ) )
				overrides[ c ] = override_on;
			if ( override_on ) {
				menu_widgets::slider_float( "fov##aimbot class", &GET_VARIABLE( g_variables.m_aimbot_class_fov, std::vector< float > )[ c ], 0.5f, 180.f, "%.1f deg" );
				menu_widgets::slider_float( "smooth##aimbot class", &GET_VARIABLE( g_variables.m_aimbot_class_smooth, std::vector< float > )[ c ], 1.f, 30.f, "%.1f" );
				auto& hb = GET_VARIABLE( g_variables.m_aimbot_class_hitboxes, std::vector< bool > );
				std::vector< bool > hb_shown( hb.begin( ) + c * 7, hb.begin( ) + c * 7 + 4 );
				if ( menu_widgets::multiselect( "hitboxes##aimbot class", hb_shown, k_aim_hitbox_names, 4 ) )
					for ( int s = 0; s < 4; ++s )
						hb[ c * 7 + s ] = hb_shown[ s ];
				menu_widgets::slider_float( "rcs scale##aimbot class", &GET_VARIABLE( g_variables.m_aimbot_class_rcs_scale, std::vector< float > )[ c ], 0.f, 2.f,
				                    "%.2f" );
			}
		}
		menu_widgets::checkbox( "nospread (seed)", &GET_VARIABLE( g_variables.m_aimbot_nospread, bool ) );
		menu_widgets::checkbox( "auto shoot", &GET_VARIABLE( g_variables.m_aimbot_autoshoot, bool ) );
		menu_widgets::checkbox( "auto scope", &GET_VARIABLE( g_variables.m_aimbot_autoscope, bool ) );
		menu_widgets::checkbox( "visibility check", &GET_VARIABLE( g_variables.m_aimbot_vis_check, bool ) );
		menu_widgets::checkbox( "autowall", &GET_VARIABLE( g_variables.m_aimbot_autowall, bool ) );
		if ( GET_VARIABLE( g_variables.m_aimbot_autowall, bool ) ) {
			ImGui::OptionPopup(
				"autowall settings", [ & ]( ) { menu_widgets::slider_int( "min damage", &GET_VARIABLE( g_variables.m_aimbot_min_damage, int ), 1, 100 ); },
				ImVec2( 220.f, -1.f ) );
		}
		menu_widgets::checkbox( "target teammates", &GET_VARIABLE( g_variables.m_aimbot_teammates, bool ) );
		menu_widgets::checkbox( "draw fov", &GET_VARIABLE( g_variables.m_aimbot_draw_fov, bool ) );
		if ( GET_VARIABLE( g_variables.m_aimbot_draw_fov, bool ) ) {
			ImGui::SameLine( );
			menu_widgets::color( "##aimbot fov color", &GET_VARIABLE( g_variables.m_aimbot_fov_color, c_color ), color_picker_alpha_flags );
		}
	}
	menu_group_end( );
	menu_columns_next( );
	if ( menu_group_begin( "triggerbot" ) ) {
		menu_widgets::checkbox( "enable triggerbot", &GET_VARIABLE( g_variables.m_triggerbot_enable, bool ) );
		menu_widgets::keybind( "triggerbot key", &GET_VARIABLE( g_variables.m_triggerbot_key, key_bind_t ) );
		menu_widgets::slider_int( "delay##triggerbot", &GET_VARIABLE( g_variables.m_triggerbot_delay_ms, int ), 0, 500, "%d ms" );
		menu_widgets::checkbox( "target teammates##triggerbot", &GET_VARIABLE( g_variables.m_triggerbot_teammates, bool ) );
	}
	menu_group_end( );
<<<<<<< HEAD
=======
	if ( menu_group_begin( "grenade aimbot" ) ) {
		menu_widgets::checkbox( "grenade aimbot", &GET_VARIABLE( g_variables.m_grenade_aim, bool ) );
		menu_widgets::keybind( "grenade aim key", &GET_VARIABLE( g_variables.m_grenade_aim_key, key_bind_t ) );

		const std::vector< const char* > grenade_labels = { "flashbang", "he grenade", "smoke", "molotov", "decoy" };
		auto& grenade_types                             = GET_VARIABLE( g_variables.m_grenade_aim_types, std::vector< bool > );
		menu_widgets::multiselect( "grenades##grenade aim", grenade_types, grenade_labels, static_cast< int >( grenade_types.size( ) ) );
		menu_widgets::slider_float( "grenade fov", &GET_VARIABLE( g_variables.m_grenade_aim_fov, float ), 1.f, 180.f, "%.0f" );
		menu_widgets::combo( "arc##grenade aim", &GET_VARIABLE( g_variables.m_grenade_aim_arc, int ), "auto\0low\0lob\0" );
		menu_widgets::checkbox( "wall bounce##grenade aim", &GET_VARIABLE( g_variables.m_grenade_aim_bounce, bool ) );
		menu_widgets::checkbox( "silent##grenade aim", &GET_VARIABLE( g_variables.m_grenade_aim_silent, bool ) );
		menu_widgets::checkbox( "auto throw##grenade aim", &GET_VARIABLE( g_variables.m_grenade_aim_auto_throw, bool ) );
		menu_widgets::checkbox( "draw path##grenade aim", &GET_VARIABLE( g_variables.m_grenade_aim_draw, bool ) );
		if ( GET_VARIABLE( g_variables.m_grenade_aim_draw, bool ) )
			ImGui::OptionPopup(
				"grenade aim path settings",
				[ & ]( ) {
					menu_widgets::color( "path##grenade aim color", &GET_VARIABLE( g_variables.m_grenade_aim_color, c_color ), color_picker_alpha_flags );
				},
				ImVec2( 220.f, -1.f ) );
	}
	menu_group_end( );
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
	menu_columns_end( );
}

void n_menu::impl_t::tab_misc( )
{
	if ( this->m_subtab == 1 ) {
		this->player_list_page( );
		return;
	}
	if ( this->m_subtab == 2 ) {
		this->cvars_page( );
		return;
	}
	if ( this->m_subtab == 3 ) {
		this->servers_page( );
		return;
	}

	menu_columns_begin( );

	if ( menu_group_begin( "overlays" ) ) {
		menu_widgets::checkbox( "watermark", &GET_VARIABLE( g_variables.m_watermark, bool ) );
		if ( GET_VARIABLE( g_variables.m_watermark, bool ) ) {
			ImGui::OptionPopup(
				"watermark settings",
				[]( ) {
					static const std::vector<const char*> fields = { "user", "tickrate", "fps", "time" };
					auto& selected = GET_VARIABLE( g_variables.m_watermark_fields, std::vector<bool> );
					if ( selected.size( ) != fields.size( ) )
						selected = { false, true, true, true };
					menu_widgets::multiselect( "show##watermark fields", selected, fields, static_cast<int>( fields.size( ) ) );
<<<<<<< HEAD

=======
					menu_widgets::checkbox( "animated title##watermark lumi", &GET_VARIABLE( g_variables.m_watermark_lumi_animated_title, bool ) );
					menu_widgets::checkbox( "gif next to watermark##watermark gif", &GET_VARIABLE( g_variables.m_watermark_gif, bool ) );
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
				},
				ImVec2( 220.f, -1.f ) );
		}

		menu_widgets::checkbox( "spectator list", &GET_VARIABLE( g_variables.m_spectators_list, bool ) );
		if ( GET_VARIABLE( g_variables.m_spectators_list, bool ) ) {
			ImGui::OptionPopup(
				"spectators settings",
				[]( ) {
					menu_widgets::checkbox( "show targets##interwebz", &GET_VARIABLE( g_variables.m_spectators_list_show_target, bool ) );
					menu_widgets::checkbox( "always show##interwebz", &GET_VARIABLE( g_variables.m_spectators_list_always_show, bool ) );
				},
				ImVec2( 220.f, -1.f ) );
		}

<<<<<<< HEAD
	/* media player: always on, always top right, lumi disabled, cover art + progress bar removed, background disabled, waveform + lyrics disabled */
	ImGui::Label( "media player keybinds" );
	menu_widgets::keybind( "previous song##media_previous", &GET_VARIABLE( g_variables.m_media_previous_key, key_bind_t ), false );
	menu_widgets::keybind( "pause / play##media_toggle", &GET_VARIABLE( g_variables.m_media_play_pause_key, key_bind_t ), false );
	menu_widgets::keybind( "next song##media_next", &GET_VARIABLE( g_variables.m_media_next_key, key_bind_t ), false );


	/* hit marker: rep style, always on; hit sound always plays via trick sound system */
=======
		menu_widgets::checkbox( "media player", &GET_VARIABLE( g_variables.m_media_player, bool ) );
		if ( GET_VARIABLE( g_variables.m_media_player, bool ) ) {
			ImGui::OptionPopup(
				"media player controls",
				[ ]( ) {
					menu_widgets::keybind( "previous song##media_previous", &GET_VARIABLE( g_variables.m_media_previous_key, key_bind_t ), false );
					menu_widgets::keybind( "pause / play##media_toggle", &GET_VARIABLE( g_variables.m_media_play_pause_key, key_bind_t ), false );
					menu_widgets::keybind( "next song##media_next", &GET_VARIABLE( g_variables.m_media_next_key, key_bind_t ), false );
				},
				ImVec2( 220.f, -1.f ) );
		}


		menu_widgets::checkbox( "hit marker", &GET_VARIABLE( g_variables.m_hit_marker, bool ) );


		menu_widgets::checkbox( "hit sound", &GET_VARIABLE( g_variables.m_hit_sound, bool ) );
		if ( GET_VARIABLE( g_variables.m_hit_sound, bool ) ) {
			ImGui::OptionPopup(
				"hit sound settings",
				[]( ) {
					/* id 2 money = money_collect_01.wav, never shipped in C:\rep-cs2\sounds ( silent ): hidden, stale id snaps to arena switch */
					static constexpr int k_ids[]       = { 0, 1, 3, 4, 5, 6, 7 };
					static const char* const k_names[] = { "arena switch", "button", "beep", "custom", "bell", "blip", "power switch" };
					int& type_var                      = GET_VARIABLE( g_variables.m_hit_sound_type, int );
					int shown                          = 0;
					for ( int i = 0; i < IM_ARRAYSIZE( k_ids ); i++ )
						if ( k_ids[ i ] == type_var )
							shown = i;
					menu_widgets::combo( "sound##hitsound", &shown, k_names, IM_ARRAYSIZE( k_names ) );
					type_var = k_ids[ shown ];

					if ( type_var == 4 ) {
						sound_file_combo( "sound file##hitsndpath", GET_VARIABLE( g_variables.m_hit_sound_custom, std::string ) );
					}

					menu_widgets::slider_float( "volume##hitsndvol", &GET_VARIABLE( g_variables.m_hit_sound_volume, float ), 0.f, 2.f, "%.2f" );
				},
				ImVec2( 220.f, -1.f ) );
		}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492


		/* where a player died. smoke / soul / bouncy balls / minecraft are our own particles ( balls only on your own kills ), fade = Mori vpcf.
		   ids 0 1 2 4 7 9 were csgo particles kill_on_death never spawned: hidden, a stale one snaps to smoke puff */
		menu_widgets::checkbox( "death particles", &GET_VARIABLE( g_variables.m_death_particles, bool ) );
		if ( GET_VARIABLE( g_variables.m_death_particles, bool ) ) {
			ImGui::OptionPopup(
				"death particles settings",
				[]( ) {
					static constexpr int k_ids[]           = { 3, 5, 6, 8, 10 };
					static const char* const k_names[]     = { "smoke puff", "soul", "bouncy balls", "minecraft", "fade (mori)" };
					int& type_var                          = GET_VARIABLE( g_variables.m_death_particles_type, int );
					int shown                              = 0;
					for ( int i = 0; i < IM_ARRAYSIZE( k_ids ); i++ )
						if ( k_ids[ i ] == type_var )
							shown = i;
					menu_widgets::combo( "effect##deathparticles", &shown, k_names, IM_ARRAYSIZE( k_names ) );
					type_var       = k_ids[ shown ];
					const int type = type_var;

					/* Mori kill effect: fade.vpcf tinted rgb, no alpha */
					if ( type == 10 ) {
						menu_widgets::color( "color##deathparticles", &GET_VARIABLE( g_variables.m_death_particles_color, c_color ), color_picker_no_alpha_flags );
						return;
					}

					if ( type == 8 )
						menu_widgets::combo( "drops##deathparticles", &GET_VARIABLE( g_variables.m_death_particles_mc_mode, int ),
						              "only x\0both x and xp\0only xp\0" );

					if ( type == 5 )
						menu_widgets::combo( "soul##deathparticles", &GET_VARIABLE( g_variables.m_death_particles_soul_style, int ),
						              "energy\0heavy electrical\0light electrical\0core\0explode\0" );

					if ( type != 3 && type != 8 ) {
						// color of the body part each particle comes from; color below = fallback when that part is off screen / behind a wall
						menu_widgets::checkbox( "model colors##deathparticles", &GET_VARIABLE( g_variables.m_death_particles_model_colors, bool ) );
						menu_widgets::checkbox( "multicolor##deathparticles", &GET_VARIABLE( g_variables.m_death_particles_multicolor, bool ) );
						c_color& dp_color = GET_VARIABLE( g_variables.m_death_particles_color, c_color );
						if ( !GET_VARIABLE( g_variables.m_death_particles_multicolor, bool ) )
							menu_widgets::color( "color##deathparticles", &dp_color, color_picker_alpha_flags );
						else {
							int dp_alpha = dp_color[ 3 ];
							if ( menu_widgets::slider_int( "alpha##deathparticles", &dp_alpha, 0, 255, "%d", ImGuiSliderFlags_AlwaysClamp ) )
								dp_color[ 3 ] = static_cast< std::uint8_t >( dp_alpha );
						}
					}
					if ( type == 5 ) {
						menu_widgets::checkbox( "glow##deathparticles", &GET_VARIABLE( g_variables.m_death_particles_glow, bool ) );
						menu_widgets::combo( "shape##deathparticles", &GET_VARIABLE( g_variables.m_death_particles_soul_shape, int ), n_particle_shape::k_names );
					}

					if ( type == 6 )
						menu_widgets::slider_int( "balls##deathparticles", &GET_VARIABLE( g_variables.m_death_particles_amount, int ), 5, 100, "%d",
						                  ImGuiSliderFlags_AlwaysClamp );
					else if ( type != 8 )
						menu_widgets::slider_int( "amount##deathparticles", &GET_VARIABLE( g_variables.m_death_particles_amount, int ), 1, 40,
						                  "%d per bone", ImGuiSliderFlags_AlwaysClamp );

					menu_widgets::slider_float( "size##deathparticles", &GET_VARIABLE( g_variables.m_death_particles_size, float ), 0.5f, type == 6 ? 4.f : 3.f,
						                    "%.1fx", ImGuiSliderFlags_AlwaysClamp );
					if ( type != 8 )
						menu_widgets::slider_float( "lifetime##deathparticles", &GET_VARIABLE( g_variables.m_death_particles_lifetime, float ), 1.f, 8.f,
						                    "%.1f s", ImGuiSliderFlags_AlwaysClamp );
					else if ( GET_VARIABLE( g_variables.m_death_particles_mc_mode, int ) != 0 )
						menu_widgets::slider_float( "xp stays##deathparticles", &GET_VARIABLE( g_variables.m_death_particles_mc_xp_time, float ), 1.f, 60.f,
						                    "%.0f s", ImGuiSliderFlags_AlwaysClamp );
				},
				ImVec2( 220.f, -1.f ) );
		}


	}
	menu_group_end( );

	menu_columns_next( );

	if ( menu_group_begin( "game" ) ) {
		menu_widgets::checkbox( "360 bind", &GET_VARIABLE( g_variables.m_360_bind, bool ) );
		if ( GET_VARIABLE( g_variables.m_360_bind, bool ) ) {
			ImGui::OptionPopup(
				"360 bind settings",
				[ & ]( ) {
					auto& key = GET_VARIABLE( g_variables.m_360_bind_key, key_bind_t );
					key.m_key_style = 1;
					menu_widgets::keybind( "360 key", &key, false );
					key.m_key_style = 1;
					menu_widgets::slider_float( "turn speed##360", &GET_VARIABLE( g_variables.m_360_bind_speed, float ), 30.f, 1440.f, "%.0f deg/s" );
					menu_widgets::combo( "easing##360", &GET_VARIABLE( g_variables.m_360_bind_easing, int ), "none\0ease in\0ease out\0both\0" );
					menu_widgets::slider_float( "easing speed##360", &GET_VARIABLE( g_variables.m_360_bind_easing_speed, float ), 0.1f, 4.f, "%.2fx" );
				},
				ImVec2( 220.f, -1.f ) );
		}

		safe_checkbox( "clantag", &GET_VARIABLE( g_variables.m_clantag, bool ) );
		if ( GET_VARIABLE( g_variables.m_clantag, bool ) && !GET_VARIABLE( g_variables.m_safe_mode, bool ) ) {
			ImGui::OptionPopup(
				"clantag settings",
				[]( ) {
					ImGui::TextDisabled( "Local display only; also mirrors the active animation onto bots. Server tags stay server-controlled." );
					auto& anim = GET_VARIABLE( g_variables.m_clantag_animation, int );
					if ( anim > 4 )
						anim = 4;

					menu_widgets::combo( "animation##clantag", &anim, "static\0typewriter\0scroll\0frame by frame\0now playing\0" );

					static char tag_buffer[ 65 ] = { };
					auto& tag_var                = GET_VARIABLE( g_variables.m_clantag_text, std::string );

					/* server keeps 15 bytes ( glyphs 1-4 each ): say what actually shows */
					const auto byte_hint = [ anim ]( const std::string& text ) {
						const std::string clean = n_misc::clantag_clean( text );
						if ( clean.size( ) <= n_misc::k_clantag_bytes )
							return;
						if ( anim == 2 )
							ImGui::TextDisabled( "%zu / 15 bytes, scrolls", clean.size( ) );
						else
							ImGui::TextDisabled( "%zu / 15 bytes, shows: %s", clean.size( ), g_utilities.truncate_utf8( clean, n_misc::k_clantag_bytes ).c_str( ) );
					};

					if ( anim != 3 ) {
						text_buffer_sync( "tag text##clantag", tag_var, tag_buffer, sizeof( tag_buffer ) );
						byte_hint( tag_var );
					}

					if ( anim == 3 ) {
						static std::vector< n_misc::clantag_frame_t > rows;
						static std::string synced = "\x01"; /* never a real value, first draw always splits */
						static int selected       = 0;
						auto& frames_var          = GET_VARIABLE( g_variables.m_clantag_frames, std::string );

						if ( frames_var != synced ) {
							rows   = n_misc::parse_clantag_frames( frames_var, GET_VARIABLE( g_variables.m_clantag_speed, float ) );
							synced = frames_var;
						}

						bool changed    = false;
						const int count = static_cast< int >( rows.size( ) );

						ImGui::Label( "frames" );
						if ( ImGui::BeginListBox( "##clantag frames", ImVec2( 0.f, 92.f ) ) ) {
							for ( int i = 0; i < count; i++ ) {
								char row[ 64 ];
								snprintf( row, sizeof( row ), "%d. %s   %.1f s", i + 1, rows[ i ].m_text.empty( ) ? "(empty)" : rows[ i ].m_text.c_str( ),
								          rows[ i ].m_hold );

								ImGui::PushID( i );
								if ( ImGui::Selectable( row, selected == i, ImGuiSelectableFlags_DontClosePopups ) )
									selected = i;
								ImGui::PopID( );
							}
							ImGui::EndListBox( );
						}

						selected = std::clamp( selected, 0, ( std::max )( count - 1, 0 ) );

						if ( count > 0 ) {
							auto& frame = rows[ selected ];

							char buffer[ 25 ];
							strncpy_s( buffer, frame.m_text.c_str( ), _TRUNCATE );
							if ( ImGui::InputText( "frame text##clantag", buffer, sizeof( buffer ) ) ) {
								frame.m_text = buffer;
								changed      = true;
							}
							byte_hint( frame.m_text );

							if ( menu_widgets::slider_float( "hold time##clantag frame", &frame.m_hold, 0.1f, 10.f, "%.1f s", ImGuiSliderFlags_AlwaysClamp ) )
								changed = true;

							if ( ImGui::Button( "move up##clantag", ImVec2( -1.f, 15.f ) ) && selected > 0 ) {
								std::swap( rows[ selected ], rows[ selected - 1 ] );
								selected -= 1;
								changed = true;
							}
							if ( ImGui::Button( "move down##clantag", ImVec2( -1.f, 15.f ) ) && selected + 1 < count ) {
								std::swap( rows[ selected ], rows[ selected + 1 ] );
								selected += 1;
								changed = true;
							}
						}

						if ( ImGui::Button( "add frame##clantag", ImVec2( -1.f, 15.f ) ) && count < 32 ) {
							n_misc::clantag_frame_t frame;
							if ( count > 0 )
								frame.m_hold = rows[ selected ].m_hold;

							selected = count > 0 ? selected + 1 : 0;
							rows.insert( rows.begin( ) + selected, frame );
							changed = true;
						}
						if ( ImGui::Button( "remove frame##clantag", ImVec2( -1.f, 15.f ) ) && count > 0 ) {
							rows.erase( rows.begin( ) + selected );
							changed = true;
						}

						if ( changed ) {
							frames_var = n_misc::join_clantag_frames( rows );
							synced     = frames_var;
						}
					}

					if ( anim == 4 )
						ImGui::TextDisabled( "tag text shows when nothing plays" );
					if ( anim == 1 || anim == 2 || anim == 4 )
						menu_widgets::slider_float( "speed##clantag", &GET_VARIABLE( g_variables.m_clantag_speed, float ), 0.1f, 2.f, "%.1f s" );
					if ( anim == 1 )
						menu_widgets::slider_float( "hold time##clantag", &GET_VARIABLE( g_variables.m_clantag_hold, float ), 0.5f, 10.f, "%.1f s" );
				},
				ImVec2( 220.f, -1.f ) );
		}

		menu_widgets::checkbox( "chat translator", &GET_VARIABLE( g_variables.m_chat_translator, bool ) );
		if ( GET_VARIABLE( g_variables.m_chat_translator, bool ) ) {
			ImGui::OptionPopup(
				"chat translator settings",
				[]( ) {
					menu_widgets::combo( "translate to##chat translator", &GET_VARIABLE( g_variables.m_chat_translator_language, int ),
					              n_chat_extras::k_language_names );
				},
				ImVec2( 220.f, -1.f ) );
		}

		menu_widgets::checkbox( "bot names", &GET_VARIABLE( g_variables.m_bot_names, bool ) );
		if ( GET_VARIABLE( g_variables.m_bot_names, bool ) ) {
			ImGui::OptionPopup(
				"bot names settings",
				[]( ) {
					const int mode = GET_VARIABLE( g_variables.m_bot_names_mode, int );
					menu_widgets::combo( "names##botnames", &GET_VARIABLE( g_variables.m_bot_names_mode, int ),
					              "original\0same name\0random string\0steam names\0" );

					if ( mode == 1 ) {
						auto& name_var               = GET_VARIABLE( g_variables.m_bot_names_same, std::string );
						static char name_buffer[ 128 ] = { };
						text_buffer_sync( "name##botnames", name_var, name_buffer, sizeof( name_buffer ) );
					} else if ( mode == 2 ) {
						menu_widgets::slider_int( "length##botnames", &GET_VARIABLE( g_variables.m_bot_names_length, int ), 1, 32 );
					} else if ( mode == 3 ) {
						ImGui::Label( "%s", bot_names_status( ).c_str( ) );
						ImGui::TextDisabled( "Only verified Steam avatars are applied; 25%% chance of a profile-group tag." );
					}

					menu_widgets::checkbox( "remove bot prefix##botnames", &GET_VARIABLE( g_variables.m_bot_names_no_prefix, bool ) );
					menu_widgets::checkbox( "random ping##botnames",&GET_VARIABLE( g_variables.m_bot_names_ping, bool ) );
					menu_widgets::checkbox( "random rank + medal##botnames", &GET_VARIABLE( g_variables.m_bot_names_profile, bool ) );
					menu_widgets::checkbox( "teammate colors##botnames", &GET_VARIABLE( g_variables.m_bot_names_colors, bool ) );

					if ( ImGui::Button( "randomize##botnames", ImVec2( -1.f, 15.f ) ) )
						bot_names_randomize( );
				},
				ImVec2( 220.f, -1.f ) );
		}


		menu_widgets::checkbox( "custom name", &GET_VARIABLE( g_variables.m_use_custom_username, bool ) );
		if ( GET_VARIABLE( g_variables.m_use_custom_username, bool ) ) {
			ImGui::OptionPopup(
				"custom name settings",
				[]( ) {
					static char name_buffer[ 64 ] = { };
					text_buffer_sync( "your name##customname", GET_VARIABLE( g_variables.m_custom_username, std::string ), name_buffer, sizeof( name_buffer ) );
					menu_widgets::checkbox( "cycle name##customname", &GET_VARIABLE( g_variables.m_enable_name_cycle, bool ) );
					if ( GET_VARIABLE( g_variables.m_enable_name_cycle, bool ) )
						name_entry_list( "##names", g_variables.m_name_cycle, g_variables.m_name_cycle_count, "+ add name" );
				},
				ImVec2( 220.f, -1.f ) );
		}


		menu_widgets::checkbox( "performance", &GET_VARIABLE( g_variables.m_performance, bool ) );
		if ( GET_VARIABLE( g_variables.m_performance, bool ) ) {
			ImGui::OptionPopup(
				"performance settings",
				[]( ) {
					menu_widgets::checkbox( "high priority", &GET_VARIABLE( g_variables.m_performance_high_priority, bool ) );

					menu_widgets::checkbox( "game on fast cores", &GET_VARIABLE( g_variables.m_performance_fast_cores, bool ) );

					menu_widgets::checkbox( "full fps when tabbed out", &GET_VARIABLE( g_variables.m_performance_no_focus_sleep, bool ) );
				},
				ImVec2( 220.f, -1.f ) );
		}

		menu_widgets::checkbox( "third person", &GET_VARIABLE( g_variables.m_third_person, bool ) );
		if ( GET_VARIABLE( g_variables.m_third_person, bool ) ) {
			ImGui::OptionPopup(
				"third person settings",
				[ & ]( ) {
					ImGui::Label( "third person keybind" );
					menu_widgets::keybind( "third person key", &GET_VARIABLE( g_variables.m_third_person_key, key_bind_t ) );

					menu_widgets::slider_float( "distance##third person", &GET_VARIABLE( g_variables.m_third_person_distance, float ), 20.f, 300.f,
				                        "%.0f u", ImGuiSliderFlags_AlwaysClamp );
					menu_vp_removals_third_person( );
					menu_widgets::slider_float( "offset side##third person", &GET_VARIABLE( g_variables.m_third_person_offset_side, float ), -60.f,
				                        60.f, "%.0f u", ImGuiSliderFlags_AlwaysClamp );
					menu_widgets::slider_float( "offset up##third person", &GET_VARIABLE( g_variables.m_third_person_offset_up, float ), -60.f, 60.f,
				                        "%.0f u", ImGuiSliderFlags_AlwaysClamp );

					menu_widgets::checkbox( "wall collision##third person", &GET_VARIABLE( g_variables.m_third_person_collision, bool ) );
				},
				ImVec2( 220.f, -1.f ) );
		}

		menu_widgets::checkbox( "force region", &GET_VARIABLE( g_variables.m_force_region, bool ) );
		if ( GET_VARIABLE( g_variables.m_force_region, bool ) ) {
			ImGui::OptionPopup(
				"force region settings",
				[]( ) {
					auto& index = GET_VARIABLE( g_variables.m_force_region_index, int );
					index       = ImClamp( index, 0, k_force_region_count - 1 );
					menu_widgets::combo(
						"region##force region", &index,
						[]( void*, int i, const char** out ) {
							*out = k_force_regions[ i ].m_name;
							return true;
						},
						nullptr, k_force_region_count );
					ImGui::TextDisabled( "applies while not connected" );
				},
				ImVec2( 220.f, -1.f ) );
		}
	}
	menu_group_end( );

	if ( menu_group_begin( "convenience" ) ) {
		static char title[ 64 ] = { }, command[ 256 ] = { };
		static bool open_add    = false;
		auto& list_var          = GET_VARIABLE( g_variables.m_convenience_buttons, std::string );

		const auto lines = n_misc::split_cvars( list_var, '\n' );
		int remove       = -1;

		for ( int i = 0; i < static_cast< int >( lines.size( ) ); i++ ) {
			const size_t tab = lines[ i ].find( '\t' );
			if ( tab == std::string::npos )
				continue;

			ImGui::PushID( i );
			/* frames draw 2 px past bb, 7 px gap = same 3 px seam as cvars rows */
			if ( ImGui::Button( lines[ i ].substr( 0, tab ).c_str( ), ImVec2( ImGui::GetContentRegionAvail( ).x - 7.f - 16.f, 15.f ) ) )
				g_interfaces.m_engine_client->client_cmd_unrestricted( lines[ i ].substr( tab + 1 ).c_str( ) );
			ImGui::SameLine( 0.f, 7.f );
			if ( icon_button( "##delete", 2, 15.f ) )
				remove = i;
			ImGui::PopID( );
		}

		if ( lines.empty( ) )
			ImGui::TextDisabled( "no buttons" );

		/* line spans frame edges (bb + 2 px) */
		if ( !ImGui::IsSearchHidden( ) ) {
			const ImVec2 line = ImGui::GetCursorScreenPos( );
			ImGui::GetWindowDrawList( )->AddLine( ImVec2( line.x - 2.f, line.y ), ImVec2( line.x + ImGui::GetContentRegionAvail( ).x + 2.f, line.y ),
			                                      ImGui::GetColorU32( ImGuiCol_Separator ) );
		}
		ImGui::Dummy( ImVec2( 0.f, 1.f ) );

		if ( remove >= 0 ) {
			std::string joined;
			for ( int i = 0; i < static_cast< int >( lines.size( ) ); i++ ) {
				if ( i == remove )
					continue;
				if ( !joined.empty( ) )
					joined += '\n';
				joined += lines[ i ];
			}
			list_var = joined;
		}

		if ( ImGui::Button( "add button", ImVec2( -1.f, 15.f ) ) )
			open_add = true;

		save_popup( "new button", open_add, ImVec2( 220.f, -1.f ), [ & ]( ) {
			ImGui::InputText( "title", title, sizeof( title ) );
			ImGui::InputText( "command", command, sizeof( command ) );

			/* blank side = split_cvars trims the tab away, row turns invisible */
			const auto blank = []( const char* text ) { return std::string_view( text ).find_first_not_of( ' ' ) == std::string_view::npos; };
			ImGui::BeginDisabled( blank( title ) || blank( command ) );
			if ( ImGui::Button( "add button", ImVec2( -1.f, 15.f ) ) ) {
				if ( !list_var.empty( ) )
					list_var += '\n';
				list_var += std::string( title ) + '\t' + command;
				title[ 0 ] = command[ 0 ] = '\0';
				open_add                  = false;
			}
			ImGui::EndDisabled( );
		} );
	}
	menu_group_end( );

	menu_columns_end( );
}

/* list_rows 0 = fill what the child has left above the 6 buttons */
static void config_panel( const bool visuals, int& selected, char* file_buffer, const std::size_t buffer_size, int list_rows )
{
	struct popup_state_t {
		bool m_save = false, m_load = false, m_remove = false;
	};
	static popup_state_t popup_states[ 2 ] = { };
	popup_state_t& popups                  = popup_states[ visuals ];

	const char* const kind = visuals ? "visuals config" : "config";
	auto& names            = g_config.file_names( visuals );

	ImGui::InputText( visuals ? "visuals file name" : "config file name", file_buffer, buffer_size, 0, 0, 0, -7.f );

	std::string converted_file_name = file_buffer;

	if ( list_rows <= 0 ) {
		const ImGuiStyle& style   = ImGui::GetStyle( );
		const float buttons       = 6.f * ( 15.f + style.ItemSpacing.y );
		const float row           = ImGui::GetTextLineHeightWithSpacing( );
		const float list_space    = ImGui::GetContentRegionAvail( ).y - buttons - style.ItemSpacing.y - 6.f;
		list_rows                 = std::clamp( static_cast< int >( list_space / row - 0.25f ), 3, 12 );
	}

	ImGui::SetNextItemWidth( ImGui::GetContentRegionAvail( ).x - 2.f );

	ImGui::PushStyleVar( ImGuiStyleVar_::ImGuiStyleVar_FramePadding, ImVec2( 0.f, 3.f ) );

	ImGui::ListBox( visuals ? "##visuals config list" : "##config list", &selected,
	                [ &names ]( int index ) { return names[ index ].c_str( ); }, static_cast< int >( names.size( ) ), list_rows );

	ImGui::PopStyleVar( );

	if ( selected < 0 || selected >= static_cast< int >( names.size( ) ) )
		selected = 0;

	std::string selected_name = !names.empty( ) ? names[ selected ] : "";

	if ( ImGui::Button( ( "create" ), ImVec2( -1.f, 15.f ) ) && !converted_file_name.empty( ) ) {
		if ( !g_config.save( converted_file_name, visuals ) )
			g_console.print( std::vformat( "failed to create {:s}", std::make_format_args( converted_file_name ) ).c_str( ) );
		else
			g_logger.print( std::vformat( "created {:s} {:s}", std::make_format_args( kind, converted_file_name ) ).c_str( ) );

		g_config.refresh( );
	}

	if ( ImGui::Button( ( "save" ), ImVec2( -1.f, 15.f ) ) )
		popups.m_save = true;

	if ( ImGui::Button( ( "load" ), ImVec2( -1.f, 15.f ) ) )
		popups.m_load = true;

	if ( ImGui::Button( ( "remove" ), ImVec2( -1.f, 15.f ) ) )
		popups.m_remove = true;

	if ( ImGui::Button( ( "refresh" ), ImVec2( -1.f, 15.f ) ) )
		g_config.refresh( );

	if ( ImGui::Button( ( "open folder" ), ImVec2( -1.f, 15.f ) ) )
		ShellExecuteA( nullptr, "open", g_config.folder( visuals ).string( ).c_str( ), nullptr, nullptr, SW_SHOWNORMAL );

	/* nothing selected: a save/load/remove on "" would write ".bx" or hit an empty list */
	if ( names.empty( ) )
		popups = { };

	if ( popups.m_save ) {
		save_popup( "save confirmation", popups.m_save, ImVec2( 220.f, -1.f ), [ & ]( ) {
			if ( ImGui::Button( "yes", ImVec2( ( ImGui::GetRowFrameWidth( ) - 14.f ) * 0.5f, 15.f ) ) ) {
				if ( !g_config.save( selected_name, visuals ) )
					g_console.print( std::vformat( "failed to save {:s}", std::make_format_args( selected_name ) ).c_str( ) );
				else
					g_logger.print( std::vformat( "saved {:s} {:s}", std::make_format_args( kind, selected_name ) ).c_str( ) );

				popups.m_save = false;
			}

			ImGui::SameLine( );

			if ( ImGui::Button( "no", ImVec2( -1.f, 15.f ) ) ) {
				g_logger.print( std::vformat( "canceled saving {:s} {:s}", std::make_format_args( kind, selected_name ) ).c_str( ) );

				popups.m_save = false;
			}
		} );
	}

	if ( popups.m_load ) {
		save_popup( "load confirmation", popups.m_load, ImVec2( 220.f, -1.f ), [ & ]( ) {
			if ( ImGui::Button( "yes", ImVec2( ( ImGui::GetRowFrameWidth( ) - 14.f ) * 0.5f, 15.f ) ) ) {
				if ( !g_config.load( selected_name, visuals ) )
					g_console.print( std::vformat( "failed to load {:s}", std::make_format_args( selected_name ) ).c_str( ) );
				else {
					g_logger.print( std::vformat( "loaded {:s} {:s}", std::make_format_args( kind, selected_name ) ).c_str( ) );
					if ( !visuals )
						g_render.m_reload_fonts_if_changed = true;
				}

				popups.m_load = false;
			}

			ImGui::SameLine( );

			if ( ImGui::Button( "no", ImVec2( -1.f, 15.f ) ) )
				popups.m_load = false;
		} );
	}

	if ( popups.m_remove ) {
		save_popup( "remove confirmation", popups.m_remove, ImVec2( 220.f, -1.f ), [ & ]( ) {
			if ( ImGui::Button( "yes", ImVec2( ( ImGui::GetRowFrameWidth( ) - 14.f ) * 0.5f, 15.f ) ) ) {
				g_logger.print( std::vformat( "removed {:s} {:s}", std::make_format_args( kind, selected_name ) ).c_str( ) );

				g_config.remove( static_cast< std::size_t >( selected ), visuals );
				selected = 0;

				popups.m_remove = false;
			}

			ImGui::SameLine( );

			if ( ImGui::Button( "no", ImVec2( -1.f, 15.f ) ) )
				popups.m_remove = false;
		} );
	}
}

/* none / lmb / rmb would lock the menu shut or toggle it on every click */
int n_menu::impl_t::menu_key( )
{
	const int key = GET_VARIABLE( g_variables.m_menu_key, key_bind_t ).m_key;
	return key > VK_RBUTTON && key < 256 ? key : VK_INSERT;
}

void n_menu::impl_t::tab_settings( )
{
	if ( this->m_subtab == 1 ) {
		this->lua_page( );
		return;
	}

	menu_columns_begin( );

	if ( menu_group_begin( "config" ) ) {
		config_panel( false, this->m_selected_config, this->m_config_file, sizeof( this->m_config_file ), 12 );
	}
	menu_group_end( );

	if ( menu_group_begin( "system" ) ) {
	}
	menu_group_end( );

	menu_columns_next( );

	if ( menu_group_begin( "visuals config" ) ) {
		config_panel( true, this->m_selected_visual_config, this->m_visual_config_file, sizeof( this->m_visual_config_file ), 12 );
	}
	menu_group_end( );

	if ( menu_group_begin( "menu" ) ) {
		menu_widgets::slider_float( "menu width##repmenu", &GET_VARIABLE( g_variables.m_rep_menu_width, float ), 600.f, 1400.f, "%.0f px", ImGuiSliderFlags_AlwaysClamp );
		menu_widgets::slider_float( "menu height##repmenu", &GET_VARIABLE( g_variables.m_rep_menu_height, float ), 480.f, 1100.f, "%.0f px", ImGuiSliderFlags_AlwaysClamp );

		menu_widgets::color( "accent color##accent color", &GET_VARIABLE( g_variables.m_accent, c_color ), color_picker_no_alpha_flags );

		{
			int& opacity = GET_VARIABLE( g_variables.m_menu_opacity, int );
			menu_widgets::slider_int( "menu opacity", &opacity, 50, 100, "%d%%", ImGuiSliderFlags_AlwaysClamp );
			opacity = ImClamp( ( opacity + 2 ) / 5 * 5, 50, 100 );
		}

		{
			float& dpi_scale       = GET_VARIABLE( g_variables.m_dpi_scale, float );
			static float dpi_edit  = 100.f;
			static bool dpi_active = false;

			if ( !dpi_active )
				dpi_edit = dpi_scale;

<<<<<<< HEAD

=======
			menu_widgets::slider_float( "dpi scale", &dpi_edit, 25.f, 200.f, "%.0f%%", ImGuiSliderFlags_AlwaysClamp );
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

			dpi_active = ImGui::IsItemActive( );
			if ( !dpi_active )
				dpi_scale = dpi_edit;

<<<<<<< HEAD

=======
			menu_widgets::checkbox( "dpi scale panels", &GET_VARIABLE( g_variables.m_dpi_scale_panels, bool ) );
		}

		menu_widgets::checkbox( "background blur", &GET_VARIABLE( g_variables.m_menu_blur, bool ) );
		if ( GET_VARIABLE( g_variables.m_menu_blur, bool ) ) {
			ImGui::OptionPopup(
				"background blur settings##menu blur settings",
				[ & ]( ) {
					menu_widgets::slider_float( "max blur##menu blur", &GET_VARIABLE( g_variables.m_menu_blur_amount, float ), 0.f, 100.f, "%.0f%%",
				                        ImGuiSliderFlags_AlwaysClamp );
					menu_widgets::slider_float( "darken##menu blur", &GET_VARIABLE( g_variables.m_menu_blur_darken, float ), 0.f, 100.f, "%.0f%%",
				                        ImGuiSliderFlags_AlwaysClamp );
				},
				ImVec2( 220.f, -1.f ) );
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
		}

		ImGui::Label( "menu key" );
		menu_widgets::keybind( "menu key##menu key", &GET_VARIABLE( g_variables.m_menu_key, key_bind_t ), false );
	}
	menu_group_end( );

	menu_columns_end( );
}
