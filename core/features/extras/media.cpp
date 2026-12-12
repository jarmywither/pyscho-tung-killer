#define _CRT_SECURE_NO_WARNINGS

#include "extras.h"
#include "media.h"
#include "media_kopuz.h"
#include "media_file.h"

#pragma comment( lib, "windowsapp" )

#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Windows.Media.Control.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/base.h>

#include <d3d11.h>
#include <audiopolicy.h>
#include <endpointvolume.h>
#include <mmdeviceapi.h>
#include <propsys.h>
#include <shellapi.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cwctype>
#include <optional>
#include <thread>
#include <tuple>

#pragma comment( lib, "shell32" )
#pragma comment( lib, "ole32" )
#pragma comment( lib, "mmdevapi" )

/* f_hud ( hud/spectator_shim.h ) owns these: same declarations, same entities */
namespace n_misc
{
	struct media_look_t {
		bool m_box     = true;
		ImU32 m_title  = IM_COL32( 255, 255, 255, 255 );
		ImU32 m_artist = IM_COL32( 146, 144, 145, 255 );
		int m_fx       = 0;
	};

	bool media_player_donor_look( int style, media_look_t& look );

	inline ImVec4 g_watermark_box{ };
}

namespace
{
	using namespace winrt::Windows::Graphics::Imaging;
	using namespace winrt::Windows::Media::Control;
	using namespace winrt::Windows::Storage::Streams;

	constexpr int k_art_side = 128;

	std::atomic< bool > s_stop{ false };
	std::thread s_media_thread{ };

	bool debug_log( ) { return GET_VARIABLE( g_variables.m_debug_log, bool ); }

	std::string to_utf8( const std::wstring_view text )
	{
		if ( text.empty( ) )
			return { };

		const int size = WideCharToMultiByte( CP_UTF8, 0, text.data( ), static_cast< int >( text.size( ) ), nullptr, 0, nullptr, nullptr );
		if ( size <= 0 )
			return { };

		std::string out( size, '\0' );
		WideCharToMultiByte( CP_UTF8, 0, text.data( ), static_cast< int >( text.size( ) ), out.data( ), size, nullptr, nullptr );
		return out;
	}

	template< typename t >
	void safe_release( t*& pointer )
	{
		if ( pointer ) {
			pointer->Release( );
			pointer = nullptr;
		}
	}

	std::wstring lower( std::wstring text )
	{
		for ( auto& c : text )
			c = static_cast< wchar_t >( std::towlower( c ) );
		return text;
	}

	std::wstring exe_stem( std::wstring name )
	{
		name = lower( std::move( name ) );
		if ( const auto slash = name.find_last_of( L"\\/" ); slash != std::wstring::npos )
			name.erase( 0, slash + 1 );
		if ( name.size( ) > 4 && name.ends_with( L".exe" ) )
			name.resize( name.size( ) - 4 );
		return name;
	}

	std::wstring strip_album( std::wstring artist )
	{
		const auto dash = artist.find( L'\x2014' );
		if ( dash == std::wstring::npos )
			return artist;

		artist.resize( dash );
		while ( !artist.empty( ) && std::iswspace( artist.back( ) ) )
			artist.pop_back( );

		return artist;
	}

	template< typename op_t >
	auto await_for( const op_t& op ) -> decltype( op.GetResults( ) )
	{
		if ( op.wait_for( std::chrono::seconds( 2 ) ) == winrt::Windows::Foundation::AsyncStatus::Completed )
			return op.GetResults( );

		op.Cancel( );
		return nullptr;
	}

	bool is_playing( const GlobalSystemMediaTransportControlsSession& session )
	{
		try {
			const auto info = session.GetPlaybackInfo( );
			return info && info.PlaybackStatus( ) == GlobalSystemMediaTransportControlsSessionPlaybackStatus::Playing;
		} catch ( ... ) {
			return false;
		}
	}

	GlobalSystemMediaTransportControlsSession pick_session( const GlobalSystemMediaTransportControlsSessionManager& manager )
	{
		const auto current = manager.GetCurrentSession( );
		if ( current && is_playing( current ) )
			return current;

		const auto sessions = manager.GetSessions( );
		for ( const auto& session : sessions )
			if ( is_playing( session ) )
				return session;

		if ( current )
			return current;

		return sessions.Size( ) ? sessions.GetAt( 0 ) : nullptr;
	}

	std::vector< unsigned char > read_thumbnail( const GlobalSystemMediaTransportControlsSessionMediaProperties& info )
	{
		try {
			const auto reference = info.Thumbnail( );
			if ( !reference )
				return { };

			const auto stream = await_for( reference.OpenReadAsync( ) );
			if ( !stream || !stream.Size( ) || stream.Size( ) > 16u * 1024u * 1024u )
				return { };

			Buffer buffer( static_cast< uint32_t >( stream.Size( ) ) );
			const auto read = await_for( stream.ReadAsync( buffer, buffer.Capacity( ), InputStreamOptions::ReadAhead ) );
			if ( !read )
				return { };

			return { read.data( ), read.data( ) + read.Length( ) };
		} catch ( ... ) {
			return { };
		}
	}

