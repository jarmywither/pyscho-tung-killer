#include "menu_internal.h"
#include "menu_esp_preview.h"
#include "menu_esp_state.h"
#include "minesweeper.h"
#include "color_curve.h"
#include "../../ext/imgui/imgui_impl_dx11.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <cmath>
#include <format>
#include <string>
#include <vector>

static const std::string& build_date_text( )
{
	static const std::string text = [ ]( ) -> std::string {
		static constexpr const char* months[ ] = { "jan", "feb", "mar", "apr", "may", "jun", "jul", "aug", "sep", "oct", "nov", "dec" };

		HMODULE module = nullptr;
		if ( GetModuleHandleExA( GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		                         reinterpret_cast< LPCSTR >( &build_date_text ), &module ) ) {
			const auto dos = reinterpret_cast< const IMAGE_DOS_HEADER* >( module );
			if ( dos->e_magic == IMAGE_DOS_SIGNATURE ) {
				const auto nt = reinterpret_cast< const IMAGE_NT_HEADERS* >( reinterpret_cast< const std::uint8_t* >( module ) + dos->e_lfanew );
				std::tm local           = { };
				const std::time_t stamp = nt->FileHeader.TimeDateStamp;
				if ( nt->Signature == IMAGE_NT_SIGNATURE && localtime_s( &local, &stamp ) == 0 )
					return std::format( "{} {} {}", local.tm_mday, months[ local.tm_mon ], local.tm_year + 1900 );
			}
		}

		const std::string date = __DATE__;
		const int month        = static_cast< int >( std::string( "JanFebMarAprMayJunJulAugSepOctNovDec" ).find( date.substr( 0, 3 ) ) / 3 );
		return std::format( "{} {} {}", std::stoi( date.substr( 4, 2 ) ), months[ month ], date.substr( 7, 4 ) );
	}( );
	return text;
}

void modulation_row( const char* label, const std::uint32_t enable_variable, const std::uint32_t color_variable,
                            const std::uint32_t brightness_variable )
{
	ImGui::Checkbox( label, &GET_VARIABLE( enable_variable, bool ) );

	if ( !GET_VARIABLE( enable_variable, bool ) )
		return;

	char picker_id[ 64 ] = { }, slider_id[ 64 ] = { };
	std::snprintf( picker_id, sizeof( picker_id ), "##%s color picker", label );
	std::snprintf( slider_id, sizeof( slider_id ), "brightness##%s", label );

	ImGui::SameLine( );
	ImGui::ColorEdit4( picker_id, &GET_VARIABLE( color_variable, c_color ), color_picker_alpha_flags );

	ImGui::SliderFloat( slider_id, &GET_VARIABLE( brightness_variable, float ), 0.f, 400.f, "%.0f%%", ImGuiSliderFlags_AlwaysClamp );
}

void draw_color_correction_curves( )
{
	std::vector< float >* channels[ 4 ] = {
		&GET_VARIABLE( g_variables.m_color_correction_curve_points, std::vector< float > ),
		&GET_VARIABLE( g_variables.m_color_correction_curve_red_points, std::vector< float > ),
		&GET_VARIABLE( g_variables.m_color_correction_curve_green_points, std::vector< float > ),
		&GET_VARIABLE( g_variables.m_color_correction_curve_blue_points, std::vector< float > ),
	};

	n_color_curve::curve_t curves[ 4 ];
	for ( int channel = 0; channel < 4; channel++ )
		curves[ channel ] = n_color_curve::load( *channels[ channel ] );

	static constexpr ImU32 line_colors[ 4 ] = { IM_COL32( 220, 185, 85, 230 ), IM_COL32( 255, 80, 80, 230 ), IM_COL32( 80, 210, 80, 230 ),
		                                        IM_COL32( 80, 130, 255, 230 ) };
	static constexpr ImU32 dim_colors[ 4 ]  = { IM_COL32( 180, 150, 60, 80 ), IM_COL32( 200, 60, 60, 80 ), IM_COL32( 60, 170, 60, 80 ),
		                                        IM_COL32( 60, 100, 200, 80 ) };

	static const char* const labels[ 4 ] = { "master", "red", "green", "blue" };

	static int active_channel = 0;
	static int dragged_point  = -1;

	ImGui::Label( "curves" );

	const float row_width = ImGui::GetRowFrameWidth( );

	if ( ImGui::Combo( "channel##color correction curve", &active_channel, labels, 4 ) )
		dragged_point = -1;

	const float graph_height = row_width * 0.65f;
	const ImVec2 origin      = ImVec2( ImGui::GetRowFrameLeft( ), ImGui::GetCursorScreenPos( ).y );

	n_color_curve::curve_t& active = curves[ active_channel ];

	const auto to_screen = [ & ]( const float x, const float y ) {
		return ImVec2( origin.x + x * row_width, origin.y + ( 1.f - y ) * graph_height );
	};

	ImGui::InvisibleButton( "##color correction curve", ImVec2( row_width, graph_height ) );

	const bool hovered = ImGui::IsItemHovered( );
	const ImVec2 mouse = ImGui::GetMousePos( );
	const float mouse_x = ( mouse.x - origin.x ) / row_width;
	const float mouse_y = 1.f - ( mouse.y - origin.y ) / graph_height;

	// one hit test drives grab, add and remove, so they never disagree on the point under the mouse
	int hit            = -1;
	float hit_distance = FLT_MAX;
	for ( int i = 0; i < active.m_count; i++ ) {
		const ImVec2 point   = to_screen( active.m_x[ i ], active.m_y[ i ] );
		const float distance = ImSqrt( ImLengthSqr( ImVec2( mouse.x - point.x, mouse.y - point.y ) ) );
		if ( distance < hit_distance ) {
			hit_distance = distance;
			hit          = i;
		}
	}

	const bool on_point = hovered && hit_distance <= 11.f;
	bool changed        = false;

	const bool active_item = ImGui::IsItemActive( );

	if ( active_item && ImGui::IsMouseClicked( ImGuiMouseButton_Left ) )
		dragged_point = on_point ? hit : n_color_curve::add_point( active, mouse_x, mouse_y );

	if ( active_item && dragged_point >= 0 && dragged_point < active.m_count && ImGui::IsMouseDown( ImGuiMouseButton_Left ) ) {
		n_color_curve::move_point( active, dragged_point, mouse_x, mouse_y );
		changed = true;
	}

	if ( !active_item || !ImGui::IsMouseDown( ImGuiMouseButton_Left ) )
		dragged_point = -1;

	if ( on_point && ImGui::IsMouseClicked( ImGuiMouseButton_Right ) ) {
		n_color_curve::remove_point( active, hit );
		dragged_point = -1;
		hit           = -1;
		changed       = true;
	}

	if ( changed )
		n_color_curve::store( active, *channels[ active_channel ] );

	ImDrawList* draw_list = ImGui::GetWindowDrawList( );

	const ImVec2 bottom_right = ImVec2( origin.x + row_width, origin.y + graph_height );

	draw_list->AddRectFilled( origin, bottom_right, IM_COL32( 14, 14, 18, 220 ), 4.f );
	draw_list->AddRect( origin, bottom_right, IM_COL32( 65, 65, 75, 200 ), 4.f );

	for ( int i = 1; i < 4; i++ ) {
		const float x = origin.x + row_width * i * 0.25f;
		const float y = origin.y + graph_height * i * 0.25f;

		draw_list->AddLine( ImVec2( x, origin.y ), ImVec2( x, bottom_right.y ), IM_COL32( 45, 45, 55, 130 ) );
		draw_list->AddLine( ImVec2( origin.x, y ), ImVec2( bottom_right.x, y ), IM_COL32( 45, 45, 55, 130 ) );
	}

	draw_list->AddLine( ImVec2( origin.x, bottom_right.y ), ImVec2( bottom_right.x, origin.y ), IM_COL32( 55, 55, 70, 160 ) );

	static constexpr int segments = 96;
	ImVec2 line[ segments + 1 ];

	for ( int pass = 0; pass < 2; pass++ ) {
		for ( int channel = 0; channel < 4; channel++ ) {
			const bool selected = channel == active_channel;
			if ( selected != ( pass == 1 ) || ( !selected && n_color_curve::is_identity( curves[ channel ] ) ) )
				continue;

			for ( int i = 0; i <= segments; i++ ) {
				const float x = static_cast< float >( i ) / segments;
				line[ i ]     = to_screen( x, n_color_curve::evaluate( curves[ channel ], x ) );
			}

			draw_list->AddPolyline( line, segments + 1, selected ? line_colors[ channel ] : dim_colors[ channel ], ImDrawFlags_None,
			                        selected ? 1.5f : 1.f );
		}
	}

	for ( int i = 0; i < active.m_count; i++ ) {
		const ImVec2 point = to_screen( active.m_x[ i ], active.m_y[ i ] );
		const bool lit     = dragged_point == i || ( on_point && hit == i );

		draw_list->AddCircleFilled( point, 4.5f, lit ? IM_COL32( 255, 255, 255, 255 ) : line_colors[ active_channel ] );
		draw_list->AddCircle( point, 4.5f, IM_COL32( 255, 255, 255, 140 ) );
	}

	ImGui::Dummy( ImVec2( row_width, 2.f ) );

	if ( dragged_point >= 0 && dragged_point < active.m_count )
		ImGui::TextDisabled( "%s   in %3d   out %3d", labels[ active_channel ], static_cast< int >( active.m_x[ dragged_point ] * 255.f + 0.5f ),
		                     static_cast< int >( active.m_y[ dragged_point ] * 255.f + 0.5f ) );
	else if ( hovered )
		ImGui::TextDisabled( "left add / drag, right remove" );
	else
		ImGui::TextDisabled( "%s   %d points", labels[ active_channel ], active.m_count );

	if ( ImGui::Button( "reset channel##color correction curve", ImVec2( -1.f, 15.f ) ) )
		channels[ active_channel ]->assign( n_color_curve::config_size, -1.f );

	if ( ImGui::Button( "reset curves##color correction curve", ImVec2( -1.f, 15.f ) ) ) {
		for ( auto* channel : channels )
			channel->assign( n_color_curve::config_size, -1.f );
	}
}

