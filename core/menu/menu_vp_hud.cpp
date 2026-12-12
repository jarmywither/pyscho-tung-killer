#include "menu_internal.h"

/* velocity port 12-07 unit hud rows ( n_vp_hud ): scope overlay = screen > crosshair, hat = world > effects, rest = screen > hud */
void menu_vp_hud_scope( )
{
	menu_widgets::checkbox( "scope overlay", &GET_VARIABLE( g_variables.m_scope_overlay, bool ) );
	if ( GET_VARIABLE( g_variables.m_scope_overlay, bool ) ) {
		ImGui::OptionPopup(
			"scope overlay settings",
			[ & ]( ) {
				menu_widgets::slider_float( "line length##scope overlay", &GET_VARIABLE( g_variables.m_scope_overlay_line_length, float ), 10.f, 500.f, "%.0f" );
				menu_widgets::slider_float( "gap##scope overlay", &GET_VARIABLE( g_variables.m_scope_overlay_gap, float ), 0.f, 50.f, "%.0f" );
				menu_widgets::slider_float( "thickness##scope overlay", &GET_VARIABLE( g_variables.m_scope_overlay_thickness, float ), 0.5f, 5.f, "%.2f" );
				menu_widgets::slider_float( "anim speed##scope overlay", &GET_VARIABLE( g_variables.m_scope_overlay_anim_speed, float ), 1.f, 30.f, "%.0f" );
				menu_widgets::color( "color##scope overlay", &GET_VARIABLE( g_variables.m_scope_overlay_color, c_color ), color_picker_alpha_flags );
				menu_widgets::checkbox( "fade in##scope overlay", &GET_VARIABLE( g_variables.m_scope_overlay_fade_in, bool ) );
				menu_widgets::checkbox( "glow##scope overlay", &GET_VARIABLE( g_variables.m_scope_overlay_glow, bool ) );
				if ( GET_VARIABLE( g_variables.m_scope_overlay_glow, bool ) )
					menu_widgets::slider_float( "glow strength##scope overlay", &GET_VARIABLE( g_variables.m_scope_overlay_glow_strength, float ), 0.1f, 1.f, "%.2f" );
			},
			ImVec2( 220.f, -1.f ) );
	}
}

void menu_vp_hud_hat( )
{
	menu_widgets::checkbox( "hat", &GET_VARIABLE( g_variables.m_hat, bool ) );
	if ( GET_VARIABLE( g_variables.m_hat, bool ) ) {
		ImGui::OptionPopup(
			"hat settings",
			[ & ]( ) {
				menu_widgets::combo( "type##hat", &GET_VARIABLE( g_variables.m_hat_type, int ), "kasa\0bucket\0" );
				menu_widgets::color( "color##hat", &GET_VARIABLE( g_variables.m_hat_color, c_color ), color_picker_alpha_flags );
				menu_widgets::color( "secondary color##hat", &GET_VARIABLE( g_variables.m_hat_secondary_color, c_color ), color_picker_alpha_flags );
				menu_widgets::checkbox( "glow##hat", &GET_VARIABLE( g_variables.m_hat_glow, bool ) );
				if ( GET_VARIABLE( g_variables.m_hat_glow, bool ) )
					menu_widgets::slider_float( "glow strength##hat", &GET_VARIABLE( g_variables.m_hat_glow_strength, float ), 0.1f, 1.f, "%.2f" );
			},
			ImVec2( 220.f, -1.f ) );
	}
}

void menu_vp_hud_misc( )
{
	safe_checkbox( "reveal radar", &GET_VARIABLE( g_variables.m_reveal_radar, bool ) );

	menu_widgets::checkbox( "scoreboard weapons", &GET_VARIABLE( g_variables.m_scoreboard_weapons, bool ) );
	if ( GET_VARIABLE( g_variables.m_scoreboard_weapons, bool ) ) {
		ImGui::SameLine( );
		menu_widgets::color( "##scoreboard weapons color", &GET_VARIABLE( g_variables.m_scoreboard_weapons_color, c_color ), color_picker_alpha_flags );
	}
}