	/* csgo d3dx loaded jpg / png / bmp at 128 x 128: here windows' decoders ( + webp, avif, gif ) straight to 128 x 128 bgra, empty = none */
	std::vector< unsigned char > decode_art( const std::vector< unsigned char >& bytes )
	{
		if ( bytes.empty( ) )
			return { };

		try {
			Buffer buffer( static_cast< uint32_t >( bytes.size( ) ) );
			std::copy( bytes.begin( ), bytes.end( ), buffer.data( ) );
			buffer.Length( static_cast< uint32_t >( bytes.size( ) ) );

			InMemoryRandomAccessStream stream{ };
			stream.WriteAsync( buffer ).get( );
			stream.Seek( 0 );

			const auto decoder = await_for( BitmapDecoder::CreateAsync( stream ) );
			if ( !decoder )
				return { };

			BitmapTransform transform{ };
			transform.ScaledWidth( k_art_side );
			transform.ScaledHeight( k_art_side );
			transform.InterpolationMode( BitmapInterpolationMode::Fant );

			const auto provider = await_for( decoder.GetPixelDataAsync( BitmapPixelFormat::Bgra8, BitmapAlphaMode::Straight, transform,
			                                                            ExifOrientationMode::IgnoreExifOrientation, ColorManagementMode::DoNotColorManage ) );
			if ( !provider )
				return { };

			const auto pixels = provider.DetachPixelData( );
			constexpr std::size_t k_bytes = k_art_side * k_art_side * 4;
			if ( pixels.size( ) < k_bytes )
				return { };
			return { pixels.begin( ), pixels.begin( ) + k_bytes };
		} catch ( ... ) {
			return { };
		}
	}

	std::wstring process_path( const DWORD pid )
	{
		const HANDLE process = OpenProcess( PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid );
		if ( !process )
			return { };

		wchar_t path[ MAX_PATH ]{ };
		DWORD size    = MAX_PATH;
		const bool ok = QueryFullProcessImageNameW( process, 0, path, &size );
		CloseHandle( process );
		return ok ? lower( path ) : std::wstring{ };
	}

	std::vector< std::wstring > session_apps( IMMDeviceEnumerator* enumerator, const EDataFlow flow, const bool sounding )
	{
		std::vector< std::wstring > out{ };
		IMMDevice* device                 = nullptr;
		IAudioSessionManager2* manager    = nullptr;
		IAudioSessionEnumerator* sessions = nullptr;
		int count                         = 0;

		if ( SUCCEEDED( enumerator->GetDefaultAudioEndpoint( flow, eConsole, &device ) ) &&
		     SUCCEEDED( device->Activate( __uuidof( IAudioSessionManager2 ), CLSCTX_ALL, nullptr, reinterpret_cast< void** >( &manager ) ) ) &&
		     SUCCEEDED( manager->GetSessionEnumerator( &sessions ) ) && SUCCEEDED( sessions->GetCount( &count ) ) ) {
			for ( int i = 0; i < count; i++ ) {
				IAudioSessionControl* control   = nullptr;
				IAudioSessionControl2* control2 = nullptr;
				IAudioMeterInformation* meter   = nullptr;
				AudioSessionState state         = AudioSessionStateInactive;
				DWORD pid                       = 0;
				float peak                      = 0.f;

				if ( SUCCEEDED( sessions->GetSession( i, &control ) ) && SUCCEEDED( control->GetState( &state ) ) && state == AudioSessionStateActive &&
				     SUCCEEDED( control->QueryInterface( IID_PPV_ARGS( &control2 ) ) ) && control2->IsSystemSoundsSession( ) == S_FALSE &&
				     SUCCEEDED( control2->GetProcessId( &pid ) ) && pid &&
				     ( !sounding || ( SUCCEEDED( control->QueryInterface( IID_PPV_ARGS( &meter ) ) ) && SUCCEEDED( meter->GetPeakValue( &peak ) ) && peak > 0.001f ) ) ) {
					if ( auto path = process_path( pid ); !path.empty( ) )
						out.push_back( std::move( path ) );
				}

				safe_release( meter );
				safe_release( control2 );
				safe_release( control );
			}
		}

		safe_release( sessions );
		safe_release( manager );
		safe_release( device );
		return out;
	}

	std::wstring steam_title( const std::wstring& path )
	{
		struct search_t {
			const std::wstring* m_path;
			std::vector< std::wstring > m_titles;
		} search{ &path, { } };

		EnumWindows(
			[]( HWND window, LPARAM param ) -> BOOL {
				auto& search = *reinterpret_cast< search_t* >( param );

				DWORD pid = 0;
				GetWindowThreadProcessId( window, &pid );
				wchar_t text[ 512 ]{ };
				if ( pid == GetCurrentProcessId( ) || !GetWindowTextW( window, text, 512 ) || process_path( pid ) != *search.m_path )
					return TRUE;

				static constexpr const wchar_t* k_ui[]{ L"menu", L"default ime", L"msctfime ui", L"temp window", L"friends list" };
				const auto low = lower( text );
				if ( !low.starts_with( L"steam" ) && std::find( std::begin( k_ui ), std::end( k_ui ), low ) == std::end( k_ui ) )
					search.m_titles.emplace_back( text );
				return TRUE;
			},
			reinterpret_cast< LPARAM >( &search ) );

		/* media thread only */
		static std::wstring s_logged{ };
		std::wstring all{ };
		for ( const auto& title : search.m_titles )
			all += title + L" | ";
		if ( all != s_logged ) {
			s_logged = all;
			n_extras::log( "MEDIA: steam titles %s", to_utf8( all ).c_str( ) );
		}

		const auto song = std::find_if( search.m_titles.begin( ), search.m_titles.end( ), []( const std::wstring& t ) { return t.find( L" - " ) != std::wstring::npos; } );
		if ( song != search.m_titles.end( ) )
			return *song;
		return search.m_titles.empty( ) ? L"Steam overlay browser" : search.m_titles.front( );
	}

	std::wstring window_title( const std::wstring& path )
	{
		if ( exe_stem( path ) == L"steamwebhelper" )
			return steam_title( path );

		struct search_t {
			const std::wstring* m_path;
			std::wstring m_title;
		} search{ &path, { } };

		EnumWindows(
			[]( HWND window, LPARAM param ) -> BOOL {
				auto& search = *reinterpret_cast< search_t* >( param );

				/* own windows skipped before GetWindowText: same-process text is a SendMessage to the game thread */
				DWORD pid = 0;
				GetWindowThreadProcessId( window, &pid );
				if ( !IsWindowVisible( window ) || GetWindow( window, GW_OWNER ) || pid == GetCurrentProcessId( ) )
					return TRUE;

				wchar_t text[ 512 ]{ };
				if ( !GetWindowTextW( window, text, 512 ) || process_path( pid ) != *search.m_path )
					return TRUE;

				search.m_title = text;
				return FALSE;
			},
			reinterpret_cast< LPARAM >( &search ) );

		return search.m_title;
	}