void reset_color_correction( )
{
	GET_VARIABLE( g_variables.m_color_correction_exposure, float )         = 0.f;
	GET_VARIABLE( g_variables.m_color_correction_red, float )              = 1.f;
	GET_VARIABLE( g_variables.m_color_correction_green, float )            = 1.f;
	GET_VARIABLE( g_variables.m_color_correction_blue, float )             = 1.f;
	GET_VARIABLE( g_variables.m_color_correction_hue, float )              = 0.f;
	GET_VARIABLE( g_variables.m_color_correction_saturation, float )       = 1.f;
	GET_VARIABLE( g_variables.m_color_correction_contrast, float )         = 1.f;
	GET_VARIABLE( g_variables.m_color_correction_temperature, float )      = 0.f;
	GET_VARIABLE( g_variables.m_color_correction_levels_in_black, float )  = 0.f;
	GET_VARIABLE( g_variables.m_color_correction_levels_in_white, float )  = 1.f;
	GET_VARIABLE( g_variables.m_color_correction_levels_gamma, float )     = 1.f;
	GET_VARIABLE( g_variables.m_color_correction_levels_out_black, float ) = 0.f;
	GET_VARIABLE( g_variables.m_color_correction_levels_out_white, float ) = 1.f;
	GET_VARIABLE( g_variables.m_color_correction_highlights, float )       = 0.f;
	GET_VARIABLE( g_variables.m_color_correction_shadows, float )          = 0.f;

	GET_VARIABLE( g_variables.m_color_correction_curve_points, std::vector< float > ).assign( n_color_curve::config_size, -1.f );
	GET_VARIABLE( g_variables.m_color_correction_curve_red_points, std::vector< float > ).assign( n_color_curve::config_size, -1.f );
	GET_VARIABLE( g_variables.m_color_correction_curve_green_points, std::vector< float > ).assign( n_color_curve::config_size, -1.f );
	GET_VARIABLE( g_variables.m_color_correction_curve_blue_points, std::vector< float > ).assign( n_color_curve::config_size, -1.f );
}

void save_popup( const char* str_id, bool& open, const ImVec2& window_size, const std::function< void( ) >& fn )
{
	if ( !open )
		return;

	ImGuiContext& g = *GImGui;

	const auto hashed_str_id = ImHashStr( str_id );
	const auto text_size     = g_render.menu_font( true )->CalcTextSizeA(
        g_render.menu_font( true )->FontSize, FLT_MAX, 0.f, str_id );

	const ImColor accent_color = ImGui::GetColorU32( ImGuiCol_::ImGuiCol_Accent );

	// open once per request; click away closes it -> drop request, no reopen at mouse
	const ImGuiID shown_id = ImGui::GetID( str_id );
	ImGuiStorage* storage  = ImGui::GetStateStorage( );
	if ( !storage->GetBool( shown_id ) ) {
		ImGui::OpenPopup( str_id );
		storage->SetBool( shown_id, true );
	}

	ImGui::SetNextWindowSize( window_size );

	if ( !ImGui::BeginPopup( str_id ) ) {
		open = false;
		storage->SetBool( shown_id, false );
		return;
	}

	g_menu.popup_live( ImGui::GetCurrentWindow( )->ID );

	{
		const auto draw_list = ImGui::GetWindowDrawList( );
		const ImVec2 position = ImGui::GetWindowPos( ), size = ImGui::GetWindowSize( );

		auto text_animation = ImAnimationHelper( hashed_str_id, ImGui::GetIO( ).DeltaTime );
		ImGui::PushClipRect( position, ImVec2( position.x + size.x, position.y + size.y ), false );
		ImGui::PushClipRect( ImVec2( position ), ImVec2( position.x + size.x, position.y + 20.f ), false );
		draw_list->AddRectFilled( ImVec2( position ), ImVec2( position.x + size.x, position.y + 20.f ), ImGui::GetColorU32( ImGuiCol_MenuBand ),
		                          g.Style.WindowRounding - 2.f, ImDrawFlags_RoundCornersTop );
		ImGui::PopClipRect( );
		draw_list->AddRect( position, ImVec2( position.x + size.x, position.y + size.y ), ImGui::GetColorU32( ImGuiCol_MenuOutline ),
		                    g.Style.WindowRounding - 2.f );
		text_animation.Update( ImGui::IsMouseHoveringRect( position, ImVec2( position.x + size.x, position.y + size.y ) ) ? 3.f : -2.f, 1.f, 0.5f,
		                       1.f );
		ImGui::PopClipRect( );
		const ImColor text_color = ImGui::GetColorU32( ImGuiCol_Text );
		draw_list->AddText( g_render.menu_font( true ), g_render.menu_font( true )->FontSize,
		                    ImVec2( position.x + ( size.x - text_size.x ) / 2.f, position.y + ( 20.f - text_size.y ) / 2.f ),
		                    ImColor( text_color.Value.x, text_color.Value.y, text_color.Value.z,
		                             text_color.Value.w * text_animation.AnimationData->second ), str_id );
		RenderFadedGradientLine( draw_list, ImVec2( position.x, position.y + 20.f ), ImVec2( size.x, 1.f ),
		                         ImColor( accent_color.Value.x, accent_color.Value.y, accent_color.Value.z ) );
		ImGui::SetCursorPosY( ImGui::GetCursorPosY( ) + 20.f );
	

		fn( );

		if ( !open ) {
			ImGui::CloseCurrentPopup( );
			storage->SetBool( shown_id, false );
		}

		ImGui::EndPopup( );
	}
}

