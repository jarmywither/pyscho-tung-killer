#include "menu_internal.h"
<<<<<<< HEAD
#include "gui/widgets.h"
=======
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
#include "menu_esp_preview.h"
#include "menu_esp_state.h"
#include "color_curve.h"
#include "../../ext/imgui/imgui_impl_dx11.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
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
	menu_widgets::checkbox( label, &GET_VARIABLE( enable_variable, bool ) );

	if ( !GET_VARIABLE( enable_variable, bool ) )
		return;

	char picker_id[ 64 ] = { }, slider_id[ 64 ] = { };
	std::snprintf( picker_id, sizeof( picker_id ), "##%s color picker", label );
	std::snprintf( slider_id, sizeof( slider_id ), "brightness##%s", label );

	ImGui::SameLine( );
	menu_widgets::color( picker_id, &GET_VARIABLE( color_variable, c_color ), color_picker_alpha_flags );

	menu_widgets::slider_float( slider_id, &GET_VARIABLE( brightness_variable, float ), 0.f, 400.f, "%.0f%%", ImGuiSliderFlags_AlwaysClamp );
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

	if ( menu_widgets::combo( "channel##color correction curve", &active_channel, labels, 4 ) )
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

	ImGuiContext& g         = *GImGui;
	const ImGuiStyle& style = g.Style;

	const auto window = g.CurrentWindow;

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

		ImGui::PushClipRect( ImVec2( position ), ImVec2( position.x + size.x, position.y + 20.f ), false );

		draw_list->AddRectFilled( ImVec2( position ), ImVec2( position.x + size.x, position.y + 20.f ), ImGui::GetColorU32( ImGuiCol_MenuBand ),
		                          g.Style.WindowRounding - 2.f, ImDrawFlags_RoundCornersTop );

		ImGui::PopClipRect( );

		ImGui::PushClipRect( position, ImVec2( position.x + size.x, position.y + size.y ), false );
		draw_list->AddRect( position, ImVec2( position.x + size.x, position.y + size.y ), ImGui::GetColorU32( ImGuiCol_MenuOutline ), g.Style.WindowRounding - 2.f );

		text_animation.Update( ImGui::IsMouseHoveringRect( position, ImVec2( position.x + size.x, position.y + size.y ) ) ? 3.f : -2.f, 1.f, 0.5f,
		                       1.f );

		ImGui::PopClipRect( );

		const ImColor text_color = ImGui::GetColorU32( ImGuiCol_Text );

		draw_list->AddText(
			g_render.menu_font( true ), g_render.menu_font( true )->FontSize,
			ImVec2( position.x + ( size.x - text_size.x ) / 2.f, position.y + ( 20.f - text_size.y ) / 2.f ),
			ImColor( text_color.Value.x, text_color.Value.y, text_color.Value.z, text_color.Value.w * text_animation.AnimationData->second ),
			str_id );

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

void menu_columns_begin( )
{
	if ( g_gui_demo_style )
		menu_widgets::state( ).column = 0;
	if ( s_menu_flat )
		return;

	const float width = ImFloor( ( ImGui::GetContentRegionAvail( ).x - ImGui::GetStyle( ).ItemSpacing.x ) / 2.f );
	const float bottom_reserved = g_gui_demo_style ? 12.f : menu_bottom_band_height;
	ImGui::BeginChild( "left column", ImVec2( width, ImGui::GetContentRegionAvail( ).y - bottom_reserved ), false, ImGuiWindowFlags_NoBackground,
	                   false );
}

void menu_columns_next( )
{
	if ( g_gui_demo_style )
		menu_widgets::state( ).column = 1;
	if ( s_menu_flat )
		return;

	ImGui::EndChild( );
	ImGui::SameLine( );
	const float bottom_reserved = g_gui_demo_style ? 12.f : menu_bottom_band_height;
	ImGui::BeginChild( "right column", ImVec2( 0.f, ImGui::GetContentRegionAvail( ).y - bottom_reserved ), false, ImGuiWindowFlags_NoBackground,
	                   false );
}

void menu_columns_end( )
{
	if ( !s_menu_flat )
		ImGui::EndChild( );
}

bool menu_group_begin( const char* name )
{
	if ( g_gui_demo_style )
		menu_widgets::state( ).begin_section( g_menu.m_tab, g_menu.m_subtab, name );
	if ( s_menu_flat ) {
		ImGui::PushID( name );
		return true;
	}
	if ( g_gui_demo_style ) {
		ImGui::PushID( name );
		const float height = ImGui::GetStateStorage( )->GetFloat( ImGui::GetID( name ), 58.f );
		ImGui::PushStyleColor( ImGuiCol_ChildBg, IM_COL32( 62, 70, 55, 255 ) );
		ImGui::PushStyleColor( ImGuiCol_Border, IM_COL32( 128, 128, 128, 255 ) );
		ImGui::PushStyleVar( ImGuiStyleVar_ChildBorderSize, 1.f );
		ImGui::PushStyleVar( ImGuiStyleVar_WindowPadding, ImVec2( 7.f, 7.f ) );
		const bool visible = ImGui::BeginChild( name, ImVec2( 0.f, height ), false,
		                                        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse, false );
		if ( visible ) {
			const char* const title = name ? name : "";
			const ImVec2 title_size = ImGui::CalcTextSize( title );
			ImGui::SetCursorPosX( ImMax( ImGui::GetStyle( ).WindowPadding.x,
			                                ( ImGui::GetWindowWidth( ) - title_size.x ) * 0.5f ) );
			ImGui::TextUnformatted( title );
			ImGui::Separator( );
		}
		return visible;
	}

	const float height = ImGui::GetStateStorage( )->GetFloat( ImGui::GetID( name ), 40.f );
	return ImGui::BeginChild( name, ImVec2( 0.f, height ), true, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse, true );
}