	void split_title( std::wstring text, const std::wstring& stem, std::wstring& artist, std::wstring& title )
	{
		std::size_t last = 0;
		for ( const wchar_t* cut : { L" - ", L" [", L" | " } )
			if ( const auto at = text.rfind( cut ); at != std::wstring::npos )
				last = ( std::max )( last, at );
		if ( const auto tail = lower( text.substr( last ) );
		     last && ( tail.find( stem ) != std::wstring::npos || tail.find( L"youtube" ) != std::wstring::npos || tail.find( L"soundcloud" ) != std::wstring::npos ) )
			text.resize( last );

		if ( text.starts_with( L"(" ) )
			if ( const auto close = text.find( L") " ); close != std::wstring::npos && close > 1 && close <= 3 &&
			                                            std::all_of( text.begin( ) + 1, text.begin( ) + close, []( wchar_t c ) { return std::iswdigit( c ); } ) )
				text.erase( 0, close + 2 );

		std::size_t digits = 0;
		while ( digits < text.size( ) && std::iswdigit( text[ digits ] ) )
			digits++;
		if ( digits && text.compare( digits, 2, L". " ) == 0 )
			text.erase( 0, digits + 2 );

		if ( const auto dot = text.rfind( L'.' ); dot != std::wstring::npos ) {
			static constexpr const wchar_t* k_media[]{ L".mp3", L".flac", L".wav", L".ogg", L".opus", L".m4a", L".aac", L".wma", L".mp4", L".mkv", L".webm" };
			const auto ext = lower( text.substr( dot ) );
			if ( std::find_if( std::begin( k_media ), std::end( k_media ), [ & ]( const wchar_t* e ) { return ext == e; } ) != std::end( k_media ) )
				text.resize( dot );
		}

		const auto at = text.find( L" - " );
		artist        = at != std::wstring::npos ? text.substr( 0, at ) : std::wstring{ };
		title         = at != std::wstring::npos ? text.substr( at + 3 ) : text;
	}

	bool find_audio_app( std::wstring& path, std::wstring& window, std::vector< std::wstring >& files )
	{
		IMMDeviceEnumerator* enumerator = nullptr;
		if ( FAILED( CoCreateInstance( __uuidof( MMDeviceEnumerator ), nullptr, CLSCTX_ALL, __uuidof( IMMDeviceEnumerator ), reinterpret_cast< void** >( &enumerator ) ) ) )
			return false;

		const auto playing = session_apps( enumerator, eRender, true );
		const auto talking = session_apps( enumerator, eCapture, false );
		enumerator->Release( );

		const std::wstring self = process_path( GetCurrentProcessId( ) );
		std::vector< std::wstring > titled{ };
		for ( const auto& app : playing ) {
			if ( app == self || exe_stem( app ).starts_with( L"discord" ) || std::find( talking.begin( ), talking.end( ), app ) != talking.end( ) ||
			     std::find( titled.begin( ), titled.end( ), app ) != titled.end( ) )
				continue;

			if ( files = n_media_file::open_media( app ); !files.empty( ) ) {
				path   = app;
				window = window_title( app );
				return true;
			}

			if ( !window_title( app ).empty( ) )
				titled.push_back( app );
		}

		if ( titled.empty( ) )
			return false;

		path   = titled.front( );
		window = window_title( path );
		return true;
	}

	class media_t
	{
	public:

		bool init( );
		void on_update( );
		void shutdown( );

		~media_t( )
		{
			/* game quit: releasing the out-of-proc proxy in a static dtor does RPC after the thread pool is gone, leak it */
			if ( this->m_session_manager.has_value( ) )
				winrt::detach_abi( *this->m_session_manager );
		}

		std::string get_title( );
		std::string get_artist( );

		float get_progress( );
		double get_position_ms( );


		/* render thread: true = new art pixels ( empty = none ) */
		bool take_art( std::vector< unsigned char >& out );

		std::atomic< bool > m_has_media{ };

	private:
		std::mutex m_mutex{ };
		std::string m_title{ }, m_artist{ };
		std::wstring m_source_app{ };
		enum e_source : int { source_none, source_session, source_kopuz, source_app } m_source_kind{ };
		bool m_playing{ };
		std::vector< unsigned char > m_thumbnail{ };
		bool m_thumbnail_dirty{ };
		std::wstring m_thumbnail_key{ };
		int m_thumbnail_wait{ };
		long long m_total_ms{ }, m_current_ms{ };
		double m_rate{ 1.0 };
		std::chrono::steady_clock::time_point m_position_stamp{ };

		std::optional< GlobalSystemMediaTransportControlsSessionManager > m_session_manager{ };
	};

	media_t s_media{ };

	void send_media_key( const WORD virtual_key )
	{
		INPUT input[ 2 ]{ };
		for ( auto& event : input ) {
			event.type      = INPUT_KEYBOARD;
			event.ki.wVk    = virtual_key;
		}
		input[ 1 ].ki.dwFlags = KEYEVENTF_KEYUP;
		SendInput( 2, input, sizeof( INPUT ) );
	}