/* search results: a page's own columns + groups collapse into the result group it is drawn in */
static bool s_menu_flat = false;
static bool s_menu_kamibebra = false;

void menu_columns_begin( )
{
	if ( s_menu_flat )
		return;

	const ImVec2 avail = ImGui::GetContentRegionAvail( );
	const float column_gap = s_menu_kamibebra ? 15.f : ImGui::GetStyle( ).ItemSpacing.x;
	const float column_height = avail.y - ( s_menu_kamibebra ? 0.f : menu_bottom_band_height );
	const float width = ImFloor( ( avail.x - column_gap ) / 2.f );
	ImGui::BeginChild( "left column", ImVec2( width, column_height ), false, ImGuiWindowFlags_NoBackground, false );
}

void menu_columns_next( )
{
	if ( s_menu_flat )
		return;

	ImGui::EndChild( );
	if ( s_menu_kamibebra )
		ImGui::SameLine( 0.f, 15.f );
	else
		ImGui::SameLine( );
	const float right_height = ImGui::GetContentRegionAvail( ).y - ( s_menu_kamibebra ? 0.f : menu_bottom_band_height );
	ImGui::BeginChild( "right column", ImVec2( 0.f, right_height ), false, ImGuiWindowFlags_NoBackground, false );
}

void menu_columns_end( )
{
	if ( !s_menu_flat )
		ImGui::EndChild( );
}

bool menu_group_begin( const char* name )
{
	if ( s_menu_flat ) {
		ImGui::PushID( name );
		return true;
	}

	const float height = ImGui::GetStateStorage( )->GetFloat( ImGui::GetID( name ), 40.f );
	return ImGui::BeginChild( name, ImVec2( 0.f, height ), true,
	                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse, true );
}

void menu_group_end( )
{
	if ( s_menu_flat ) {
		ImGui::PopID( );
		return;
	}

	ImGuiWindow* const group = ImGui::GetCurrentWindow( );
	if ( !group->SkipItems ) {
		const float height = ImMax( group->DC.CursorMaxPos.y - group->DC.CursorStartPos.y + group->WindowPadding.y * 2.f, 1.f );
		group->ParentWindow->StateStorage.SetFloat( group->ChildId, height );
	}
	ImGui::EndChild( );
}

constexpr float menu_anim_duration = 0.12f;

static bool menu_owns_window( ImGuiWindow* window, ImGuiWindow* root )
{
	for ( int depth = 0; window && depth < 32; ++depth, window = window->ParentWindow ) {
		if ( window == root )
			return true;
	}

	return false;
}

void n_menu::impl_t::popup_live( ImGuiID window_id )
{
	for ( popup_fade_t& popup : this->m_popups ) {
		if ( popup.m_window_id == window_id ) {
			popup.m_live = true;
			return;
		}
	}

	this->m_popups.push_back( { window_id, 0.f, true, nullptr } );
}

static bool window_drawn( const ImGuiWindow* window )
{
	return window && window->Active && !window->Hidden && window->DrawList;
}

float n_menu::impl_t::fade_draw_lists( ImVector< ImDrawList* >& out, ImVector< faded_list_t >& popups )
{
	out.resize( 0 );
	popups.resize( 0 );

	ImGuiWindow* root = ImGui::FindWindowByName( ( "botox-ui" ) );

	/* popups: 2x the menu speed; drawn = copy list as ghost, closed = ghost fades out */
	const float step  = ImMin( ImGui::GetIO( ).DeltaTime, 1.f / 30.f ) / ( menu_anim_duration * 0.5f );
	const bool shown  = this->m_anim_progress > 0.f && window_drawn( root );

	for ( int i = 0; i < this->m_popups.Size; ) {
		popup_fade_t& popup = this->m_popups[ i ];
		ImGuiWindow* window = ImGui::FindWindowByID( popup.m_window_id );

		if ( shown && popup.m_live && window_drawn( window ) ) {
			popup.m_alpha = ImMin( popup.m_alpha + step, 1.f );

			if ( !popup.m_ghost )
				popup.m_ghost = IM_NEW( ImDrawList )( window->DrawList->_Data );

			popup.m_ghost->CmdBuffer = window->DrawList->CmdBuffer;
			popup.m_ghost->IdxBuffer = window->DrawList->IdxBuffer;
			popup.m_ghost->VtxBuffer = window->DrawList->VtxBuffer;
			popup.m_ghost->Flags     = window->DrawList->Flags;
			popup.m_ghost_tex_gen    = ImGui_ImplDX11_FontTextureGeneration( );
		} else if ( !shown || !popup.m_live )
			popup.m_alpha = shown ? popup.m_alpha - step : 0.f;

		/* live but hidden = imgui auto-fit frame, hold at 0 */
		if ( popup.m_alpha <= 0.f && !( shown && popup.m_live ) ) {
			if ( popup.m_ghost )
				IM_DELETE( popup.m_ghost );

			this->m_popups.erase( this->m_popups.Data + i );
			continue;
		}

		++i;
	}

	const float opacity = ImClamp( GET_VARIABLE( g_variables.m_menu_opacity, int ), 50, 100 ) / 100.f;

	/* !shown already emptied m_popups above */
	if ( !shown || ( this->m_anim_progress >= 0.999f && this->m_popups.empty( ) && opacity >= 1.f ) )
		return 1.f;

	const float menu_fade = ImSaturate( this->m_anim_progress ) * opacity;

	ImGuiWindow* web          = ImGui::FindWindowByName( "Web##websurf" );
	ImGuiWindow* minesweeper  = ImGui::FindWindowByName( Minesweeper_WindowName( ) );
	ImGuiWindow* esp_preview  = ImGui::FindWindowByName( "botox-esp-preview" );

	ImGuiContext& g = *GImGui;

	for ( ImGuiWindow* window : g.Windows ) {
		if ( !window->Active || window->Hidden ||
		     !( menu_owns_window( window, root ) || ( web && menu_owns_window( window, web ) ) ||
		        ( minesweeper && menu_owns_window( window, minesweeper ) ) || ( esp_preview && menu_owns_window( window, esp_preview ) ) ) )
			continue;

		ImDrawList* list = window->DrawList;

		if ( !list || out.contains( list ) )
			continue;

		const popup_fade_t* owner = nullptr;

		for ( const popup_fade_t& popup : this->m_popups ) {
			if ( popup.m_live && menu_owns_window( window, ImGui::FindWindowByID( popup.m_window_id ) ) )
				owner = &popup;
		}

		if ( owner )
			popups.push_back( { list, menu_fade * owner->m_alpha } );
		else
			out.push_back( list );
	}

	for ( popup_fade_t& popup : this->m_popups ) {
		/* a font / dpi atlas swap since the copy ( config load from this very popup reloads fonts ) freed the ghost's
		   texture: drawing it rebinds a dead d3d texture = double free, c0000374. drop it, the fade just ends */
		if ( popup.m_ghost && popup.m_ghost_tex_gen != ImGui_ImplDX11_FontTextureGeneration( ) )
			IM_DELETE( std::exchange( popup.m_ghost, nullptr ) );

		if ( !popup.m_live && popup.m_ghost )
			popups.push_back( { popup.m_ghost, menu_fade * popup.m_alpha } );

		popup.m_live = false;
	}

	return menu_fade;
}