void menu_group_end( )
{
	if ( g_gui_demo_style )
		menu_widgets::state( ).end_section( );
	if ( s_menu_flat ) {
		ImGui::PopID( );
		return;
	}
	if ( g_gui_demo_style ) {
		ImGuiWindow* const group = ImGui::GetCurrentWindow( );
		if ( !group->SkipItems ) {
			group->ParentWindow->StateStorage.SetFloat(
				group->ChildId, ImMax( group->DC.CursorMaxPos.y - group->DC.CursorStartPos.y + group->WindowPadding.y * 2.f, 1.f ) );
			const ImVec2 pos = group->Pos;
			const ImVec2 max( pos.x + group->Size.x, pos.y + group->Size.y );
			ImDrawList* const draw = group->DrawList;
			draw->AddRectFilled( pos, ImVec2( max.x, pos.y + 1.f ), IM_COL32( 0, 0, 0, 255 ) );
			draw->AddRectFilled( pos, ImVec2( pos.x + 1.f, max.y ), IM_COL32( 0, 0, 0, 255 ) );
			draw->AddRectFilled( ImVec2( pos.x, max.y - 1.f ), max, IM_COL32( 40, 46, 34, 255 ) );
			draw->AddRectFilled( ImVec2( max.x - 1.f, pos.y ), max, IM_COL32( 128, 128, 128, 255 ) );
		}
		ImGui::EndChild( );
		ImGui::PopStyleVar( 2 );
		ImGui::PopStyleColor( 2 );
		ImGui::Dummy( ImVec2( 1.f, 8.f ) );
		ImGui::PopID( );
		return;
	}

	ImGuiWindow* const group = ImGui::GetCurrentWindow( );

	/* clipped group skips items, its cursor never moves: keep the old height */
	if ( !group->SkipItems )
		group->ParentWindow->StateStorage.SetFloat(
			group->ChildId, ImMax( group->DC.CursorMaxPos.y - group->DC.CursorStartPos.y + group->WindowPadding.y * 2.f, 1.f ) );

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

	ImGuiWindow* root = ImGui::FindWindowByName( ( "rep.ceo##menu-ui" ) );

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
	ImGuiWindow* esp_preview  = ImGui::FindWindowByName( "rep-ceo-esp-preview" );

	ImGuiContext& g = *GImGui;

	for ( ImGuiWindow* window : g.Windows ) {
		if ( !window->Active || window->Hidden ||
		     !( menu_owns_window( window, root ) || ( web && menu_owns_window( window, web ) ) || ( esp_preview && menu_owns_window( window, esp_preview ) ) ) )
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

<<<<<<< HEAD
/* gui.zip is the only menu style. Legacy style table removed. */

=======
const menu_style_t k_menu_styles[ ] = {
	{ "default", IM_COL32( 10, 10, 10, 255 ), IM_COL32( 25, 25, 25, 255 ), IM_COL32( 15, 15, 15, 255 ), IM_COL32( 25, 25, 25, 255 ),
	  IM_COL32( 50, 50, 50, 100 ), IM_COL32( 50, 50, 50, 255 ), IM_COL32( 20, 20, 20, 255 ), IM_COL32( 255, 255, 255, 255 ),
	  IM_COL32( 128, 128, 128, 255 ), 5.f, 2.f, 3.f, e_font_names::font_name_verdana_11, e_font_names::font_name_verdana_bd_11 },
	{ "kamibebra", IM_COL32( 13, 13, 13, 255 ), IM_COL32( 16, 16, 16, 255 ), IM_COL32( 13, 13, 13, 255 ), IM_COL32( 16, 16, 16, 255 ),
	  IM_COL32( 33, 33, 33, 255 ), IM_COL32( 11, 11, 11, 255 ), IM_COL32( 13, 13, 13, 255 ), IM_COL32( 200, 200, 200, 255 ),
	  IM_COL32( 150, 150, 150, 255 ), 6.f, 4.f, 6.f, e_font_names::font_name_kamibebra_13, e_font_names::font_name_kamibebra_bold_13 },
	/* clarity v2 screenshot px: window 9 r5, group 13 + 31 line r3 ( title on group bg, band = child ), checkbox / search 23 + 31
	   r2, text 221 ( unchecked label = 221 @ .5 on 13 = 117 ) */
	{ "clarity v2", IM_COL32( 9, 9, 9, 255 ), IM_COL32( 13, 13, 13, 255 ), IM_COL32( 13, 13, 13, 255 ), IM_COL32( 23, 23, 23, 255 ),
	  IM_COL32( 31, 31, 31, 255 ), IM_COL32( 31, 31, 31, 255 ), IM_COL32( 13, 13, 13, 255 ), IM_COL32( 221, 221, 221, 255 ),
	  IM_COL32( 117, 117, 117, 255 ), 5.f, 2.f, 3.f, e_font_names::font_name_clarity_inter_semibold_14,
	  e_font_names::font_name_clarity_inter_bold_15, false, false, true },
	{ "lobotomy v1", IM_COL32( 15, 15, 15, 255 ), IM_COL32( 13, 13, 13, 255 ), IM_COL32( 15, 15, 15, 255 ), IM_COL32( 13, 13, 13, 255 ),
	  IM_COL32( 30, 30, 30, 255 ), IM_COL32( 30, 30, 30, 255 ), IM_COL32( 15, 15, 15, 255 ), IM_COL32( 255, 255, 255, 255 ),
	  IM_COL32( 200, 200, 200, 255 ), 0.f, 0.f, 0.f, e_font_names::font_name_menu_tahoma_9, e_font_names::font_name_menu_tahoma_bd_9 },
	{ "lobotomy v2", IM_COL32( 7, 7, 7, 255 ), IM_COL32( 10, 10, 10, 255 ), IM_COL32( 10, 10, 10, 255 ), IM_COL32( 25, 25, 25, 255 ),
	  IM_COL32( 25, 25, 25, 255 ), IM_COL32( 25, 25, 25, 255 ), IM_COL32( 7, 7, 7, 255 ), IM_COL32( 255, 255, 255, 255 ),
	  IM_COL32( 180, 180, 180, 255 ), 6.f, 2.f, 4.f, e_font_names::font_name_lobotomy_13, e_font_names::font_name_lobotomy_bold_13 },
	{ "dna", IM_COL32( 9, 9, 9, 240 ), IM_COL32( 9, 9, 9, 240 ), IM_COL32( 20, 20, 20, 153 ), IM_COL32( 13, 13, 13, 255 ),
	  IM_COL32( 26, 26, 26, 178 ), IM_COL32( 255, 255, 255, 8 ), IM_COL32( 20, 20, 20, 255 ), IM_COL32( 242, 242, 242, 255 ),
	  IM_COL32( 77, 77, 77, 217 ), 4.f, 2.f, 4.f, e_font_names::font_name_dna_montserrat_15, e_font_names::font_name_dna_pt_root_bold_15 },
	{ "gamesense", IM_COL32( 20, 20, 20, 255 ), IM_COL32( 12, 12, 12, 255 ), IM_COL32( 23, 23, 23, 255 ), IM_COL32( 35, 35, 35, 255 ),
	  IM_COL32( 10, 10, 10, 255 ), IM_COL32( 10, 10, 10, 255 ), IM_COL32( 23, 23, 23, 255 ), IM_COL32( 205, 205, 205, 255 ),
	  IM_COL32( 120, 120, 120, 255 ), 0.f, 0.f, 0.f, e_font_names::font_name_verdana_11, e_font_names::font_name_verdana_bd_11, true },
	/* primordial.bin menu: frame 41 r9 ( header + 1 px ring ), content 29, sidebar / tiles 34, widget 29 + 41 border r2,
	   tooltip 29 + 41 r2, label 210, idle value 127 */
	{ "primordial", IM_COL32( 29, 29, 29, 255 ), IM_COL32( 41, 41, 41, 255 ), IM_COL32( 34, 34, 34, 255 ), IM_COL32( 29, 29, 29, 255 ),
	  IM_COL32( 41, 41, 41, 255 ), IM_COL32( 41, 41, 41, 255 ), IM_COL32( 29, 29, 29, 255 ), IM_COL32( 210, 210, 210, 255 ),
	  IM_COL32( 127, 127, 127, 255 ), 9.f, 2.f, 2.f, e_font_names::font_name_primordial_roboto_13,
	  e_font_names::font_name_primordial_roboto_medium_13, false, true },
	/* aventum.dll ( Documents\!, payload GOVNO base 0x34500000 ) gui palette .data 0x34c3cab8..cb20, rounding 0 everywhere:
	   window 16 ( title on it ), group 19 + title + accent line on it ( band = child ), widget base 23 ( checkbox / slider
	   vertical grad 51 -> 23, button 23 / hover 51 ), outline 33 ( group ring is 22 ), combo list 19, idle label 149 =
	   text dim ( text 255 @ .5 on 19 = 137 ), active label = accent there ( widget body, not a row colour ). ring outside the
	   window = aventum_frame, so its inner border is off ( alpha 0 ). one font for every string, both slots */
	{ "aventum", IM_COL32( 16, 16, 16, 255 ), IM_COL32( 19, 19, 19, 255 ), IM_COL32( 19, 19, 19, 255 ), IM_COL32( 23, 23, 23, 255 ),
	  IM_COL32( 33, 33, 33, 255 ), IM_COL32( 0, 0, 0, 0 ), IM_COL32( 19, 19, 19, 255 ), IM_COL32( 255, 255, 255, 255 ),
	  IM_COL32( 149, 149, 149, 255 ), 0.f, 0.f, 0.f, e_font_names::font_name_aventum_verdana_14,
	  e_font_names::font_name_aventum_verdana_14, false, false, false, true },
	/* rep.ceo: source palette and square geometry from the user's gui.zip demo. */
	{ "rep.ceo", IM_COL32( 76, 88, 68, 255 ), IM_COL32( 76, 88, 68, 255 ), IM_COL32( 56, 54, 53, 255 ), IM_COL32( 76, 88, 68, 255 ),
	  IM_COL32( 62, 70, 55, 255 ), IM_COL32( 128, 128, 128, 255 ), IM_COL32( 40, 46, 34, 255 ), IM_COL32( 216, 222, 211, 255 ),
	  IM_COL32( 117, 128, 111, 255 ), 0.f, 0.f, 0.f, e_font_names::font_name_menu_tahoma_9,
	  e_font_names::font_name_menu_tahoma_bd_9, false, false, false, false },
};
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

/* aventum window render ( vfunc +0x23ebb0 -> +0x23da10 ): 4 one-px strips on the ring just outside the window, accent at the
   top-left + bottom-right corners fading to 22 ( top l->r, right b->t, left t->b, bottom r->l ), then ( 33, 33, 33 ) @
   alpha * .5 outline on the same ring */
<<<<<<< HEAD

/* aventum tab bar ( +0x240570 ): selected tab = 2 horizontal halves over its whole rect, accent alpha 0 -> 4 % -> 0 */

/* primordial look, layout untouched: black 180 line 1 px outside the r9 frame, solid accent line under the band
   ( its header line, over the faded one ) */

/* skeet look, layout untouched: 6 px frame outside the window ( 12 / 60 / 40 x3 / 60 ), 2 px bar over the band's top edge.
   bar = majorkahook g_color1..3 ( 37b1da -> cc46cd -> cce335 ), two halves; second row same rgb, half alpha */
   (removed - legacy style, gui.zip only)


=======
static void aventum_frame( ImDrawList* list, const ImVec2& pos, const ImVec2& size )
{
	const ImVec2 min( pos.x - 1.f, pos.y - 1.f ), max( pos.x + size.x + 1.f, pos.y + size.y + 1.f );
	const ImU32 accent = ImGui::GetColorU32( ImGuiCol_::ImGuiCol_Accent ), dark = IM_COL32( 22, 22, 22, 255 );

	list->PushClipRect( min, max, false );
	list->AddRectFilledMultiColor( min, ImVec2( max.x, min.y + 1.f ), accent, dark, dark, accent );
	list->AddRectFilledMultiColor( ImVec2( max.x - 1.f, min.y ), max, dark, dark, accent, accent );
	list->AddRectFilledMultiColor( min, ImVec2( min.x + 1.f, max.y ), accent, accent, dark, dark );
	list->AddRectFilledMultiColor( ImVec2( min.x, max.y - 1.f ), max, dark, accent, accent, dark );
	list->AddRect( min, max, IM_COL32( 33, 33, 33, 127 ) );
	list->PopClipRect( );
}

/* aventum tab bar ( +0x240570 ): selected tab = 2 horizontal halves over its whole rect, accent alpha 0 -> 4 % -> 0 */
static void aventum_tab_glow( ImDrawList* list, const ImVec2& pos, const ImVec2& size, const ImColor& accent, const float amount )
{
	if ( amount > 0.f )
		RenderFadedGradientLine( list, pos, size, ImColor( accent.Value.x, accent.Value.y, accent.Value.z, 0.04f * amount ) );
}

/* primordial look, layout untouched: black 180 line 1 px outside the r9 frame, solid accent line under the band
   ( its header line, over the faded one ) */
static void primordial_frame( ImDrawList* list, const ImVec2& pos, const ImVec2& size, const float band_height )
{
	const ImVec2 max( pos.x + size.x, pos.y + size.y );
	list->PushClipRect( ImVec2( pos.x - 1.f, pos.y - 1.f ), ImVec2( max.x + 1.f, max.y + 1.f ), false );
	list->AddRect( ImVec2( pos.x - 1.f, pos.y - 1.f ), ImVec2( max.x + 1.f, max.y + 1.f ), IM_COL32( 0, 0, 0, 180 ),
	               ImGui::GetStyle( ).WindowRounding + 1.f );
	list->AddRectFilled( ImVec2( pos.x, pos.y + band_height - 1.f ), ImVec2( max.x, pos.y + band_height ),
	                     ImGui::GetColorU32( ImGuiCol_::ImGuiCol_Accent ) );
	list->PopClipRect( );
}

/* skeet look, layout untouched: 6 px frame outside the window ( 12 / 60 / 40 x3 / 60 ), 2 px bar over the band's top edge.
   bar = majorkahook g_color1..3 ( 37b1da -> cc46cd -> cce335 ), two halves; second row same rgb, half alpha */
static void gamesense_frame( ImDrawList* list, const ImVec2& pos, const ImVec2& size )
{
	static constexpr int k_layers[ 6 ] = { 12, 60, 40, 40, 40, 60 };

	const ImVec2 max( pos.x + size.x, pos.y + size.y );
	list->PushClipRect( ImVec2( pos.x - 6.f, pos.y - 6.f ), ImVec2( max.x + 6.f, max.y + 6.f ), false );

	for ( int i = 0; i < 6; i++ ) {
		const float o = 6.f - static_cast< float >( i );
		list->AddRect( ImVec2( pos.x - o, pos.y - o ), ImVec2( max.x + o, max.y + o ), IM_COL32( k_layers[ i ], k_layers[ i ], k_layers[ i ], 255 ) );
	}

	const float mid = ImFloor( pos.x + size.x / 2.f );
	for ( int row = 0; row < 2; row++ ) {
		const int a    = row ? 128 : 255;
		const float y  = pos.y + 1.f + static_cast< float >( row );
		const ImU32 c1 = IM_COL32( 55, 177, 218, a ), c2 = IM_COL32( 204, 70, 205, a ), c3 = IM_COL32( 204, 227, 53, a );
		list->AddRectFilledMultiColor( ImVec2( pos.x + 1.f, y ), ImVec2( mid, y + 1.f ), c1, c2, c2, c1 );
		list->AddRectFilledMultiColor( ImVec2( mid, y ), ImVec2( max.x - 1.f, y + 1.f ), c2, c3, c3, c2 );
	}

	list->PopClipRect( );
}

const int k_menu_style_count = static_cast< int >( IM_ARRAYSIZE( k_menu_styles ) );

static void menu_style_apply( ImGuiStyle& style, const menu_style_t& s )
{
	const auto set = [ & ]( const ImGuiCol slot, const ImU32 color ) { style.Colors[ slot ] = ImGui::ColorConvertU32ToFloat4( color ); };

	set( ImGuiCol_WindowBg, s.m_window );
	set( ImGuiCol_ChildBg, s.m_child );
	set( ImGuiCol_PopupBg, s.m_popup );
	set( ImGuiCol_Text, s.m_text );
	set( ImGuiCol_TextDisabled, s.m_text_dim );
	set( ImGuiCol_MenuBand, s.m_band );
	set( ImGuiCol_MenuFrame, s.m_frame );
	set( ImGuiCol_MenuOutline, s.m_outline );
	set( ImGuiCol_MenuWindowOutline, s.m_window_outline );

	style.WindowRounding = s.m_window_rounding;
	style.FrameRounding  = s.m_frame_rounding;
	style.PopupRounding  = s.m_popup_rounding;

	g_render.m_menu_font_slots[ 0 ] = s.m_font;
	g_render.m_menu_font_slots[ 1 ] = s.m_font_bold;

	g_menu_aventum = s.m_aventum;

	/* primordial scrollbar: track 34, thumb 41 / hover 61 ( held = accent, ScrollbarEx ), round ends */
	if ( s.m_primordial ) {
		set( ImGuiCol_ScrollbarBg, IM_COL32( 34, 34, 34, 255 ) );
		set( ImGuiCol_ScrollbarGrab, IM_COL32( 41, 41, 41, 255 ) );
		set( ImGuiCol_ScrollbarGrabHovered, IM_COL32( 61, 61, 61, 255 ) );
		style.ScrollbarRounding = 9.f;
	}

	/* clarity scrollbar: grab 31 idle + hover, track alpha 1 = themed path on, nothing visible */
	if ( s.m_clarity ) {
		set( ImGuiCol_ScrollbarBg, IM_COL32( 0, 0, 0, 1 ) );
		set( ImGuiCol_ScrollbarGrab, IM_COL32( 31, 31, 31, 255 ) );
		set( ImGuiCol_ScrollbarGrabHovered, IM_COL32( 31, 31, 31, 255 ) );
	}
}

namespace
{
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
	/* Palette lifted from the supplied gui.zip demo (main.cpp). Keep the
	   app accent local to this menu rather than mutating the user's global
	   accent setting. The demo's square bevels are drawn by the native rows. */
	void apply_gui_demo_style( ImGuiStyle& style )
	{
		const auto set = [ & ]( const ImGuiCol slot, const ImU32 color ) {
			style.Colors[ slot ] = ImGui::ColorConvertU32ToFloat4( color );
		};
		const ImU32 olive = IM_COL32( 76, 88, 68, 255 );
		const ImU32 dark_olive = IM_COL32( 62, 70, 55, 255 );
		const ImU32 light = IM_COL32( 128, 128, 128, 255 );
		const ImU32 shadow = IM_COL32( 40, 46, 34, 255 );
		const ImU32 gold = IM_COL32( 196, 181, 80, 255 );
		const ImU32 text = IM_COL32( 216, 222, 211, 255 );
		const ImU32 disabled = IM_COL32( 117, 128, 111, 255 );
		const ImU32 hover = IM_COL32( 90, 106, 80, 255 );
		set( ImGuiCol_WindowBg, olive );
		set( ImGuiCol_ChildBg, olive );
		set( ImGuiCol_PopupBg, IM_COL32( 56, 54, 53, 255 ) );
		set( ImGuiCol_Border, light );
		set( ImGuiCol_BorderShadow, shadow );
		set( ImGuiCol_Text, text );
		set( ImGuiCol_TextDisabled, disabled );
		set( ImGuiCol_MenuBand, olive );
		set( ImGuiCol_MenuFrame, dark_olive );
		set( ImGuiCol_MenuOutline, light );
		set( ImGuiCol_MenuWindowOutline, shadow );
		set( ImGuiCol_FrameBg, IM_COL32( 58, 66, 51, 255 ) );
		set( ImGuiCol_FrameBgHovered, hover );
		set( ImGuiCol_FrameBgActive, olive );
		set( ImGuiCol_TitleBg, olive );
		set( ImGuiCol_TitleBgActive, olive );
		set( ImGuiCol_TitleBgCollapsed, olive );
		set( ImGuiCol_MenuBarBg, olive );
		set( ImGuiCol_ScrollbarBg, hover );
		set( ImGuiCol_ScrollbarGrab, IM_COL32( 136, 145, 128, 255 ) );
		set( ImGuiCol_ScrollbarGrabHovered, IM_COL32( 160, 170, 149, 255 ) );
		set( ImGuiCol_ScrollbarGrabActive, gold );
		set( ImGuiCol_Button, olive );
		set( ImGuiCol_ButtonHovered, hover );
		set( ImGuiCol_ButtonActive, IM_COL32( 76, 88, 68, 255 ) );
		set( ImGuiCol_Header, dark_olive );
		set( ImGuiCol_HeaderHovered, hover );
		set( ImGuiCol_HeaderActive, gold );
		set( ImGuiCol_Separator, IM_COL32( 107, 104, 101, 255 ) );
		set( ImGuiCol_SeparatorHovered, IM_COL32( 107, 104, 101, 0 ) );
		set( ImGuiCol_SeparatorActive, IM_COL32( 107, 104, 101, 0 ) );
		set( ImGuiCol_ResizeGrip, IM_COL32( 0, 0, 0, 0 ) );
		set( ImGuiCol_ResizeGripHovered, IM_COL32( 0, 0, 0, 0 ) );
		set( ImGuiCol_ResizeGripActive, IM_COL32( 0, 0, 0, 0 ) );
		set( ImGuiCol_Tab, IM_COL32( 56, 54, 53, 255 ) );
		set( ImGuiCol_TabHovered, hover );
		set( ImGuiCol_TabActive, olive );
		set( ImGuiCol_TabUnfocused, IM_COL32( 56, 54, 53, 255 ) );
		set( ImGuiCol_TabUnfocusedActive, olive );
		set( ImGuiCol_PlotLines, text );
		set( ImGuiCol_PlotLinesHovered, gold );
		set( ImGuiCol_PlotHistogram, IM_COL32( 126, 166, 75, 255 ) );
		set( ImGuiCol_PlotHistogramHovered, gold );
		set( ImGuiCol_TableHeaderBg, IM_COL32( 57, 53, 49, 255 ) );
		set( ImGuiCol_TableBorderStrong, shadow );
		set( ImGuiCol_TableBorderLight, IM_COL32( 107, 104, 101, 255 ) );
		set( ImGuiCol_TableRowBg, olive );
		set( ImGuiCol_TableRowBgAlt, IM_COL32( 70, 78, 62, 255 ) );
		set( ImGuiCol_TextSelectedBg, IM_COL32( 149, 136, 49, 255 ) );
		set( ImGuiCol_DragDropTarget, gold );
		set( ImGuiCol_CheckMark, gold );
		set( ImGuiCol_SliderGrab, IM_COL32( 127, 140, 127, 255 ) );
		set( ImGuiCol_SliderGrabActive, gold );
		set( ImGuiCol_Accent, gold );
		style.WindowRounding = 0.f;
		style.ChildRounding = 0.f;
		style.FrameRounding = 0.f;
		style.PopupRounding = 0.f;
		style.PopupBorderSize = 0.f;
		style.WindowBorderSize = 0.f;
		style.ChildBorderSize = 0.f;
		style.FrameBorderSize = 1.f;
		style.WindowPadding = ImVec2( 8.f, 8.f );
		style.FramePadding = ImVec2( 8.f, 0.f );
		style.ItemSpacing = ImVec2( 8.f, 6.f );
		style.ScrollbarSize = 0.f;
		g_render.m_menu_font_slots[ 0 ] = e_font_names::font_name_rep_demo_tahoma_15;
		g_render.m_menu_font_slots[ 1 ] = e_font_names::font_name_rep_demo_tahoma_bd_15;
	}
}

const char* menu_build_date( )
{
	return build_date_text( ).c_str( );
}

void n_menu::impl_t::on_end_scene( )
{
<<<<<<< HEAD
	// gui.zip is the single menu style; legacy config values cannot switch the UI away from it.
	GET_VARIABLE( g_variables.m_menu_style, int ) = 9;
	ImGui::GetStyle( ).Colors[ ImGuiCol_::ImGuiCol_Accent ] = GET_VARIABLE( g_variables.m_accent, c_color ).get_vec4( );
	const bool rep_layout = false;
=======
	// The supplied gui.zip is the single menu style; legacy config values cannot switch the UI away from it.
	GET_VARIABLE( g_variables.m_menu_style, int ) = 9;
	ImGui::GetStyle( ).Colors[ ImGuiCol_::ImGuiCol_Accent ] = GET_VARIABLE( g_variables.m_accent, c_color ).get_vec4( );
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

	image_pick_apply( );

	const bool menu_selected = true;
	if ( !this->m_opened || g_ctx.m_eject_requested ) {
		if ( GImGui && GImGui->OpenPopupStack.Size > 0 )
			ImGui::ClosePopupToLevel( 0, false );
	}

	/* eject snaps shut: init thread releases the module at once, never under a menu frame */
	if ( g_ctx.m_eject_requested )
		this->m_anim_progress = 0.f;
<<<<<<< HEAD
	else
		this->m_anim_progress = this->m_opened ? 1.f : 0.f;
=======
	else if ( GET_VARIABLE( g_variables.m_menu_style, int ) == 9 )
		this->m_anim_progress = this->m_opened ? 1.f : 0.f;
	else {
		/* linear in real time; hitch cap keeps one long frame from skipping the fade */
		const float step = ImMin( ImGui::GetIO( ).DeltaTime, 1.f / 30.f ) / menu_anim_duration;

		this->m_anim_progress = ImClamp( this->m_anim_progress + ( this->m_opened ? step : -step ), 0.f, 1.f );
	}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

	/* fallback: paint_traverse queues the blur under the cheat panels; no queue replay this frame -> draw it here */
	this->draw_background_blur( );

	if ( !this->m_opened && this->m_anim_progress <= 0.f )
		return;

<<<<<<< HEAD
	/* gui style is global: apply once the menu window is built */
=======
	/* style is global: hud panels read rounding/colours, so restore it once the menu window is built */
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
	struct style_scope_t {
		ImGuiStyle m_saved = ImGui::GetStyle( );
		style_scope_t( )
		{
<<<<<<< HEAD
			g_gui_demo_style = true;
			apply_gui_demo_style( ImGui::GetStyle( ) );
=======
			g_gui_demo_style = GET_VARIABLE( g_variables.m_menu_style, int ) == 9;
			menu_style_apply( ImGui::GetStyle( ),
			                  k_menu_styles[ ImClamp( GET_VARIABLE( g_variables.m_menu_style, int ), 0, k_menu_style_count - 1 ) ] );
			if ( GET_VARIABLE( g_variables.m_menu_style, int ) == 9 )
				apply_gui_demo_style( ImGui::GetStyle( ) );
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
			ImGui::PushFont( g_render.menu_font( false ) );
		}
		~style_scope_t( )
		{
			ImGui::PopFont( );
			ImGui::GetStyle( )              = this->m_saved;
			g_render.m_menu_font_slots[ 0 ] = e_font_names::font_name_verdana_11;
			g_render.m_menu_font_slots[ 1 ] = e_font_names::font_name_verdana_bd_11;
<<<<<<< HEAD
=======
			g_menu_aventum                  = false;
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
			g_gui_demo_style           = false;
		}
	} style_scope;

<<<<<<< HEAD
	const float background_height = 37.f;
	const float bottom_band_height = 12.f;
	ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoCollapse;
=======
	const bool menu_window = GET_VARIABLE( g_variables.m_menu_style, int ) == 9;
	const float background_height = menu_window ? 37.f : menu_band_height;
	const float bottom_band_height = menu_window ? 12.f : menu_bottom_band_height;
	ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoCollapse;
	if ( !menu_window )
		window_flags |= ImGuiWindowFlags_::ImGuiWindowFlags_NoResize;
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

	if ( this->m_anim_progress < 0.999f )
		window_flags |= ImGuiWindowFlags_::ImGuiWindowFlags_NoInputs;

	static float menu_last_width = -1.f, menu_last_height = -1.f;
<<<<<<< HEAD
	{
=======
	if ( menu_window ) {
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
		const ImVec2 display = ImGui::GetIO( ).DisplaySize;
		const float max_width = ImMax( 1.f, ImMin( 1400.f, display.x - 32.f ) );
		const float max_height = ImMax( 1.f, ImMin( 1100.f, display.y - 32.f ) );
		const float configured_width = GET_VARIABLE( g_variables.m_rep_menu_width, float );
		const float configured_height = GET_VARIABLE( g_variables.m_rep_menu_height, float );
		const float width = std::isfinite( configured_width ) ? ImClamp( configured_width, ImMin( 564.f, max_width ), max_width ) : 564.f;
		const float height = std::isfinite( configured_height ) ? ImClamp( configured_height, ImMin( 592.f, max_height ), max_height ) : 592.f;
		const bool apply_configured_size = menu_last_width < 0.f || std::abs( width - menu_last_width ) > 0.5f ||
		                                   std::abs( height - menu_last_height ) > 0.5f;
		if ( apply_configured_size )
			ImGui::SetNextWindowSize( ImVec2( width, height ), ImGuiCond_Always );
		ImGui::SetNextWindowSizeConstraints( ImVec2( ImMin( 564.f, max_width ), ImMin( 592.f, max_height ) ),
		                                     ImVec2( max_width, max_height ) );
<<<<<<< HEAD
=======
	} else {
		ImGui::SetNextWindowSize( ImVec2( 750.f, 640.f - ( background_height - bottom_band_height ) ), ImGuiCond_Always );
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
	}

	ImGui::Begin( ( "rep.ceo##menu-ui" ), 0, window_flags );
	{
		const auto window = ImGui::GetCurrentWindow( );

		const auto draw_list = window->DrawList;

		const auto size     = window->Size;
		const auto position = window->Pos;
<<<<<<< HEAD
		if ( true ) {
=======
		const bool rep_layout = GET_VARIABLE( g_variables.m_menu_style, int ) == 9;
		if ( rep_layout ) {
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
			const ImVec2 panel_max( position.x + size.x, position.y + size.y );
			const ImU32 olive = IM_COL32( 76, 88, 68, 255 );
			const ImU32 light = IM_COL32( 128, 128, 128, 255 );
			const ImU32 shadow = IM_COL32( 40, 46, 34, 255 );
			draw_list->PushClipRect( position, panel_max, false );
			draw_list->AddRectFilled( position, panel_max, olive );
			// Same 1 px top/left highlight and bottom/right shadow bevel as gui.zip.
			draw_list->AddRectFilled( position, ImVec2( panel_max.x, position.y + 1.f ), light );
			draw_list->AddRectFilled( position, ImVec2( position.x + 1.f, panel_max.y ), light );
			draw_list->AddRectFilled( ImVec2( position.x, panel_max.y - 1.f ), panel_max, shadow );
			draw_list->AddRectFilled( ImVec2( panel_max.x - 1.f, position.y ), panel_max, shadow );
			const ImVec2 content_min( position.x + 12.f, position.y + 37.f );
			const ImVec2 content_max( panel_max.x - 12.f, panel_max.y - 12.f );
			draw_list->AddRectFilled( content_min, content_max, olive );
			draw_list->AddRectFilled( content_min, ImVec2( content_max.x, content_min.y + 1.f ), light );
			draw_list->AddRectFilled( content_min, ImVec2( content_min.x + 1.f, content_max.y ), light );
			draw_list->AddRectFilled( ImVec2( content_min.x, content_max.y - 1.f ), content_max, shadow );
			draw_list->AddRectFilled( ImVec2( content_max.x - 1.f, content_min.y ), content_max, shadow );
			// gui.zip resize grip: preserve its three stepped, pixel-sized diagonal strokes.
			const float grip_x = panel_max.x - 4.f, grip_y = panel_max.y - 15.f;
			constexpr int grip_lengths[ 3 ] = { 11, 7, 3 };
			for ( int i = 0; i < 3; ++i ) {
				const int length = grip_lengths[ i ];
				const int offset = i * 4;
				for ( int x = -length; x <= 0; ++x )
					draw_list->AddRectFilled( ImVec2( grip_x + x, grip_y + offset - x ), ImVec2( grip_x + x + 1.f, grip_y + offset - x + 1.f ), IM_COL32( 0, 0, 0, 255 ) );
				for ( int x = 1 - length; x <= 0; ++x )
					draw_list->AddRectFilled( ImVec2( grip_x + x, grip_y + offset + 1 - x ), ImVec2( grip_x + x + 1.f, grip_y + offset + 2 - x ), IM_COL32( 135, 144, 127, 255 ) );
			}
			draw_list->PopClipRect( );
		}

		[ & ]( ) {
			ImGui::PushClipRect( ImVec2( position.x, position.y ), ImVec2( position.x + size.x, position.y + background_height ), false );
			draw_list->AddRectFilled( ImVec2( position.x, position.y ), ImVec2( position.x + size.x, position.y + background_height ),
			                          ImGui::GetColorU32( ImGuiCol_MenuBand ), ImGui::GetStyle( ).WindowRounding,
			                          ImDrawFlags_RoundCornersTop );
			ImGui::PopClipRect( );

		if ( !rep_layout )
			RenderFadedGradientLine( draw_list, ImVec2( position.x, position.y + background_height - 1.f ), ImVec2( size.x, 1.f ),
			                         ImGui::GetColorU32( ImGuiCol_::ImGuiCol_Accent ) );

			ImFont* const title_font = g_render.menu_font( rep_layout ? false : true );
			ImFont* const date_font  = g_render.menu_font( false );

			const auto title_text      = "rep.ceo";
			const std::string date_text = rep_layout ? std::string{} : " | " + build_date_text( );
			const float title_font_size = rep_layout ? 15.f : title_font->FontSize;
			const auto title_text_size = title_font->CalcTextSizeA( title_font_size, FLT_MAX, 0.f, title_text );
			const auto date_text_size  = date_font->CalcTextSizeA( date_font->FontSize, FLT_MAX, 0.f, date_text.c_str( ) );

			const float title_x = rep_layout ? position.x + 12.f
			                                 : position.x + ( ( size.x - title_text_size.x - date_text_size.x ) / 2.f );
			const float title_y = rep_layout ? position.y + 11.f : position.y + ( ( background_height - title_text_size.y ) / 2.f );
			const float date_x = title_x + title_text_size.x;

<<<<<<< HEAD
			if ( true ) {
=======
			if ( rep_layout ) {
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
				const float amp = ( 24.f - title_font_size ) * .5f;
				float x = title_x;
				const float seconds = static_cast<float>( ImGui::GetTime( ) );
				for ( const char* ch = title_text; *ch; ++ch ) {
					const char glyph[ 2 ] = { *ch, '\0' };
					const float advance = title_font->CalcTextSizeA( title_font_size, FLT_MAX, 0.f, glyph ).x;
					const float y = title_y + std::sin( seconds * 2.6f + static_cast<float>( ch - title_text ) * .5f ) * amp;
					draw_list->AddText( title_font, title_font_size, ImVec2( x + 1.f, y + 1.f ), IM_COL32( 0, 0, 0, 255 ), glyph );
					draw_list->AddText( title_font, title_font_size, ImVec2( x, y ), IM_COL32( 255, 255, 255, 255 ), glyph );
					x += advance;
				}
				const ImVec2 close_min( position.x + size.x - 36.f, position.y + 12.f );
				const ImVec2 close_max( close_min.x + 24.f, close_min.y + 24.f );
				draw_list->AddRectFilled( close_min, close_max, IM_COL32( 76, 88, 68, 255 ) );
				draw_list->AddRectFilled( close_min, ImVec2( close_max.x, close_min.y + 1.f ), IM_COL32( 128, 128, 128, 255 ) );
				draw_list->AddRectFilled( close_min, ImVec2( close_min.x + 1.f, close_max.y ), IM_COL32( 128, 128, 128, 255 ) );
				draw_list->AddRectFilled( ImVec2( close_min.x, close_max.y - 1.f ), close_max, IM_COL32( 40, 46, 34, 255 ) );
				draw_list->AddRectFilled( ImVec2( close_max.x - 1.f, close_min.y ), close_max, IM_COL32( 40, 46, 34, 255 ) );
				static constexpr const char* x_pixels[ 9 ] = { "##.....##", "###...###", ".###.###.", "..#####..", "...###...", "..#####..", ".###.###.", "###...###", "##.....##" };
				for ( int row = 0; row < 9; ++row )
					for ( int col = 0; col < 9; ++col )
						if ( x_pixels[ row ][ col ] == '#' ) {
							const ImVec2 pixel( close_min.x + 7.f + static_cast<float>( col ), close_min.y + 7.f + static_cast<float>( row ) );
							draw_list->AddRectFilled( pixel, ImVec2( pixel.x + 1.f, pixel.y + 1.f ), IM_COL32( 128, 145, 136, 255 ) );
						}
				if ( ImGui::IsWindowHovered( ) && ImGui::IsMouseHoveringRect( close_min, close_max ) && ImGui::IsMouseClicked( ImGuiMouseButton_Left ) )
					this->m_opened = false;
			} else {
				draw_list->AddText( title_font, title_font->FontSize, ImVec2( title_x, title_y ), ImGui::GetColorU32( ImGuiCol_Text ), title_text );
				draw_list->AddText( date_font, date_font->FontSize, ImVec2( date_x, title_y ), ImGui::GetColorU32( ImGuiCol_::ImGuiCol_Accent ), date_text.c_str( ) );
			}
		}( );

<<<<<<< HEAD
		if ( true ) {
=======
		if ( rep_layout ) {
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
			const ImVec2 panel_max( position.x + size.x, position.y + size.y );
			draw_list->AddRectFilled( position, ImVec2( panel_max.x, position.y + 1.f ), IM_COL32( 128, 128, 128, 255 ) );
			draw_list->AddRectFilled( position, ImVec2( position.x + 1.f, panel_max.y ), IM_COL32( 128, 128, 128, 255 ) );
			draw_list->AddRectFilled( ImVec2( position.x, panel_max.y - 1.f ), panel_max, IM_COL32( 40, 46, 34, 255 ) );
			draw_list->AddRectFilled( ImVec2( panel_max.x - 1.f, position.y ), panel_max, IM_COL32( 40, 46, 34, 255 ) );
			// Pixel resize grip from gui/grip.cpp; ImGui still owns the drag behavior.
			const float grip_x = panel_max.x - 4.f, grip_y = panel_max.y - 15.f;
			const int grip_lengths[ 3 ] = { 11, 7, 3 };
			for ( int row = 0; row < 3; ++row ) {
				const int length = grip_lengths[ row ], offset = row * 4;
				for ( int x = -length; x <= 0; ++x )
					draw_list->AddRectFilled( ImVec2( grip_x + x, grip_y + offset - x ), ImVec2( grip_x + x + 1.f, grip_y + offset - x + 1.f ), IM_COL32( 0, 0, 0, 255 ) );
				for ( int x = 1 - length; x <= 0; ++x )
					draw_list->AddRectFilled( ImVec2( grip_x + x, grip_y + offset + 1 - x ), ImVec2( grip_x + x + 1.f, grip_y + offset + 2 - x ), IM_COL32( 135, 144, 127, 255 ) );
				for ( int x = 2 - length; x <= 0; ++x )
					draw_list->AddRectFilled( ImVec2( grip_x + x, grip_y + offset + 2 - x ), ImVec2( grip_x + x + 1.f, grip_y + offset + 3 - x ), IM_COL32( 135, 144, 127, 255 ) );
			}
		}

		if ( !rep_layout ) {
			ImGui::PushClipRect( ImVec2( position.x, position.y + size.y - bottom_band_height ), ImVec2( position.x + size.x, position.y + size.y ),
			                     false );
			draw_list->AddRectFilled( ImVec2( position.x, position.y + size.y - bottom_band_height ), ImVec2( position.x + size.x, position.y + size.y ),
			                          ImGui::GetColorU32( ImGuiCol_MenuBand ), ImGui::GetStyle( ).WindowRounding, ImDrawFlags_RoundCornersBottom );
			ImGui::PopClipRect( );

			/* border after both bands: bottom fill drawn over it hid the outline */
			ImGui::PushClipRect( ImVec2( position.x, position.y ), ImVec2( position.x + size.x, position.y + size.y ), false );
			draw_list->AddRect( ImVec2( position.x, position.y ), ImVec2( position.x + size.x, position.y + size.y ),
			                    ImGui::GetColorU32( ImGuiCol_MenuWindowOutline ), ImGui::GetStyle( ).WindowRounding );
			ImGui::PopClipRect( );
		}

		if ( !rep_layout )
			RenderFadedGradientLine( draw_list, ImVec2( position.x, position.y + size.y - bottom_band_height ), ImVec2( size.x, 1.f ),
			                         ImGui::GetColorU32( ImGuiCol_::ImGuiCol_Accent ) );

<<<<<<< HEAD
		const float tab_gap = 8.f;
=======
		const menu_style_t& menu_style = k_menu_styles[ ImClamp( GET_VARIABLE( g_variables.m_menu_style, int ), 0, k_menu_style_count - 1 ) ];
		if ( menu_style.m_gamesense )
			gamesense_frame( draw_list, position, size );
		if ( menu_style.m_primordial )
			primordial_frame( draw_list, position, size, background_height );
		if ( menu_style.m_aventum )
			aventum_frame( draw_list, position, size );

		const float tab_gap = rep_layout ? 8.f : 6.f;
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
		constexpr float page_height = 17.f;

		/* page order = the case order of the tab_* switch; one page = no subtabs */
		struct menu_tab_t {
			const char* m_name;
			std::vector< const char* > m_pages;
		};

		static const menu_tab_t tabs[ ] = {
			{ "aim", { "main" } },
			{ "esp", { "esp", "world", "screen" } }, { "movement", { "main", "indicators", "recorder" } },
<<<<<<< HEAD
			{ "misc", { "main", "player list", "cvars", "servers" } },   { "inventory", { "weapons", "player" } }, { "fonts", { "indicators", "esp", "didy hud", "default hud" } },
=======
			{ "misc", { "main", "player list", "cvars", "servers" } },   { "inventory", { "weapons", "player" } }, { "fonts", { "indicators", "esp", "chud hud", "default hud", "net graph" } },
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
			{ "settings", { "main", "lua" } },
		};

		constexpr int tab_count = static_cast< int >( IM_ARRAYSIZE( tabs ) );
		const float tab_width = rep_layout ? ( size.x - 16.f - ( tab_count - 1 ) * 8.f ) / tab_count : 100.f;
		const float tab_height = rep_layout ? 25.f : 24.f;

		static int last_page[ tab_count ] = { };

		this->m_tab    = ImClamp( this->m_tab, 0, tab_count - 1 );
		this->m_subtab = ImClamp( this->m_subtab, 0, ImMax( static_cast< int >( tabs[ this->m_tab ].m_pages.size( ) ) - 1, 0 ) );

		const float sidebar_x = window->DC.CursorPos.x;
		const float sidebar_y = window->DC.CursorPos.y + background_height;
		float tab_x = rep_layout ? position.x + 12.f : sidebar_x;
		float tab_y = rep_layout ? position.y + 45.f : sidebar_y;

		ImFont* const tab_font  = g_render.menu_font( rep_layout ? false : true );
		ImFont* const page_font = g_render.menu_font( false );
		std::array<float, tab_count> rep_tab_widths{};
		float current_tab_width = tab_width;
<<<<<<< HEAD
		if ( true ) {
=======
		if ( rep_layout ) {
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
			float total = tab_gap * static_cast<float>( tab_count - 1 );
			for ( int i = 0; i < tab_count; ++i ) {
				rep_tab_widths[ i ] = tab_font->CalcTextSizeA( tab_font->FontSize, FLT_MAX, 0.f, tabs[ i ].m_name ).x + 25.f;
				total += rep_tab_widths[ i ];
			}
			const float room = size.x - 24.f;
			if ( total > room ) {
				const float factor = ( room - tab_gap * static_cast<float>( tab_count - 1 ) ) /
				                    ( total - tab_gap * static_cast<float>( tab_count - 1 ) );
				for ( float& width : rep_tab_widths ) width *= factor;
			}
		}
		const ImU32 accent      = ImGui::GetColorU32( ImGuiCol_::ImGuiCol_Accent );
		const ImColor accent_color( accent );
		const bool can_click    = ImGui::IsWindowHovered( );
		const float rounding    = rep_layout ? 0.f : ImGui::GetStyle( ).WindowRounding - 2.f;

		const auto tab_button = [ & ]( const char* name, const bool selected ) {
			const ImVec2 tab_min( tab_x, tab_y );
			const ImVec2 tab_max( tab_x + current_tab_width, tab_y + tab_height );

			const bool hovered = ImGui::IsMouseHoveringRect( tab_min, tab_max );

			const auto hashed_tab_name = ImHashStr( name );

			auto hovered_text_animation = ImAnimationHelper( hashed_tab_name + ImHashStr( "hovered-text-animation" ), ImGui::GetIO( ).DeltaTime );
			hovered_text_animation.Update( 2.f, hovered ? 2.f : -2.f, 0.5f );

			auto selected_animation = ImAnimationHelper( hashed_tab_name + ImHashStr( "selected-animation" ), ImGui::GetIO( ).DeltaTime );
			selected_animation.Update( 2.f, selected ? 2.f : -2.f );

			const float lit = selected_animation.AnimationData->second;

<<<<<<< HEAD
			if ( true ) {
=======
			if ( rep_layout ) {
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
				draw_list->AddRectFilled( tab_min, tab_max, IM_COL32( 76, 88, 68, 255 ) );
				draw_list->AddRectFilled( tab_min, ImVec2( tab_max.x, tab_min.y + 1.f ), IM_COL32( 128, 128, 128, 255 ) );
				draw_list->AddRectFilled( tab_min, ImVec2( tab_min.x + 1.f, tab_max.y ), IM_COL32( 128, 128, 128, 255 ) );
				draw_list->AddRectFilled( ImVec2( tab_min.x, tab_max.y - 1.f ), tab_max, IM_COL32( 40, 46, 34, 255 ) );
				draw_list->AddRectFilled( ImVec2( tab_max.x - 1.f, tab_min.y ), tab_max, IM_COL32( 40, 46, 34, 255 ) );
			} else {
				const ImU32 tab_fill = ImGui::GetColorU32( ImGuiCol_MenuBand );
				draw_list->AddRectFilled( tab_min, tab_max, tab_fill, rounding );
<<<<<<< HEAD
=======
				if ( menu_style.m_aventum )
					aventum_tab_glow( draw_list, tab_min, ImVec2( current_tab_width, tab_height ), accent_color, lit );
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
				draw_list->AddRect( tab_min, tab_max, ImGui::GetColorU32( ImGuiCol_MenuOutline ), rounding );
			}

			if ( !rep_layout )
				RenderFadedGradientLine( draw_list, ImVec2( tab_min.x, tab_max.y - 1.f ), ImVec2( tab_width, 1.f ),
				                         ImColor( accent_color.Value.x, accent_color.Value.y, accent_color.Value.z, lit ) );

			const auto text_size = tab_font->CalcTextSizeA( tab_font->FontSize, FLT_MAX, 0.f, name );

			/* Menu pages use Text for the selected label and Inactive Text otherwise. */
<<<<<<< HEAD
			const ImU32 idle = false ? ImGui::GetColorU32( ImGuiCol_TextDisabled )
=======
			const ImU32 idle = menu_style.m_aventum ? ImGui::GetColorU32( ImGuiCol_TextDisabled )
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
			                                        : ImGui::GetColorU32( ImGuiCol_Text, hovered_text_animation.AnimationData->second );
			const ImColor tab_text = rep_layout ? ImColor( selected ? IM_COL32( 196, 181, 80, 255 ) : IM_COL32( 255, 255, 255, 255 ) )
			                                   : ImColor::Blend( idle, accent, lit );

			draw_list->AddText( tab_font, tab_font->FontSize,
			                    ImVec2( ImFloor( tab_min.x + ( current_tab_width - text_size.x ) / 2.f ), ImFloor( tab_min.y + ( tab_height - text_size.y ) / 2.f ) ),
			                    tab_text, name );

<<<<<<< HEAD
			if ( true )
=======
			if ( rep_layout )
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
				tab_x = tab_max.x + tab_gap;
			else
				tab_y = tab_max.y + tab_gap;

			return can_click && hovered && ImGui::IsMouseClicked( ImGuiMouseButton_Left );
		};

		const auto draw_search_button = [ & ]( ) {
			const float search_width = rep_layout ? 86.f : tab_width;
			const float search_height = rep_layout ? 20.f : tab_height;
			const float search_x = rep_layout ? position.x + 20.f : tab_x;
			const float search_y = rep_layout ? position.y + 78.f : tab_y;
			const ImVec2 box_min( search_x, search_y );
			const ImVec2 box_max( search_x + search_width, search_y + search_height );
			const bool hovered = ImGui::IsMouseHoveringRect( box_min, box_max );

			if ( ImGui::IsMouseClicked( ImGuiMouseButton_Left ) )
				this->m_search_focus = can_click && hovered;

			std::size_t length = std::strlen( this->m_search );
			if ( this->m_search_focus ) {
				for ( const ImWchar c : ImGui::GetIO( ).InputQueueCharacters ) {
					if ( c >= 32 && c < 127 && length < sizeof( this->m_search ) - 1 ) {
						this->m_search[ length++ ] = static_cast< char >( c );
						this->m_search[ length ]   = '\0';
					}
				}

				if ( ImGui::IsKeyPressed( ImGuiKey_Backspace ) && length > 0 ) {
					length                   = ImGui::GetIO( ).KeyCtrl ? 0 : length - 1;
					this->m_search[ length ] = '\0';
				}

				if ( ImGui::IsKeyPressed( ImGuiKey_Escape ) ) {
					length               = 0;
					this->m_search[ 0 ]  = '\0';
					this->m_search_focus = false;
				}

				if ( ImGui::IsKeyPressed( ImGuiKey_Enter ) )
					this->m_search_focus = false;
			}

			auto hovered_text_animation = ImAnimationHelper( ImHashStr( "menu search" ) + ImHashStr( "hovered-text-animation" ), ImGui::GetIO( ).DeltaTime );
			hovered_text_animation.Update( 2.f, hovered || this->m_search_focus ? 2.f : -2.f, 0.5f );

<<<<<<< HEAD
			if ( true ) {
=======
			if ( rep_layout ) {
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
				draw_list->AddRectFilled( box_min, box_max, IM_COL32( 62, 70, 55, 255 ) );
				draw_list->AddRectFilled( box_min, ImVec2( box_max.x, box_min.y + 1.f ), IM_COL32( 0, 0, 0, 255 ) );
				draw_list->AddRectFilled( box_min, ImVec2( box_min.x + 1.f, box_max.y ), IM_COL32( 0, 0, 0, 255 ) );
				draw_list->AddRectFilled( ImVec2( box_min.x, box_max.y - 1.f ), box_max, IM_COL32( 128, 128, 128, 255 ) );
				draw_list->AddRectFilled( ImVec2( box_max.x - 1.f, box_min.y ), box_max, IM_COL32( 128, 128, 128, 255 ) );
			} else {
				draw_list->AddRectFilled( box_min, box_max, ImGui::GetColorU32( ImGuiCol_MenuBand ), rounding );
				draw_list->AddRect( box_min, box_max, ImGui::GetColorU32( ImGuiCol_MenuOutline ), rounding );
			}

			const ImU32 text_color = ImGui::GetColorU32( ImGuiCol_Text, hovered_text_animation.AnimationData->second );

			if ( length > 0 || this->m_search_focus ) {
				const ImVec2 field_min( box_min.x + 3.f, box_min.y + 3.f ), field_max( box_max.x - 3.f, box_max.y - 3.f );
				draw_list->AddRectFilled( field_min, field_max, rep_layout ? IM_COL32( 76, 88, 68, 255 ) : ImGui::GetColorU32( ImGuiCol_ChildBg ), rounding );
<<<<<<< HEAD
				if ( true ) {
=======
				if ( rep_layout ) {
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
					draw_list->AddRectFilled( field_min, ImVec2( field_max.x, field_min.y + 1.f ), IM_COL32( 128, 128, 128, 255 ) );
					draw_list->AddRectFilled( field_min, ImVec2( field_min.x + 1.f, field_max.y ), IM_COL32( 128, 128, 128, 255 ) );
					draw_list->AddRectFilled( ImVec2( field_min.x, field_max.y - 1.f ), field_max, IM_COL32( 40, 46, 34, 255 ) );
					draw_list->AddRectFilled( ImVec2( field_max.x - 1.f, field_min.y ), field_max, IM_COL32( 40, 46, 34, 255 ) );
				} else draw_list->AddRect( field_min, field_max, ImGui::GetColorU32( ImGuiCol_MenuOutline ), rounding );
			}

			if ( length == 0 && !this->m_search_focus ) {
				const auto text_size = tab_font->CalcTextSizeA( tab_font->FontSize, FLT_MAX, 0.f, "search" );
				draw_list->AddText( tab_font, tab_font->FontSize,
				                    ImVec2( ImFloor( box_min.x + ( search_width - text_size.x ) / 2.f ), ImFloor( box_min.y + ( search_height - text_size.y ) / 2.f ) ),
				                    text_color, "search" );
			} else {
				const bool caret     = this->m_search_focus && static_cast< int >( ImGui::GetTime( ) * 2.0 ) % 2 == 0;
				const auto text_size = tab_font->CalcTextSizeA( tab_font->FontSize, FLT_MAX, 0.f, this->m_search );
				const float text_x   = ImFloor( ImMin( box_min.x + 6.f, box_max.x - 9.f - text_size.x ) );
				const float text_y   = ImFloor( box_min.y + ( search_height - tab_font->FontSize ) / 2.f );

				draw_list->PushClipRect( ImVec2( box_min.x + 3.f, box_min.y ), ImVec2( box_max.x - 3.f, box_max.y ), true );
				draw_list->AddText( tab_font, tab_font->FontSize, ImVec2( text_x, text_y ), text_color, this->m_search );
				if ( caret )
					draw_list->AddLine( ImVec2( text_x + text_size.x + 1.f, text_y ), ImVec2( text_x + text_size.x + 1.f, text_y + tab_font->FontSize ),
					                    text_color );
				draw_list->PopClipRect( );
			}

			if ( !rep_layout )
				tab_y = box_max.y + tab_gap;
		};
		if ( !rep_layout )
			draw_search_button( );

		for ( int tab = 0; tab < tab_count; tab++ ) {
			const menu_tab_t& entry = tabs[ tab ];
			current_tab_width = rep_layout ? rep_tab_widths[ tab ] : tab_width;

			if ( tab_button( entry.m_name, tab == this->m_tab ) ) {
				this->m_tab       = tab;
				this->m_subtab    = last_page[ tab ];
				this->m_search[ 0 ] = '\0';
			}

			if ( rep_layout || entry.m_pages.empty( ) )
				continue;

			/* keybind default style: slot + alpha = open amount, tabs below slide */
			auto open_animation = ImAnimationHelper( ImHashStr( entry.m_name ) + ImHashStr( "pages-open-animation" ), ImGui::GetIO( ).DeltaTime );
			const float open    = open_animation.Update( 3.f, tab == this->m_tab ? 3.f : -3.f );
			if ( open <= 0.f )
				continue;

			const int page_count = static_cast< int >( entry.m_pages.size( ) );
			const float clip_top = tab_y - tab_gap;
			const float clip_bot = clip_top + page_count * ( page_height + 1.f ) * open;
			draw_list->PushClipRect( ImVec2( tab_x, clip_top ), ImVec2( tab_x + tab_width, clip_bot ), true );

			for ( int page = 0; page < page_count; page++ ) {
				const char* const page_name = entry.m_pages[ page ];

				const ImVec2 row_min( tab_x, tab_y - tab_gap + 1.f );
				const ImVec2 row_max( tab_x + tab_width, row_min.y + page_height );

				const bool hovered  = open >= 1.f && tab == this->m_tab && ImGui::IsMouseHoveringRect( row_min, row_max );
				const bool selected = page == ( tab == this->m_tab ? this->m_subtab : last_page[ tab ] );

				const auto hashed_page = ImHashStr( entry.m_name ) + ImHashStr( page_name );

				auto page_hover_animation = ImAnimationHelper( hashed_page + ImHashStr( "hovered-text-animation" ), ImGui::GetIO( ).DeltaTime );
				page_hover_animation.Update( 2.f, hovered ? 2.f : -2.f, 0.5f );

				auto page_selected_animation = ImAnimationHelper( hashed_page + ImHashStr( "selected-animation" ), ImGui::GetIO( ).DeltaTime );
				page_selected_animation.Update( 2.f, selected ? 2.f : -2.f );

				const auto page_text_size = page_font->CalcTextSizeA( page_font->FontSize, FLT_MAX, 0.f, page_name );

				/* aventum subtab bar ( 2nd glow copy, 0x34740e0d ): same 4 % glow, selected = accent, else 149 */
<<<<<<< HEAD

				ImColor page_color = ImColor::Blend( false ? ImGui::GetColorU32( ImGuiCol_TextDisabled )
=======
				if ( menu_style.m_aventum )
					aventum_tab_glow( draw_list, row_min, ImVec2( tab_width, page_height ), accent_color,
					                  page_selected_animation.AnimationData->second * open );

				ImColor page_color = ImColor::Blend( menu_style.m_aventum ? ImGui::GetColorU32( ImGuiCol_TextDisabled )
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
				                                                          : ImGui::GetColorU32( ImGuiCol_Text, page_hover_animation.AnimationData->second ),
				                                     accent, page_selected_animation.AnimationData->second );
				page_color.Value.w *= open;

				draw_list->AddText( page_font, page_font->FontSize,
				                    ImVec2( ImFloor( row_min.x + ( tab_width - page_text_size.x ) / 2.f ),
				                            ImFloor( row_min.y + ( page_height - page_text_size.y ) / 2.f ) ),
				                    page_color, page_name );

				if ( can_click && hovered && ImGui::IsMouseClicked( ImGuiMouseButton_Left ) ) {
					this->m_subtab      = page;
					last_page[ tab ]    = page;
					this->m_search[ 0 ] = '\0';
				}

				tab_y += ( page_height + 1.f ) * open;
			}

			draw_list->PopClipRect( );
		}

		static bool open_eject_popup = false;
<<<<<<< HEAD
		if ( true ) {
=======
		if ( rep_layout ) {
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
			draw_search_button( );
			const ImVec2 eject_min( position.x + size.x - 90.f, position.y + 12.f );
			const ImVec2 eject_max( position.x + size.x - 40.f, position.y + 36.f );
			const bool eject_hovered = can_click && ImGui::IsMouseHoveringRect( eject_min, eject_max );
			draw_list->AddRectFilled( eject_min, eject_max, IM_COL32( 76, 88, 68, 255 ) );
			draw_list->AddRectFilled( eject_min, ImVec2( eject_max.x, eject_min.y + 1.f ), IM_COL32( 128, 128, 128, 255 ) );
			draw_list->AddRectFilled( eject_min, ImVec2( eject_min.x + 1.f, eject_max.y ), IM_COL32( 128, 128, 128, 255 ) );
			draw_list->AddRectFilled( ImVec2( eject_min.x, eject_max.y - 1.f ), eject_max, IM_COL32( 40, 46, 34, 255 ) );
			draw_list->AddRectFilled( ImVec2( eject_max.x - 1.f, eject_min.y ), eject_max, IM_COL32( 40, 46, 34, 255 ) );
			const ImVec2 eject_text = tab_font->CalcTextSizeA( tab_font->FontSize, FLT_MAX, 0.f, "eject" );
			draw_list->AddText( tab_font, tab_font->FontSize,
			                    ImVec2( eject_min.x + ( eject_max.x - eject_min.x - eject_text.x ) * .5f,
			                            eject_min.y + ( eject_max.y - eject_min.y - eject_text.y ) * .5f ),
			                    ImGui::GetColorU32( eject_hovered ? ImGuiCol_Text : ImGuiCol_TextDisabled ), "eject" );
			if ( eject_hovered && ImGui::IsMouseClicked( ImGuiMouseButton_Left ) )
				open_eject_popup = true;
			const auto& pages = tabs[ this->m_tab ].m_pages;
			const float page_gap = 14.f;
			tab_x = position.x + 118.f;
			tab_y = position.y + 78.f;
			for ( int page = 0; page < static_cast< int >( pages.size( ) ); ++page ) {
				const char* const label = pages[ page ];
				const ImVec2 text = page_font->CalcTextSizeA( page_font->FontSize, FLT_MAX, 0.f, label );
				const ImVec2 pmin( tab_x, tab_y ), pmax( tab_x + text.x + 4.f, tab_y + 20.f );
				const bool hovered = can_click && ImGui::IsMouseHoveringRect( pmin, pmax );
				const bool selected = page == this->m_subtab;
				const ImU32 color = selected ? IM_COL32( 196, 181, 80, 255 )
				                          : ImGui::GetColorU32( hovered ? ImGuiCol_Text : ImGuiCol_TextDisabled );
				draw_list->AddText( page_font, page_font->FontSize,
				                    ImVec2( pmin.x, ImFloor( pmin.y + ( 20.f - text.y ) * .5f ) ), color, label );
				if ( hovered && ImGui::IsMouseClicked( ImGuiMouseButton_Left ) ) {
					this->m_subtab = page;
					last_page[ this->m_tab ] = page;
					this->m_search[ 0 ] = '\0';
				}
				tab_x = pmax.x + page_gap;
			}
			if ( !pages.empty( ) ) {
				const std::string path = std::string( tabs[ this->m_tab ].m_name ) + " > " + pages[ this->m_subtab ];
				const ImVec2 path_size = page_font->CalcTextSizeA( page_font->FontSize, FLT_MAX, 0.f, path.c_str( ) );
				draw_list->AddText( page_font, page_font->FontSize,
				                    ImVec2( position.x + size.x - 14.f - path_size.x, tab_y + ( 20.f - path_size.y ) * .5f ),
				                    ImGui::GetColorU32( ImGuiCol_TextDisabled ), path.c_str( ) );
			}
		}

		/* Non-Menu styles keep the eject navigation button in the sidebar. */
		if ( !rep_layout ) {
			current_tab_width = tab_width;
			tab_x = sidebar_x;
			tab_y = position.y + size.y - ImGui::GetStyle( ).WindowPadding.y - bottom_band_height - tab_height;
			if ( tab_button( "eject", false ) )
				open_eject_popup = true;
		}

		/* init thread waits on m_eject_requested and does the release; never tear down here (d3d thread) */

		if ( open_eject_popup ) {
			save_popup( "eject confirmation", open_eject_popup, ImVec2( 220.f, -1.f ), []( ) {
				if ( ImGui::Button( "yes", ImVec2( ( ImGui::GetRowFrameWidth( ) - 14.f ) * 0.5f, 15.f ) ) ) {
					open_eject_popup = false;

					// close menu first: release must not run under an open frame
					g_menu.m_opened         = false;
					g_ctx.m_eject_requested = true;
				}

				ImGui::SameLine( );

				if ( ImGui::Button( "no", ImVec2( -1.f, 15.f ) ) )
					open_eject_popup = false;
			} );
		}

<<<<<<< HEAD
		if ( true )
=======
		if ( rep_layout )
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
			menu_widgets::state( ).select( this->m_tab, this->m_subtab );

		const float content_indent = rep_layout ? 0.f : tab_width + ImGui::GetStyle( ).ItemSpacing.x;
		ImGui::Indent( content_indent );

<<<<<<< HEAD
		if ( true )
=======
		if ( rep_layout )
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
			ImGui::SetCursorScreenPos( ImVec2( position.x + 20.f, position.y + 108.f ) );
		else
			ImGui::SetCursorPosY( ImGui::GetCursorPosY( ) + 25.f );

		if ( this->m_search[ 0 ] )
			this->search_page( );
		else {
			/* own id per page: each page keeps its own column scroll + group heights */
			ImGui::PushID( this->m_tab * 16 + this->m_subtab );
			this->draw_tab( );
			ImGui::PopID( );
		}

		ImGui::Unindent( content_indent );
	}
	const ImVec2 menu_pos  = ImGui::GetWindowPos( );
	const ImVec2 menu_size = ImGui::GetWindowSize( );
	ImGui::End( );
<<<<<<< HEAD
	if ( this->m_opened ) {
=======
	if ( menu_window ) {
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
		if ( menu_last_width >= 0.f &&
		     ( std::abs( menu_size.x - menu_last_width ) > 0.5f || std::abs( menu_size.y - menu_last_height ) > 0.5f ) ) {
			GET_VARIABLE( g_variables.m_rep_menu_width, float ) = menu_size.x;
			GET_VARIABLE( g_variables.m_rep_menu_height, float ) = menu_size.y;
		}
		menu_last_width = menu_size.x;
		menu_last_height = menu_size.y;
	}

	float side_x = menu_pos.x + menu_size.x + 10.f;
	if ( this->m_tab == 1 && this->m_subtab == 0 && !this->m_search[ 0 ] && GET_VARIABLE( g_variables.m_players_preview, bool ) )
		side_x += draw_esp_preview_window( ImVec2( side_x, menu_pos.y ), this->m_anim_progress >= 0.999f ) + 10.f;

<<<<<<< HEAD
	// gui playerlist window (custom window from gui.zip)
	static bool playerlist_open = false;
	if ( GET_VARIABLE( g_variables.m_players, bool ) )
		gui_playerlist_window( menu_pos.x + menu_size.x + 10.f, menu_pos.y, &playerlist_open );

=======
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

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

<<<<<<< HEAD
	/* skipped: recorder, player list, cvars, servers, lua = lists + previews, not rows */
=======
	/* skipped: recorder, points, player list, cvars, servers, lua = lists + previews, not rows */
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
	static const search_tab_t tabs[ ] = {
		{ "aimbot", 0, { 0 } }, { "visuals", 1, { 0, 1, 2 } }, { "movement", 2, { 0, 1 } }, { "misc", 3, { 0 } },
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