	void poll_media_controls( )
	{
		static bool was_down[ 3 ]{ };
		const key_bind_t binds[ 3 ] = { GET_VARIABLE( g_variables.m_media_previous_key, key_bind_t ),
		                                GET_VARIABLE( g_variables.m_media_play_pause_key, key_bind_t ),
		                                GET_VARIABLE( g_variables.m_media_next_key, key_bind_t ) };
		const WORD media_keys[ 3 ] = { VK_MEDIA_PREV_TRACK, VK_MEDIA_PLAY_PAUSE, VK_MEDIA_NEXT_TRACK };

		DWORD foreground_pid = 0;
		GetWindowThreadProcessId( GetForegroundWindow( ), &foreground_pid );
		const bool enabled = GET_VARIABLE( g_variables.m_media_player, bool ) && foreground_pid == GetCurrentProcessId( ) && !g_menu.m_opened;

		for ( int i = 0; i < 3; ++i ) {
			const int key = binds[ i ].m_key;
			const bool down = key > 0 && key < 256 && ( GetAsyncKeyState( key ) & 0x8000 ) != 0;
			if ( enabled && down && !was_down[ i ] )
				send_media_key( media_keys[ i ] );
			was_down[ i ] = down;
		}
	}

	bool media_t::init( )
	{
		try {
			this->m_session_manager = GlobalSystemMediaTransportControlsSessionManager::RequestAsync( ).get( );
		} catch ( ... ) {
			return false;
		}

		return this->m_session_manager.has_value( );
	}

	void media_t::shutdown( )
	{
		try {
			this->m_session_manager.reset( );
		} catch ( ... ) {
		}
	}

	void media_t::on_update( )
	{
		if ( !this->m_session_manager.has_value( ) )
			return;

		const auto clear = [ this ]( ) {
			this->m_has_media = false;
			std::lock_guard< std::mutex > lock( this->m_mutex );
			this->m_playing = false;
			this->m_source_app.clear( );
			this->m_source_kind = source_none;
		};

		struct now_t {
			std::string m_title{ }, m_artist{ };
			std::wstring m_source{ };
			e_source m_kind{ };
			std::optional< std::vector< unsigned char > > m_thumbnail{ };
			long long m_total_ms{ }, m_current_ms{ };
			std::chrono::steady_clock::time_point m_stamp{ std::chrono::steady_clock::now( ) };
			double m_rate{ 1.0 };
			bool m_playing{ };
		};

		const auto publish = [ this ]( now_t& now ) {
			{
				std::lock_guard< std::mutex > lock( this->m_mutex );

				if ( now.m_source != this->m_source_app || now.m_kind != this->m_source_kind )
					n_extras::log( "MEDIA: source kind=%d app=%s", static_cast< int >( now.m_kind ), to_utf8( now.m_source ).c_str( ) );

				this->m_title       = std::move( now.m_title );
				this->m_artist      = std::move( now.m_artist );
				this->m_source_app  = std::move( now.m_source );
				this->m_source_kind = now.m_kind;

				if ( now.m_thumbnail && *now.m_thumbnail != this->m_thumbnail ) {
					this->m_thumbnail       = std::move( *now.m_thumbnail );
					this->m_thumbnail_dirty = true;
				}

				this->m_total_ms       = now.m_total_ms;
				this->m_current_ms     = now.m_current_ms;
				this->m_position_stamp = now.m_stamp;
				this->m_rate           = now.m_rate;
				this->m_playing        = now.m_playing;
			}

			this->m_has_media = true;
		};

		/* art on track change, again the next 5 updates, then every 3rd while still missing. a failed re-read never wipes shown art */
		const auto thumbnail = [ this ]( const std::wstring& key, const auto& read, const bool retry = true ) -> std::optional< std::vector< unsigned char > > {
			if ( key != this->m_thumbnail_key ) {
				this->m_thumbnail_key  = key;
				this->m_thumbnail_wait = 0;
				auto art               = decode_art( read( ) );
				if ( debug_log( ) )
					n_extras::log( "MEDIA: art %s", art.empty( ) ? "none / undecodable" : "decoded 128x128" );
				return art;
			}

			const int wait = ++this->m_thumbnail_wait;
			if ( !retry || ( wait > 5 && ( !this->m_thumbnail.empty( ) || wait % 3 ) ) )
				return std::nullopt;

			auto art = decode_art( read( ) );
			if ( art.empty( ) && !this->m_thumbnail.empty( ) )
				return std::nullopt;
			return art;
		};

		const auto from_session = [ & ]( const GlobalSystemMediaTransportControlsSession& session ) {
			const auto info = await_for( session.TryGetMediaPropertiesAsync( ) );
			if ( !info )
				return;

			now_t now{ };
			now.m_source    = session.SourceAppUserModelId( );
			now.m_kind      = source_session;
			now.m_title     = to_utf8( info.Title( ) );
			now.m_artist    = to_utf8( strip_album( std::wstring{ info.Artist( ) } ) );
			now.m_thumbnail = thumbnail( now.m_source + L'\n' + std::wstring{ info.Title( ) } + L'\n' + std::wstring{ info.Artist( ) },
			                             [ & ] { return read_thumbnail( info ); } );

			const auto timeline = session.GetTimelineProperties( );

			/* Position is at LastUpdatedTime, not now: zero or future stamp = never filled, fresh */
			auto age = winrt::clock::now( ) - timeline.LastUpdatedTime( );
			if ( timeline.LastUpdatedTime( ).time_since_epoch( ).count( ) == 0 || age.count( ) < 0 )
				age = { };

			now.m_total_ms   = std::chrono::duration_cast< std::chrono::milliseconds >( timeline.EndTime( ) - timeline.StartTime( ) ).count( );
			now.m_current_ms = std::chrono::duration_cast< std::chrono::milliseconds >( timeline.Position( ) - timeline.StartTime( ) ).count( );
			now.m_stamp -= std::chrono::duration_cast< std::chrono::steady_clock::duration >( age );

			if ( const auto playback = session.GetPlaybackInfo( ) ) {
				now.m_playing = playback.PlaybackStatus( ) == GlobalSystemMediaTransportControlsSessionPlaybackStatus::Playing;
				if ( const auto rate = playback.PlaybackRate( ); rate && rate.Value( ) > 0.0 )
					now.m_rate = rate.Value( );
			}

			publish( now );
		};

		const auto from_kopuz = [ & ]( n_kopuz::state_t& kopuz ) {
			now_t now{ };
			now.m_source     = kopuz.m_app;
			now.m_kind       = source_kopuz;
			now.m_title      = std::move( kopuz.m_title );
			now.m_artist     = std::move( kopuz.m_artist );
			now.m_total_ms   = kopuz.m_total_ms;
			now.m_current_ms = kopuz.m_position_ms;
			now.m_playing    = kopuz.m_playing;
			now.m_thumbnail  = thumbnail( L"kopuz\n" + std::to_wstring( kopuz.m_art_version ) + L'\n' + std::wstring( kopuz.m_art_request.begin( ), kopuz.m_art_request.end( ) ),
			                              [ & ] { return n_kopuz::get_artwork( kopuz.m_art_request ); } );
			publish( now );
		};

		const auto from_audio = [ & ]( ) {
			static std::wstring s_app{ }, s_file{ };
			static n_media_file::tags_t s_tags{ };
			static std::chrono::steady_clock::time_point s_file_start{ };
			static bool s_file_timed{ }, s_watching{ };
			static int s_quiet{ };

			std::wstring path{ }, window{ };
			std::vector< std::wstring > files{ };
			if ( !find_audio_app( path, window, files ) ) {
				if ( ++s_quiet > 3 )
					s_app.clear( );
				return !s_app.empty( ) && this->m_has_media;
			}

			s_quiet = 0;

			if ( path != s_app ) {
				s_app      = path;
				s_watching = false;
				s_file.clear( );
				return false;
			}

			if ( std::find( files.begin( ), files.end( ), s_file ) == files.end( ) ) {
				const std::wstring file = files.empty( ) ? std::wstring{ } : files.front( );
				s_file_timed            = s_watching && !file.empty( );
				s_file_start            = std::chrono::steady_clock::now( );
				s_file                  = file;
				s_tags                  = { };
				if ( !file.empty( ) )
					n_media_file::read_tags( file, s_tags );
			}
			s_watching = true;

			std::wstring artist{ }, title{ };
			if ( !s_file.empty( ) ) {
				artist = s_tags.m_artist;
				title  = s_tags.m_title;
				if ( title.empty( ) )
					split_title( s_file.substr( s_file.find_last_of( L"\\/" ) + 1 ), exe_stem( path ), artist, title );
			} else
				split_title( window, exe_stem( path ), artist, title );

			now_t now{ };
			now.m_source  = path;
			now.m_kind    = source_app;
			now.m_title   = to_utf8( title );
			now.m_artist  = to_utf8( artist );
			now.m_playing = true;
			if ( s_file_timed ) {
				now.m_total_ms = s_tags.m_total_ms;
				now.m_stamp    = s_file_start;
			}
			now.m_thumbnail = thumbnail( s_file, [ & ] { return s_file.empty( ) ? std::vector< unsigned char >{ } : n_media_file::read_cover( s_file ); }, false );
			publish( now );
			return true;
		};

		try {
			const auto session = pick_session( *this->m_session_manager );
			if ( session && is_playing( session ) )
				return from_session( session );

			n_kopuz::state_t kopuz{ };
			const bool has_kopuz = n_kopuz::get_state( kopuz );
			if ( has_kopuz && kopuz.m_playing )
				return from_kopuz( kopuz );

			if ( from_audio( ) )
				return;

			if ( has_kopuz )
				return from_kopuz( kopuz );

			if ( session )
				return from_session( session );

			clear( );
		} catch ( ... ) {
			clear( );
		}
	}