/* boot screen blur on the background list, fades at the menu's speed. samples the backbuffer when its callback replays,
   so only what the list drew before this call blurs: game, cod4 + mc hud, esp. cheat panels after it stay sharp.
   once per imgui frame: the queued call (draw_cached_data) wins, on_end_scene's call is the fallback */
void n_menu::impl_t::draw_background_blur( )
{
	static int drawn_frame = -1;
	if ( std::exchange( drawn_frame, ImGui::GetFrameCount( ) ) == ImGui::GetFrameCount( ) )
		return;

	static float fade = 0.f;

	const float step = ImMin( ImGui::GetIO( ).DeltaTime, 1.f / 30.f ) / menu_anim_duration;
	const bool want  = this->m_opened && GET_VARIABLE( g_variables.m_menu_blur, bool );
	fade             = g_ctx.m_eject_requested ? 0.f : ImClamp( fade + ( want ? step : -step ), 0.f, 1.f );

	if ( fade <= 0.f )
		return;

	ImDrawList* const list = ImGui::GetBackgroundDrawList( );
	const float amount     = ImClamp( GET_VARIABLE( g_variables.m_menu_blur_amount, float ), 0.f, 100.f ) / 100.f;
	const float darken     = ImClamp( GET_VARIABLE( g_variables.m_menu_blur_darken, float ), 0.f, 100.f ) / 100.f;

	screen_blur_fullscreen_smooth( list, IM_COL32( 255, 255, 255, static_cast< int >( fade * 255.f + 0.5f ) ), amount );
	if ( darken > 0.f )
		list->AddRectFilled( ImVec2( 0.f, 0.f ), ImVec2( g_ctx.m_width, g_ctx.m_height ),
		                     IM_COL32( 0, 0, 0, static_cast< int >( darken * fade * 255.f + 0.5f ) ) );
}

static void kamibebra_style_apply( ImGuiStyle& style )
{
	const auto set = [ & ]( const ImGuiCol slot, const ImU32 color ) { style.Colors[ slot ] = ImGui::ColorConvertU32ToFloat4( color ); };

	set( ImGuiCol_WindowBg, IM_COL32( 16, 16, 16, 255 ) );
	set( ImGuiCol_ChildBg, IM_COL32( 16, 16, 16, 255 ) );
	set( ImGuiCol_PopupBg, IM_COL32( 20, 20, 20, 255 ) );
	set( ImGuiCol_Text, IM_COL32( 230, 230, 230, 255 ) );
	set( ImGuiCol_TextDisabled, IM_COL32( 128, 128, 128, 255 ) );
	set( ImGuiCol_MenuBand, IM_COL32( 16, 16, 16, 255 ) );
	set( ImGuiCol_MenuFrame, IM_COL32( 13, 13, 13, 255 ) );
	set( ImGuiCol_MenuOutline, IM_COL32( 13, 13, 13, 255 ) );
	set( ImGuiCol_MenuWindowOutline, IM_COL32( 11, 11, 11, 255 ) );

	style.WindowRounding = 6.f;
	style.FrameRounding = 4.f;
	style.PopupRounding = 6.f;
	style.ChildRounding = 4.f;
	style.ScrollbarRounding = 3.f;
	style.GrabRounding = 2.f;
	style.TabRounding = 2.f;
	style.WindowPadding = ImVec2( 8.f, 8.f );
	style.FramePadding = ImVec2( 4.f, 3.f );
	style.ItemSpacing = ImVec2( 8.f, 6.f );
	style.ItemInnerSpacing = ImVec2( 8.f, 4.f );
	style.ScrollbarSize = 12.f;
	style.GrabMinSize = 10.f;
	style.FrameBorderSize = 1.f;

	set( ImGuiCol_FrameBg, IM_COL32( 13, 13, 13, 255 ) );
	set( ImGuiCol_FrameBgHovered, IM_COL32( 30, 30, 30, 255 ) );
	set( ImGuiCol_FrameBgActive, IM_COL32( 35, 35, 35, 255 ) );
	set( ImGuiCol_TitleBg, IM_COL32( 15, 15, 15, 255 ) );
	set( ImGuiCol_TitleBgActive, IM_COL32( 15, 15, 15, 255 ) );
	set( ImGuiCol_TitleBgCollapsed, IM_COL32( 15, 15, 15, 255 ) );
	set( ImGuiCol_MenuBarBg, IM_COL32( 20, 20, 20, 255 ) );
	set( ImGuiCol_ScrollbarBg, IM_COL32( 15, 15, 15, 255 ) );
	set( ImGuiCol_ScrollbarGrab, IM_COL32( 60, 60, 60, 255 ) );
	set( ImGuiCol_ScrollbarGrabHovered, IM_COL32( 80, 80, 80, 255 ) );
	set( ImGuiCol_ScrollbarGrabActive, IM_COL32( 100, 100, 100, 255 ) );
	set( ImGuiCol_SliderGrab, IM_COL32( 80, 80, 80, 255 ) );
	set( ImGuiCol_SliderGrabActive, IM_COL32( 100, 100, 100, 255 ) );
	set( ImGuiCol_Button, IM_COL32( 20, 20, 20, 255 ) );
	set( ImGuiCol_ButtonHovered, IM_COL32( 25, 25, 25, 255 ) );
	set( ImGuiCol_ButtonActive, IM_COL32( 30, 30, 30, 255 ) );
	set( ImGuiCol_Header, IM_COL32( 20, 20, 20, 255 ) );
	set( ImGuiCol_HeaderHovered, IM_COL32( 50, 50, 50, 255 ) );
	set( ImGuiCol_HeaderActive, IM_COL32( 45, 45, 45, 255 ) );
	set( ImGuiCol_Separator, IM_COL32( 0, 0, 0, 255 ) );
	set( ImGuiCol_SeparatorHovered, IM_COL32( 60, 60, 60, 255 ) );
	set( ImGuiCol_SeparatorActive, IM_COL32( 80, 80, 80, 255 ) );
	set( ImGuiCol_ResizeGrip, IM_COL32( 80, 80, 80, 255 ) );
	set( ImGuiCol_ResizeGripHovered, IM_COL32( 100, 100, 100, 255 ) );
	set( ImGuiCol_ResizeGripActive, IM_COL32( 120, 120, 120, 255 ) );
	set( ImGuiCol_Tab, IM_COL32( 20, 20, 20, 255 ) );
	set( ImGuiCol_TabHovered, IM_COL32( 40, 40, 40, 255 ) );
	set( ImGuiCol_TabActive, IM_COL32( 25, 25, 25, 255 ) );
	set( ImGuiCol_TabUnfocused, IM_COL32( 20, 20, 20, 255 ) );
	set( ImGuiCol_TabUnfocusedActive, IM_COL32( 25, 25, 25, 255 ) );
	set( ImGuiCol_TableHeaderBg, IM_COL32( 25, 25, 25, 255 ) );
	set( ImGuiCol_TableBorderStrong, IM_COL32( 30, 30, 30, 255 ) );
	set( ImGuiCol_TableBorderLight, IM_COL32( 25, 25, 25, 255 ) );
	set( ImGuiCol_TableRowBg, IM_COL32( 20, 20, 20, 255 ) );
	set( ImGuiCol_TableRowBgAlt, IM_COL32( 15, 15, 15, 255 ) );
	set( ImGuiCol_TextSelectedBg, IM_COL32( 40, 40, 40, 255 ) );
	set( ImGuiCol_Border, IM_COL32( 13, 13, 13, 255 ) );
	set( ImGuiCol_BorderShadow, IM_COL32( 0, 0, 0, 0 ) );
	set( ImGuiCol_PlotLines, IM_COL32( 100, 100, 100, 255 ) );
	set( ImGuiCol_PlotLinesHovered, IM_COL32( 120, 120, 120, 255 ) );
	set( ImGuiCol_PlotHistogram, IM_COL32( 150, 150, 150, 255 ) );
	set( ImGuiCol_PlotHistogramHovered, IM_COL32( 170, 170, 170, 255 ) );
	set( ImGuiCol_DragDropTarget, IM_COL32( 255, 255, 0, 255 ) );
	set( ImGuiCol_NavHighlight, IM_COL32( 80, 80, 80, 255 ) );
	set( ImGuiCol_NavWindowingHighlight, IM_COL32( 255, 255, 255, 255 ) );
	set( ImGuiCol_NavWindowingDimBg, IM_COL32( 0, 0, 0, 128 ) );
	set( ImGuiCol_ModalWindowDimBg, IM_COL32( 0, 0, 0, 128 ) );

	g_render.m_menu_font_slots[ 0 ] = e_font_names::font_name_kamibebra_13;
	g_render.m_menu_font_slots[ 1 ] = e_font_names::font_name_kamibebra_bold_13;
	g_menu_aventum = false;
	g_menu_cloude = false;
	s_menu_kamibebra = true;
}

struct menu_tab_t {
	const char* m_name;
	std::vector< const char* > m_pages;
};

/* Local feature-page order retained under the Kamibebra navigation/content layout. */
static const menu_tab_t k_menu_tabs[ ] = {
	{ "aimbot", { "main" } },
	{ "visuals", { "esp", "world", "screen", "images" } },
	{ "movement", { "main", "indicators", "recorder" } },
	{ "misc", { "main", "player list", "cvars", "servers" } },
	{ "inventory", { "weapons", "player" } },
	{ "fonts", { "indicators", "esp", "chud hud", "default hud", "net graph" } },
	{ "settings", { "main", "lua" } },
};
static constexpr int k_menu_tab_count = static_cast< int >( IM_ARRAYSIZE( k_menu_tabs ) );

static void draw_kamibebra_menu( n_menu::impl_t& menu )
{
	constexpr float window_width = 850.f;
	constexpr float window_height = 582.f;
	constexpr float sidebar_width = 200.f;
	constexpr float tab_x_inset = 13.f;
	constexpr float tab_width = 175.f;
	constexpr float tab_height = 30.f;
	constexpr float text_inset = 37.f;

	ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoCollapse |
	                                ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoSavedSettings;
	if ( menu.m_anim_progress < 0.999f )
		window_flags |= ImGuiWindowFlags_NoInputs;

	ImGui::SetNextWindowSize( ImVec2( window_width, window_height ), ImGuiCond_Always );
	const ImVec2 display_size = ImGui::GetIO( ).DisplaySize;
	ImGui::SetNextWindowPos( ImVec2( display_size.x * 0.5f, display_size.y * 0.5f ), ImGuiCond_Always, ImVec2( 0.5f, 0.5f ) );
	if ( !ImGui::Begin( "botox-ui", nullptr, window_flags ) ) {
		ImGui::End( );
		return;
	}

	menu.m_search_focus = false;
	ImGuiWindow* const window = ImGui::GetCurrentWindow( );
	ImDrawList* const draw = window->DrawList;
	ImDrawList* const background = ImGui::GetBackgroundDrawList( );
	const ImVec2 position = window->Pos;
	const ImVec2 size = window->Size;
	const ImVec2 maximum( position.x + size.x, position.y + size.y );
	const bool can_click = menu.m_anim_progress >= 0.999f;
	ImFont* const font = g_render.m_fonts[ e_font_names::font_name_kamibebra_13 ];
	ImFont* const icon_font = g_render.m_fonts[ e_font_names::font_name_kamibebra_icon_14 ];
	ImFont* const sidebar_icon_font = g_render.m_fonts[ e_font_names::font_name_kamibebra_sidebar_icon_14 ];
	ImFont* const label_font = font ? font : g_render.menu_font( false );

	/* Source frame: 200 px left rail, 650 px main panel, 6 px corners and the two inner strokes. */
	const ImVec2 rail_max( position.x + sidebar_width, maximum.y );
	const ImVec2 main_min( position.x + sidebar_width, position.y );
	const ImVec2 main_max( maximum.x, maximum.y );
	background->AddRectFilled( position, rail_max, IM_COL32( 16, 16, 16, 255 ), 6.f, ImDrawFlags_RoundCornersLeft );
	background->AddRect( position, rail_max, IM_COL32( 11, 11, 11, 255 ), 6.f, ImDrawFlags_RoundCornersLeft, 1.f );
	background->AddRect( ImVec2( position.x + 1.f, position.y + 1.f ), ImVec2( rail_max.x - 1.f, rail_max.y - 1.f ),
	                     IM_COL32( 25, 25, 25, 50 ), 7.f, ImDrawFlags_RoundCornersLeft, 1.f );
	background->AddRectFilled( main_min, main_max, IM_COL32( 13, 13, 13, 255 ), 6.f, ImDrawFlags_RoundCornersRight );
	background->AddRect( main_min, main_max, IM_COL32( 11, 11, 11, 255 ), 6.f, ImDrawFlags_RoundCornersRight, 1.f );
	background->AddRect( ImVec2( main_min.x + 1.f, main_min.y + 1.f ), ImVec2( main_max.x - 1.f, main_max.y - 1.f ),
	                     IM_COL32( 20, 20, 20, 30 ), 7.f, ImDrawFlags_RoundCornersRight, 1.f );
	background->AddRect( position, maximum, IM_COL32( 11, 11, 11, 255 ), 6.f, ImDrawFlags_RoundCornersAll, 1.f );
	background->AddRect( ImVec2( position.x + 1.f, position.y + 1.f ), ImVec2( maximum.x - 1.f, maximum.y - 1.f ),
	                     IM_COL32( 15, 15, 15, 100 ), 7.f, ImDrawFlags_RoundCornersAll, 1.f );
	background->AddLine( ImVec2( position.x + sidebar_width, position.y ), ImVec2( position.x + sidebar_width, maximum.y ),
	                     IM_COL32( 11, 11, 11, 255 ), 1.f );

	menu.m_tab = ImClamp( menu.m_tab, 0, k_menu_tab_count - 1 );
	menu.m_subtab = ImClamp( menu.m_subtab, 0, ImMax( static_cast< int >( k_menu_tabs[ menu.m_tab ].m_pages.size( ) ) - 1, 0 ) );
	static int last_page[ k_menu_tab_count ] = { };
	last_page[ menu.m_tab ] = menu.m_subtab;

	const auto section_label = [ & ]( const char* text, const float y ) {
		background->AddText( label_font, label_font->FontSize, ImVec2( position.x + 25.f, position.y + y ), IM_COL32( 63, 63, 63, 255 ), text );
	};

	/* Rido's groups, order, icon font assignments, and 13/30 px rail rhythm, mapped onto local page handlers. */
	struct nav_item_t {
		const char* m_name;
		const char* m_icon;
		const char* m_fallback_icon;
		int m_tab;
		int m_page; /* -1 retains that local tab's most recently selected page */
		bool m_sidebar_icon;
		float m_icon_x;
	};
	static constexpr nav_item_t combat_items[ ] = {
		{ "Aimbot", "f", "f", 0, 0, false, -20.f },
	};
	static constexpr nav_item_t player_items[ ] = {
		{ "Players", "\xEF\x83\x80", "h", 1, 0, true, -20.f },
		{ "World", "\xEE\x94\xAF", "g", 1, 1, true, -20.f },
	};
	static constexpr nav_item_t other_items[ ] = {
		{ "Other", "\xEF\x87\x9E", "e", 3, -1, true, -20.f },
		{ "Movement", "m", "m", 2, -1, false, -18.f },
		{ "Inventory", "b", "b", 4, -1, false, -20.f },
		{ "Fonts", "d", "d", 5, -1, false, -20.f },
		{ "Settings", "\xEF\x82\x93", "a", 6, -1, true, -20.f },
	};

	const auto draw_nav_group = [ & ]( const nav_item_t* items, const std::size_t count, const float y_offset ) {
		for ( std::size_t i = 0; i < count; ++i ) {
			const nav_item_t& item = items[ i ];
			const float tab_y = 143.f + static_cast< float >( i ) * tab_height - 110.f + y_offset;
			const ImVec2 tab_min( position.x + tab_x_inset, position.y + tab_y );
			const ImVec2 tab_max( position.x + tab_width, position.y + tab_y + tab_height );
			const bool hovered = can_click && ImGui::IsMouseHoveringRect( tab_min, tab_max );
			const bool visual_players = item.m_tab == 1 && item.m_page == 0;
			const bool selected = menu.m_tab == item.m_tab &&
			                      ( item.m_tab != 1 || ( item.m_page == 1 ? menu.m_subtab == 1 : ( visual_players && menu.m_subtab != 1 ) ) );

			if ( !selected && hovered )
				draw->AddRectFilled( tab_min, tab_max, IM_COL32( 18, 18, 18, 255 ), 2.f, ImDrawFlags_RoundCornersAll );
			if ( selected )
				draw->AddRectFilled( tab_min, tab_max, IM_COL32( 23, 23, 23, 255 ), 2.f, ImDrawFlags_RoundCornersAll );

			const ImVec2 text_position( position.x + tab_x_inset + text_inset, position.y + tab_y + 7.f );
			const ImU32 text_color = selected ? IM_COL32( 245, 245, 245, 255 )
			                                  : hovered ? IM_COL32( 200, 200, 200, 255 ) : IM_COL32( 160, 160, 160, 255 );
			draw->AddText( label_font, label_font->FontSize, text_position, text_color, item.m_name );

			ImFont* const requested_icon_font = item.m_sidebar_icon ? sidebar_icon_font : icon_font;
			ImFont* const safe_icon_font = requested_icon_font ? requested_icon_font : label_font;
			const char* const icon_text = requested_icon_font ? item.m_icon : item.m_fallback_icon;
			constexpr float tab_icon_scale = 0.92f;
			const float icon_draw_size = safe_icon_font->FontSize * tab_icon_scale;
			const float icon_align_y = ( label_font->FontSize - icon_draw_size ) * 0.42f;
			const float icon_align_x = item.m_icon_x - ( safe_icon_font->FontSize - icon_draw_size ) * 0.2f;
			const ImU32 icon_color = selected ? IM_COL32( 220, 215, 220, 255 )
			                                  : hovered ? IM_COL32( 180, 180, 180, 255 ) : IM_COL32( 160, 160, 160, 255 );
			draw->AddText( safe_icon_font, icon_draw_size, ImVec2( text_position.x + icon_align_x, text_position.y + icon_align_y ), icon_color,
			               icon_text );

			if ( hovered && ImGui::IsMouseClicked( ImGuiMouseButton_Left ) ) {
				last_page[ menu.m_tab ] = menu.m_subtab;
				menu.m_tab = item.m_tab;
				const int page = item.m_page >= 0 ? item.m_page : last_page[ item.m_tab ];
				menu.m_subtab = ImClamp( page, 0, ImMax( static_cast< int >( k_menu_tabs[ item.m_tab ].m_pages.size( ) ) - 1, 0 ) );
				last_page[ item.m_tab ] = menu.m_subtab;
				menu.m_search[ 0 ] = '\0';
			}
		}
	};

	section_label( "Combat", 20.f );
	section_label( "Players", 70.f );
	section_label( "Other", 150.f );
	draw_nav_group( combat_items, IM_ARRAYSIZE( combat_items ), 0.f );
	draw_nav_group( player_items, IM_ARRAYSIZE( player_items ), 50.f );
	draw_nav_group( other_items, IM_ARRAYSIZE( other_items ), 130.f );

	/* Local feature pages live in Rido-style content subtabs, not extra rows in the original sidebar. */
	static constexpr const char* page_labels[ k_menu_tab_count ][ 5 ] = {
		{ "Main", nullptr, nullptr, nullptr, nullptr },
		{ "Players", "World", "Screen", "Images", nullptr },
		{ "Main", "Indicators", "Recorder", nullptr, nullptr },
		{ "Main", "Player List", "Cvars", "Servers", nullptr },
		{ "Weapons", "Player", nullptr, nullptr, nullptr },
		{ "Indicators", "ESP", "CHUD HUD", "Default HUD", "Net Graph" },
		{ "Main", "Lua", nullptr, nullptr, nullptr },
	};
	const int page_count = static_cast< int >( k_menu_tabs[ menu.m_tab ].m_pages.size( ) );
	const bool show_page_tabs = !menu.m_search[ 0 ] && page_count > 1;
	if ( show_page_tabs ) {
		float cursor_x = position.x + 220.f;
		const float tabs_y = position.y + 10.f;
		constexpr float page_tab_height = 22.f;
		constexpr float page_tab_rounding = 4.f;
		for ( int page = 0; page < page_count; ++page ) {
			const char* const label = page_labels[ menu.m_tab ][ page ];
			const ImVec2 text_size = label_font->CalcTextSizeA( label_font->FontSize, FLT_MAX, 0.f, label );
			const float width = text_size.x + 22.f;
			const ImVec2 tab_min( cursor_x, tabs_y );
			const ImVec2 tab_max( cursor_x + width, tabs_y + page_tab_height );
			const bool hovered = can_click && ImGui::IsMouseHoveringRect( tab_min, tab_max );
			const bool selected = menu.m_subtab == page;

			const ImColor fill = selected ? ImColor( 23, 23, 23, 255 )
			                              : hovered ? ImColor( 18, 18, 18, 255 ) : ImColor( 14, 14, 14, 220 );
			const ImColor outline = selected ? ImColor( 255, 255, 255, 28 ) : ImColor( 33, 33, 33, 255 );
			const ImColor text = selected ? ImColor( 245, 245, 245, 255 )
			                             : hovered ? ImColor( 205, 205, 205, 255 ) : ImColor( 150, 150, 150, 255 );
			draw->AddRectFilled( tab_min, tab_max, fill, page_tab_rounding, ImDrawFlags_RoundCornersAll );
			draw->AddRect( tab_min, tab_max, outline, page_tab_rounding, ImDrawFlags_RoundCornersAll, 1.f );
			draw->AddText( label_font, label_font->FontSize,
			               ImVec2( tab_min.x + ( width - text_size.x ) * 0.5f,
			                       tab_min.y + ( page_tab_height - text_size.y ) * 0.5f - 1.f ),
			               text, label );

			if ( hovered && ImGui::IsMouseClicked( ImGuiMouseButton_Left ) ) {
				menu.m_subtab = page;
				last_page[ menu.m_tab ] = page;
				menu.m_search[ 0 ] = '\0';
			}
			cursor_x += width + 8.f;
		}
	}

	/* Search/eject are local project actions; the original Scale control is intentionally not ported. */
	ImGui::SetCursorScreenPos( ImVec2( position.x + 13.f, position.y + 414.f ) );
	ImGui::SetNextItemWidth( 162.f );
	ImGui::PushStyleVar( ImGuiStyleVar_FrameRounding, 2.f );
	ImGui::PushStyleVar( ImGuiStyleVar_FramePadding, ImVec2( 6.f, 3.f ) );
	ImGui::InputTextWithHint( "##kamibebra-search", "search", menu.m_search, sizeof( menu.m_search ) );
	ImGui::PopStyleVar( 2 );

	static bool open_eject_popup = false;
	ImGui::SetCursorScreenPos( ImVec2( position.x + 13.f, position.y + 447.f ) );
	ImGui::PushStyleVar( ImGuiStyleVar_FrameRounding, 2.f );
	ImGui::PushStyleColor( ImGuiCol_Button, ImGui::ColorConvertU32ToFloat4( IM_COL32( 20, 20, 20, 255 ) ) );
	ImGui::PushStyleColor( ImGuiCol_ButtonHovered, ImGui::ColorConvertU32ToFloat4( IM_COL32( 25, 25, 25, 255 ) ) );
	ImGui::PushStyleColor( ImGuiCol_ButtonActive, ImGui::ColorConvertU32ToFloat4( IM_COL32( 30, 30, 30, 255 ) ) );
	if ( ImGui::Button( "eject", ImVec2( 162.f, 24.f ) ) )
		open_eject_popup = true;
	ImGui::PopStyleColor( 3 );
	ImGui::PopStyleVar( );
	if ( open_eject_popup ) {
		save_popup( "eject confirmation", open_eject_popup, ImVec2( 220.f, -1.f ), [ & ]( ) {
			if ( ImGui::Button( "yes", ImVec2( ( ImGui::GetRowFrameWidth( ) - 14.f ) * 0.5f, 15.f ) ) ) {
				open_eject_popup = false;
				menu.m_opened = false;
				g_ctx.m_eject_requested = true;
			}
			ImGui::SameLine( );
			if ( ImGui::Button( "no", ImVec2( -1.f, 15.f ) ) )
				open_eject_popup = false;
		} );
	}

	/* Source Accent label/swatch coordinates (46,520) and (152,519); its Scale icon/slider is excluded. */
	background->AddText( label_font, label_font->FontSize, ImVec2( position.x + 46.f, position.y + 520.f ), IM_COL32( 160, 160, 160, 255 ), "Accent" );
	c_color& accent = GET_VARIABLE( g_variables.m_accent, c_color );
	const ImVec2 swatch_min( position.x + 152.f, position.y + 519.f );
	const ImVec2 swatch_max( swatch_min.x + 22.f, swatch_min.y + 16.f );
	background->AddRectFilled( swatch_min, swatch_max, accent.get_u32( 255 ), 3.f );
	background->AddRect( swatch_min, swatch_max, IM_COL32( 50, 50, 50, 200 ), 3.f, ImDrawFlags_RoundCornersAll, 1.f );
	if ( can_click && ImRect( swatch_min, swatch_max ).Contains( ImGui::GetIO( ).MousePos ) && ImGui::IsMouseClicked( ImGuiMouseButton_Left ) )
		ImGui::OpenPopup( "##kamibebra-accent-popup" );
	if ( ImGui::BeginPopup( "##kamibebra-accent-popup" ) ) {
		float color[ 4 ] = { accent.get< 0 >( ) / 255.f, accent.get< 1 >( ) / 255.f, accent.get< 2 >( ) / 255.f, accent.get< 3 >( ) / 255.f };
		if ( ImGui::ColorPicker4( "##kamibebra-accent-picker", color,
		                          ImGuiColorEditFlags_NoSidePreview | ImGuiColorEditFlags_NoSmallPreview | ImGuiColorEditFlags_NoInputs |
		                              ImGuiColorEditFlags_PickerHueBar ) )
			accent = c_color( static_cast< int >( color[ 0 ] * 255.f ), static_cast< int >( color[ 1 ] * 255.f ),
			                  static_cast< int >( color[ 2 ] * 255.f ), static_cast< int >( color[ 3 ] * 255.f ) );
		ImGui::EndPopup( );
	}

	const bool draw_search_results = menu.m_search[ 0 ] != '\0';
	const float content_top = show_page_tabs && !draw_search_results ? 40.f : 0.f;
	constexpr float content_height = 515.f;
	ImGui::SetCursorScreenPos( ImVec2( position.x + 215.f, position.y + content_top ) );
	ImGui::PushStyleVar( ImGuiStyleVar_WindowPadding, ImVec2( 0.f, 0.f ) );
	ImGui::PushStyleVar( ImGuiStyleVar_ChildBorderSize, 0.f );
	const bool content_visible = ImGui::BeginChild( "##kamibebra-content", ImVec2( 615.f, content_height ), false,
	                                                ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar |
	                                                    ImGuiWindowFlags_NoScrollWithMouse );
	if ( content_visible ) {
		if ( draw_search_results )
			menu.search_page( );
		else {
			ImGui::PushID( menu.m_tab * 16 + menu.m_subtab );
			menu.draw_tab( );
			ImGui::PopID( );
		}
	}
	ImGui::EndChild( );
	ImGui::PopStyleVar( 2 );

	const ImVec2 menu_pos = window->Pos;
	ImGui::End( );

	float side_x = menu_pos.x + size.x + 10.f;
	if ( menu.m_tab == 1 && menu.m_subtab == 0 && !menu.m_search[ 0 ] && GET_VARIABLE( g_variables.m_players_preview, bool ) )
		side_x += draw_esp_preview_window( ImVec2( side_x, menu_pos.y ), menu.m_anim_progress >= 0.999f ) + 10.f;

	const MsSettings minesweeper = { &GET_VARIABLE( g_variables.m_minesweeper, bool ),       &GET_VARIABLE( g_variables.m_minesweeper_night, bool ),
	                                 &GET_VARIABLE( g_variables.m_minesweeper_difficulty, int ), &GET_VARIABLE( g_variables.m_minesweeper_width, int ),
	                                 &GET_VARIABLE( g_variables.m_minesweeper_height, int ),   &GET_VARIABLE( g_variables.m_minesweeper_mines, int ) };
	Minesweeper_Draw( minesweeper, g_render.menu_font( true ), g_render.m_fonts[ e_font_names::font_name_minesweeper_19 ],
	                  menu.m_anim_progress >= 0.999f, ImVec2( side_x, menu_pos.y ) );
}