	bool media_t::take_art( std::vector< unsigned char >& out )
	{
		std::lock_guard< std::mutex > lock( this->m_mutex );
		if ( !this->m_thumbnail_dirty )
			return false;
		out                     = this->m_thumbnail;
		this->m_thumbnail_dirty = false;
		return true;
	}

	std::string media_t::get_title( )
	{
		std::lock_guard< std::mutex > lock( this->m_mutex );
		return this->m_title;
	}

	std::string media_t::get_artist( )
	{
		std::lock_guard< std::mutex > lock( this->m_mutex );
		return this->m_artist;
	}


	double media_t::get_position_ms( )
	{
		std::lock_guard< std::mutex > lock( this->m_mutex );
		const double elapsed = std::chrono::duration< double, std::milli >( std::chrono::steady_clock::now( ) - this->m_position_stamp ).count( );
		double position = static_cast< double >( this->m_current_ms );
		if ( this->m_playing && elapsed > 0.0 )
			position += elapsed * this->m_rate;
		if ( this->m_total_ms > 0 )
			position = std::clamp( position, 0.0, static_cast< double >( this->m_total_ms ) );
		else
			position = ( std::max )( position, 0.0 );
		return position;
	}

	float media_t::get_progress( )
	{
		long long total_ms = 0;
		{
			std::lock_guard< std::mutex > lock( this->m_mutex );
			total_ms = this->m_total_ms;
		}

		if ( total_ms <= 0 )
			return 0.f;

		return std::clamp( static_cast< float >( this->get_position_ms( ) / static_cast< double >( total_ms ) ), 0.f, 1.f );
	}


	std::wstring url_encode( const std::string& text )
	{
		std::wstring out{ };
		for ( const unsigned char c : text ) {
			if ( isalnum( c ) || c == '-' || c == '_' || c == '.' || c == '~' )
				out += static_cast< wchar_t >( c );
			else {
				wchar_t hex[ 4 ]{ };
				swprintf_s( hex, L"%%%02X", c );
				out += hex;
			}
		}
		return out;
	}