const char* menu_build_date( )
{
	return build_date_text( ).c_str( );
}

void n_menu::impl_t::on_end_scene( )
{
	ImGui::GetStyle( ).Colors[ ImGuiCol_::ImGuiCol_Accent ] = GET_VARIABLE( g_variables.m_accent, c_color ).get_vec4( );

	image_pick_apply( );

	/* eject snaps shut: init thread releases the module at once, never under a menu frame */
	if ( g_ctx.m_eject_requested )
		this->m_anim_progress = 0.f;
	else {
		/* linear in real time; hitch cap keeps one long frame from skipping the fade */
		const float step = ImMin( ImGui::GetIO( ).DeltaTime, 1.f / 30.f ) / menu_anim_duration;
		this->m_anim_progress = ImClamp( this->m_anim_progress + ( this->m_opened ? step : -step ), 0.f, 1.f );
	}

	/* fallback: paint_traverse queues the blur under the cheat panels; no queue replay this frame -> draw it here */
	this->draw_background_blur( );
	if ( !this->m_opened && this->m_anim_progress <= 0.f )
		return;

	/* Kamibebra is the only menu. Normalize legacy config indices rather than exposing a style changer. */
	GET_VARIABLE( g_variables.m_menu_style, int ) = 0;

	/* Menu colors/fonts are global while drawn; restore them before the next HUD/overlay panel. */
	struct style_scope_t {
		ImGuiStyle m_saved = ImGui::GetStyle( );
		style_scope_t( )
		{
			kamibebra_style_apply( ImGui::GetStyle( ) );
			ImGui::PushFont( g_render.menu_font( false ) );
		}
		~style_scope_t( )
		{
			ImGui::PopFont( );
			ImGui::GetStyle( ) = this->m_saved;
			g_render.m_menu_font_slots[ 0 ] = e_font_names::font_name_verdana_11;
			g_render.m_menu_font_slots[ 1 ] = e_font_names::font_name_verdana_bd_11;
			g_menu_aventum = false;
			g_menu_cloude = false;
			s_menu_kamibebra = false;
		}
	} style_scope;

	draw_kamibebra_menu( *this );
}