	/* body empty = GET, else POST json */
	void media_thread( )
	{
		SetThreadPriority( GetCurrentThread( ), THREAD_PRIORITY_BELOW_NORMAL );

		try {
			winrt::init_apartment( winrt::apartment_type::multi_threaded );
		} catch ( ... ) {
		}

		const bool media_manager_ready = s_media.init( );
		if ( !media_manager_ready )
			n_extras::log( "MEDIA: SMTC session manager unavailable; hotkeys remain active" );
		else
			n_extras::log( "MEDIA: SMTC session manager ok" );

		auto next_refresh = std::chrono::steady_clock::now( );
		while ( !s_stop && !g_ctx.m_unloading ) {
			poll_media_controls( );

			const bool metadata_needed = media_manager_ready &&
			                            ( GET_VARIABLE( g_variables.m_media_player, bool ) ||
			                              ( GET_VARIABLE( g_variables.m_clantag, bool ) && GET_VARIABLE( g_variables.m_clantag_animation, int ) == 4 ) );
			const auto now = std::chrono::steady_clock::now( );
			if ( metadata_needed && now >= next_refresh ) {
				s_media.on_update( );
				next_refresh = std::chrono::steady_clock::now( ) + std::chrono::seconds( 1 );
			}

			std::this_thread::sleep_for( std::chrono::milliseconds( 25 ) );
		}

		s_media.shutdown( );
	}



	/* ---- render thread ---- */

	ID3D11Texture2D* s_art_texture     = nullptr;
	ID3D11ShaderResourceView* s_art    = nullptr;
	std::atomic< bool > s_art_released{ false };

	void release_art( )
	{
		safe_release( s_art );
		safe_release( s_art_texture );
	}

	void update_art( )
	{
		std::vector< unsigned char > pixels{ };
		if ( !s_media.take_art( pixels ) )
			return;

		release_art( );
		if ( pixels.size( ) == static_cast< std::size_t >( k_art_side * k_art_side * 4 ) &&
		     !n_extras::create_texture( k_art_side, k_art_side, false, pixels.data( ), k_art_side * 4, &s_art_texture, &s_art ) )
			n_extras::log( "MEDIA: art texture create failed" );
	}

	std::tuple< ImFont*, ImFont*, float > media_player_fonts( )
	{
		ImFont* title  = nullptr;
		ImFont* artist = nullptr;
		float size     = 0.f;

		const auto pick = [ & ]( const e_font_names bold, const e_font_names regular ) {
			title  = g_render.m_fonts[ bold ];
			artist = g_render.m_fonts[ regular ];
		};

		switch ( GET_VARIABLE( g_variables.m_watermark_style, int ) ) {
		case 1: pick( e_font_names::font_name_kamibebra_bold_13, e_font_names::font_name_kamibebra_13 ); break;
		case 3: pick( e_font_names::font_name_clarity_inter_semibold_14, e_font_names::font_name_clarity_inter_semibold_14 ); break;
		case 4:
		case 7: pick( e_font_names::font_name_tahoma_12, e_font_names::font_name_tahoma_12 ); break;
		case 5: pick( e_font_names::font_name_interwebz_calibri, e_font_names::font_name_interwebz_calibri ); break;
		case 6: pick( e_font_names::font_name_havoc_tahoma_13, e_font_names::font_name_havoc_tahoma_13 ); break;
		case 8: pick( e_font_names::font_name_airflow_14, e_font_names::font_name_airflow_14 ); break;
		case 9: pick( e_font_names::font_name_evolve_bold_16, e_font_names::font_name_evolve_16 ); break;
		case 10: pick( e_font_names::font_name_legendware_verdana_12, e_font_names::font_name_legendware_verdana_12 ); break;
		case 11:
			pick( e_font_names::font_name_interium_droid_24, e_font_names::font_name_interium_droid_24 );
			size = 16.f;
			break;
		case 12: pick( e_font_names::font_name_skebob_arial_12, e_font_names::font_name_skebob_arial_12 ); break;
		case 13: pick( e_font_names::font_name_cumidere_tahoma_16, e_font_names::font_name_cumidere_tahoma_16 ); break;
		case 14:
			pick( e_font_names::font_name_illusory_tahoma_13, e_font_names::font_name_illusory_tahoma_13 );
			size = 12.f;
			break;
		case 15: pick( e_font_names::font_name_lumi_rubik_16, e_font_names::font_name_lumi_rubik_16 ); break;
		case 16: pick( e_font_names::font_name_tahoma_bd_12, e_font_names::font_name_tahoma_bd_12 ); break;
		case 17: pick( e_font_names::font_name_dna_montserrat_15, e_font_names::font_name_dna_montserrat_15 ); break;
		case 18: pick( e_font_names::font_name_dna_pt_root_bold_15, e_font_names::font_name_dna_pt_root_bold_15 ); break;
		case 19: pick( e_font_names::font_name_cucumber_tahoma_14, e_font_names::font_name_cucumber_tahoma_14 ); break;
		case 20: pick( e_font_names::font_name_howeweware_minecraft_14, e_font_names::font_name_howeweware_minecraft_14 ); break;
		case 21:
			pick( e_font_names::font_name_gamesense_sf_bold_15, e_font_names::font_name_gamesense_sf_bold_15 );
			size = 13.f;
			break;
		case 22: pick( e_font_names::font_name_millionware_tahoma_11, e_font_names::font_name_millionware_tahoma_11 ); break;
		case 23: pick( e_font_names::font_name_lobotomy_bold_13, e_font_names::font_name_lobotomy_bold_13 ); break;
		case 24: pick( e_font_names::font_name_grimoire_tahoma_bd_11, e_font_names::font_name_grimoire_tahoma_bd_11 ); break;
		case 25: pick( e_font_names::font_name_datashell_verdana_bd_12, e_font_names::font_name_datashell_verdana_bd_12 ); break;
		case 26: pick( e_font_names::font_name_tahoma_12, e_font_names::font_name_tahoma_12 ); break;
		case 27: pick( e_font_names::font_name_primordial_tahoma_13, e_font_names::font_name_primordial_tahoma_13 ); break;
		default: break;
		}

		if ( !title || !artist ) {
			pick( e_font_names::font_name_verdana_bd_11, e_font_names::font_name_verdana_11 );
			size = 0.f;
		}

		return { title, artist, size };
	}

	n_misc::media_look_t media_player_look( const int style )
	{
		constexpr ImU32 white = IM_COL32( 255, 255, 255, 255 );

		const ImVec4 accent_v = ImGui::GetStyleColorVec4( ImGuiCol_::ImGuiCol_Accent );
		const ImU32 accent    = ImGui::ColorConvertFloat4ToU32( ImVec4( accent_v.x, accent_v.y, accent_v.z, 1.f ) );

		switch ( style ) {
		case 1: {
			const c_color& stroke = GET_VARIABLE( g_variables.m_watermark_kami_outline_color, c_color );
			const ImU32 main =
				GET_VARIABLE( g_variables.m_watermark_kami_text_color_like_stroke, bool ) ? IM_COL32( stroke[ 0 ], stroke[ 1 ], stroke[ 2 ], 255 ) : white;
			return { true, main, IM_COL32( 146, 144, 145, 255 ), 0 };
		}
		case 2: return { false, white, white, 1 };
		case 3: return { true, accent, IM_COL32( 255, 255, 255, 150 ), 0 };
		case 4: return { true, white, white, 1 };
		case 5: return { false, white, white, 2 };
		case 7: return { true, IM_COL32( 255, 255, 255, 150 ), IM_COL32( 255, 255, 255, 150 ), 0 };
		default: {
			n_misc::media_look_t look{ true, white, accent, 0 };
			n_misc::media_player_donor_look( style, look );
			return look;
		}
		}
	}



	void draw_media_player( )
	{
		if ( !GET_VARIABLE( g_variables.m_media_player, bool ) )
			return;

		if ( g_ctx.m_width <= 0 || g_ctx.m_height <= 0 )
			return;

		update_art( );

		if ( !s_media.m_has_media )
			return;

		const auto [ title_font, artist_font, size_override ] = media_player_fonts( );
		if ( !title_font || !artist_font )
			return;

		/* interwebz vgui raster lives in f_hud watermark.cpp: imgui calibri ( csgo's own gdi fallback ) */
		const int style = GET_VARIABLE( g_variables.m_watermark_style, int );

		const float title_px  = size_override > 0.f ? size_override : title_font->FontSize;
		const float artist_px = size_override > 0.f ? size_override : artist_font->FontSize;

		const auto measure = [ & ]( ImFont* font, const float px, const std::string& text ) { return font->CalcTextSizeA( px, FLT_MAX, 0.f, text.c_str( ) ); };

		/* Fixed top-right; avoid overlapping the watermark when both are in that corner. */
		constexpr int position = 0; // fixed top-right placement
		const bool from_bottom = position >= 3 && position <= 5;
		const bool centered    = position >= 6;
		const int align        = position == 0 || position == 5 || position == 7 ? 2 : position == 1 || position == 4 || position == 6 ? 0 : 1;
		const float margin     = 8.f;
		const float screen_w = static_cast< float >( g_ctx.m_width ), mid_x = screen_w * 0.5f;
		const ImVec4 wm_box  = n_misc::g_watermark_box;
		const bool wm_column = wm_box.z > wm_box.x && wm_box.y < g_ctx.m_height * 0.5f &&
		                       ( align == 2 ? wm_box.z > mid_x : align == 0 ? wm_box.x < mid_x : wm_box.x < mid_x && wm_box.z > mid_x );
		const bool under_wm  = !from_bottom && !centered && wm_column;
		const float anchor_x = align == 1 ? mid_x : align == 2 ? ( under_wm ? wm_box.z : screen_w - margin ) : ( under_wm ? wm_box.x : margin );
		const float anchor_y = from_bottom ? g_ctx.m_height - margin : centered ? g_ctx.m_height * 0.5f : under_wm ? wm_box.w + 4.f : margin;
		const auto left_of   = [ & ]( const float w ) { return align == 0 ? anchor_x : align == 1 ? anchor_x - w * 0.5f : anchor_x - w; };
		const auto top_of    = [ & ]( const float h ) { return from_bottom ? anchor_y - h : centered ? std::floor( anchor_y - h * 0.5f ) : anchor_y; };

		const auto title  = g_utilities.truncate_utf8( s_media.get_title( ), 64 );
		const auto artist = g_utilities.truncate_utf8( s_media.get_artist( ), 64 );

		if ( title.empty( ) )
			return;

		const n_misc::media_look_t look = media_player_look( style );
		const int bare_fx               = look.m_fx == 2 || look.m_fx == 3 ? look.m_fx : 1;
		const int fx                    = bare_fx;

		static constexpr ImVec2 outline[ 8 ] = { { -1.f, -1.f }, { 0.f, -1.f }, { 1.f, -1.f }, { -1.f, 0.f }, { 1.f, 0.f }, { -1.f, 1.f }, { 0.f, 1.f }, { 1.f, 1.f } };

		const auto put = [ & ]( ImDrawList* list, const int effect, ImFont* font, const float px, const ImVec2 pos, const ImU32 color, const std::string& text ) {
			const ImU32 black = color & IM_COL32_A_MASK;

			if ( effect == 1 )
				list->AddText( font, px, ImVec2( pos.x + 1.f, pos.y + 1.f ), black, text.c_str( ) );
			else if ( effect == 3 )
				list->AddText( font, px, ImVec2( pos.x - 1.f, pos.y + 1.f ), black, text.c_str( ) );
			else if ( effect == 2 )
				for ( const auto& offset : outline )
					list->AddText( font, px, ImVec2( pos.x + offset.x, pos.y + offset.y ), black, text.c_str( ) );

			list->AddText( font, px, pos, color, text.c_str( ) );
		};

		constexpr float art_size = 30.f, bar_height = 1.f, row_gap = 4.f;



		const auto art = static_cast< ImTextureID >( s_art );

		/* Compact art-and-text layout. */
		const auto title_size  = measure( title_font, title_px, title );
		const auto artist_size = measure( artist_font, artist_px, artist );

		constexpr float padding = 0.f, min_width = 0.f;

		constexpr bool progress_bar = true;


		const float art_gap      = ( std::max )( padding, 6.f );
		const float art_offset_x = art_size + art_gap;

		const float text_col_w = ( std::max )( title_size.x, artist_size.x );
		const float text_col_h = title_size.y + row_gap + artist_size.y;

		const float content_h = ( std::max )( art_size, text_col_h );

		const float width  = ( std::max )( text_col_w + art_offset_x + padding * 2.f, min_width );
		const float height = padding + content_h + ( progress_bar ? row_gap + bar_height : 0.f ) + padding;

		const float pos_x = std::floor( left_of( width ) );
		const float pos_y = top_of( height );

		const auto draw_list = ImGui::GetForegroundDrawList( );


		const auto accent_color = static_cast< ImColor >( ImGui::GetColorU32( ImGuiCol_::ImGuiCol_Accent ) );

		const bool left_side = align == 0;
		const float art_x    = left_side ? pos_x + padding : pos_x + width - padding - art_size;
		const float art_y    = pos_y + padding + ( content_h - art_size ) * 0.5f;

		if ( art ) {
			draw_list->AddImageRounded( art, ImVec2( art_x, art_y ), ImVec2( art_x + art_size, art_y + art_size ), ImVec2( 0.f, 0.f ), ImVec2( 1.f, 1.f ), IM_COL32_WHITE,
			                            2.f );
		} else {
			// Keep the cover-art slot present even when the active source has no thumbnail.
			draw_list->AddRectFilled( ImVec2( art_x, art_y ), ImVec2( art_x + art_size, art_y + art_size ), IM_COL32( 31, 35, 45, 255 ), 3.f );
			const float cx = art_x + art_size * 0.5f, cy = art_y + art_size * 0.5f;
			draw_list->AddCircleFilled( ImVec2( cx - 3.f, cy + 4.f ), 3.f, accent_color, 12 );
			draw_list->AddCircleFilled( ImVec2( cx + 5.f, cy + 2.f ), 3.f, accent_color, 12 );
			draw_list->AddLine( ImVec2( cx - 0.5f, cy + 4.f ), ImVec2( cx - 0.5f, cy - 7.f ), accent_color, 2.f );
			draw_list->AddLine( ImVec2( cx + 7.5f, cy + 2.f ), ImVec2( cx + 7.5f, cy - 9.f ), accent_color, 2.f );
			draw_list->AddLine( ImVec2( cx - 0.5f, cy - 7.f ), ImVec2( cx + 7.5f, cy - 9.f ), accent_color, 2.f );
		}

		const float text_left  = art_x + art_size + art_gap;
		const float text_right = art_x - art_gap;
		const float text_top   = pos_y + padding + ( content_h - text_col_h ) * 0.5f;

		const ImVec2 title_pos( left_side ? text_left : text_right - title_size.x, text_top );
		const ImVec2 artist_pos( left_side ? text_left : text_right - artist_size.x, text_top + title_size.y + row_gap );

		put( draw_list, fx, title_font, title_px, title_pos, look.m_title, title );
		put( draw_list, fx, artist_font, artist_px, artist_pos, look.m_artist, artist );

		if ( progress_bar ) {
			const float bar_x     = pos_x + padding;
			const float bar_y     = pos_y + padding + content_h + row_gap;
			const float bar_width = pos_x + width - padding - bar_x;

			draw_list->AddRectFilled( ImVec2( bar_x, bar_y ), ImVec2( bar_x + bar_width, bar_y + bar_height ), IM_COL32( 60, 60, 60, 255 ), 1.f );
			draw_list->AddRectFilled( ImVec2( bar_x, bar_y ), ImVec2( bar_x + bar_width * s_media.get_progress( ), bar_y + bar_height ), accent_color, 1.f );
		}


	}