void n_menu::impl_t::draw_tab( )
{
	switch ( this->m_tab ) {
	case 0: this->tab_aimbot( ); break;
	case 1: this->tab_visuals( ); break;
	case 2: this->tab_movement( ); break;
	case 3: this->tab_misc( ); break;
	case 4: this->tab_inventory( ); break;
	case 5: this->tab_fonts( ); break;
	case 6: this->tab_settings( ); break;
	}
}

/* every searchable page drawn through the imgui row filter. a tab with no hits last frame runs in a 1x1 probe ( never
   clipped, so it still counts ); a tab with hits gets a group. a scrolled-out group skips its items: keep its old state */
void n_menu::impl_t::search_page( )
{
	struct search_tab_t {
		const char* m_name;
		int m_tab;
		std::vector< int > m_pages;
	};

	/* skipped: recorder, points, player list, cvars, servers, lua = lists + previews, not rows */
	static const search_tab_t tabs[ ] = {
		{ "aimbot", 0, { 0 } }, { "visuals", 1, { 0, 1, 2, 3 } }, { "movement", 2, { 0, 1 } }, { "misc", 3, { 0 } },
		{ "inventory", 4, { 0, 1 } }, { "fonts", 5, { 0, 1, 2, 3, 4 } }, { "settings", 6, { 0 } },
	};

	constexpr int tab_count = static_cast< int >( IM_ARRAYSIZE( tabs ) );
	static bool hits[ tab_count ] = { };

	const int saved_tab    = this->m_tab;
	const int saved_subtab = this->m_subtab;

	const auto run = [ & ]( const search_tab_t& entry ) {
		ImGui::SetSearchFilter( this->m_search );
		s_menu_flat = true;

		for ( const int page : entry.m_pages ) {
			this->m_tab    = entry.m_tab;
			this->m_subtab = page;
			ImGui::PushID( page );
			this->draw_tab( );
			ImGui::PopID( );
		}

		s_menu_flat = false;
		const bool found = ImGui::GetSearchHits( ) > 0;
		ImGui::SetSearchFilter( nullptr );
		return found;
	};

	bool shown[ tab_count ] = { };
	std::copy( std::begin( hits ), std::end( hits ), std::begin( shown ) );

	ImGui::PushID( "search" );

	const ImVec2 cursor = ImGui::GetCursorPos( );
	ImGui::BeginChild( "##search probe", ImVec2( 1.f, 1.f ), false,
	                   ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoInputs, false );
	/* zero-area clip: probe counts rows, draws nothing */
	const ImVec2 probe_pos = ImGui::GetWindowPos( );
	ImGui::PushClipRect( probe_pos, probe_pos, true );
	for ( int i = 0; i < tab_count; i++ ) {
		if ( !shown[ i ] )
			hits[ i ] = run( tabs[ i ] );
	}
	ImGui::PopClipRect( );
	ImGui::EndChild( );
	ImGui::SetCursorPos( cursor );

	menu_columns_begin( );

	if ( std::none_of( std::begin( hits ), std::end( hits ), []( const bool hit ) { return hit; } ) )
		ImGui::TextDisabled( "nothing found" );

	for ( int column = 0; column < 2; column++ ) {
		if ( column == 1 )
			menu_columns_next( );

		for ( int i = 0, slot = 0; i < tab_count; i++ ) {
			if ( !shown[ i ] || slot++ % 2 != column )
				continue;

			if ( menu_group_begin( tabs[ i ].m_name ) )
				hits[ i ] = run( tabs[ i ] );
			menu_group_end( );
		}
	}

	menu_columns_end( );

	ImGui::PopID( );

	this->m_tab    = saved_tab;
	this->m_subtab = saved_subtab;
}