	void stop_threads( )
	{
		s_stop = true;
		for ( std::thread* thread : { &s_media_thread } )
			if ( thread->joinable( ) )
				thread->join( );
	}
}

bool extras_media_has_media( ) { return s_media.m_has_media; }
std::string extras_media_title( ) { return s_media.get_title( ); }
std::string extras_media_artist( ) { return s_media.get_artist( ); }

void n_extras_media::setup( )
{
	s_stop         = false;
	s_art_released = false;
	s_media_thread      = std::thread( media_thread );
}

void n_extras_media::shutdown( )
{
	stop_threads( );

	/* the render thread frees the art inside Present ( draw data may still point at it ); fallback after 1 s */
	for ( int i = 0; i < 100 && !s_art_released; i++ )
		Sleep( 10 );
	if ( !s_art_released ) {
		release_art( );
		s_art_released = true;
	}
}

void n_extras_media::on_frame_stage( int ) { }
void n_extras_media::on_override_view( CViewSetup* ) { }

void n_extras_media::on_paint( )
{
	if ( g_ctx.m_unloading )
		return;
}

void n_extras_media::on_render( ImDrawList* )
{
	if ( g_ctx.m_unloading ) {
		if ( !s_art_released ) {
			release_art( );
			s_art_released = true;
		}
		return;
	}
	/* one panel = one stretch block: laid out in screen px, dpi scaled with "dpi scale panels" */
	const auto block = g_render.begin_stretch_block( ImGui::GetForegroundDrawList( ) );
	draw_media_player( );
	g_render.end_stretch_block( block );
}

void n_extras_media::on_create_move( CUserCmd* ) { }
void n_extras_media::on_event( void*, const char* ) { }
void n_extras_media::on_level_init( const char* ) { }
void n_extras_media::on_level_shutdown( ) { }
