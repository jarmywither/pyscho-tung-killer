#include "menu_internal.h"

/* visual port 12-07 unit grenade: esp page "grenades" group tail ( pin pulled / projectile filter / warning colour moved into their parent rows ) */
void menu_vp_grenade( )
{
	menu_widgets::checkbox( "grenade path glow", &GET_VARIABLE( g_variables.m_grenade_path_glow, bool ) );
	if ( GET_VARIABLE( g_variables.m_grenade_path_glow, bool ) ) {
		ImGui::OptionPopup(
			"grenade glow settings",
			[ & ]( ) {
				menu_widgets::slider_float( "glow strength##grenade path glow", &GET_VARIABLE( g_variables.m_grenade_path_glow_strength, float ), 0.f, 1.f, "%.2f",
				                    ImGuiSliderFlags_AlwaysClamp );
			},
			ImVec2( 220.f, -1.f ) );
	}

	ImGui::Label( "grenade hit colors" );
	ImGui::OptionPopup(
		"grenade hit color settings",
		[ & ]( ) {
			menu_widgets::color( "will damage held##grenade path hit color", &GET_VARIABLE( g_variables.m_grenade_path_hit_color, c_color ), color_picker_alpha_flags );
			menu_widgets::color( "will damage thrown##grenade trajectories hit color", &GET_VARIABLE( g_variables.m_grenade_trajectories_hit_color, c_color ),
			                   color_picker_alpha_flags );
		},
		ImVec2( 220.f, -1.f ) );

	menu_widgets::checkbox( "predict grenade damage", &GET_VARIABLE( g_variables.m_grenade_predict_damage, bool ) );
	if ( GET_VARIABLE( g_variables.m_grenade_predict_damage, bool ) ) {
		ImGui::OptionPopup(
			"predict damage settings",
			[ & ]( ) {
				menu_widgets::combo( "font##grenade predict damage", &GET_VARIABLE( g_variables.m_grenade_predict_damage_font, int ), "pixel\0bold\0default\0" );
				menu_widgets::color( "damage color##grenade predict damage", &GET_VARIABLE( g_variables.m_grenade_predict_damage_color, c_color ), color_picker_alpha_flags );
				menu_widgets::color( "safe color##grenade predict damage", &GET_VARIABLE( g_variables.m_grenade_predict_damage_safe_color, c_color ),
				                   color_picker_alpha_flags );
			},
			ImVec2( 220.f, -1.f ) );
	}

	menu_widgets::checkbox( "straight throw", &GET_VARIABLE( g_variables.m_grenade_straight_throw, bool ) );

	menu_widgets::checkbox( "smoke radius", &GET_VARIABLE( g_variables.m_grenade_smoke_radius, bool ) );
	if ( GET_VARIABLE( g_variables.m_grenade_smoke_radius, bool ) ) {
		ImGui::OptionPopup(
			"smoke radius settings",
			[ & ]( ) {
				menu_widgets::checkbox( "wireframe##smoke radius", &GET_VARIABLE( g_variables.m_grenade_smoke_wireframe, bool ) );
				ImGui::TextWrapped( "Uses live smoke voxels. Wireframe replaces fog when the volume is available; otherwise normal smoke remains visible." );
			},
			ImVec2( 240.f, -1.f ) );
	}

	menu_widgets::checkbox( "molotov radius", &GET_VARIABLE( g_variables.m_grenade_molotov_radius, bool ) );

	menu_widgets::checkbox( "inferno overlay", &GET_VARIABLE( g_variables.m_inferno_overlay, bool ) );
	if ( GET_VARIABLE( g_variables.m_inferno_overlay, bool ) ) {
		ImGui::OptionPopup(
			"inferno overlay settings",
			[ & ]( ) {
				menu_widgets::color( "fill color##inferno overlay", &GET_VARIABLE( g_variables.m_inferno_overlay_fill_color, c_color ), color_picker_alpha_flags );
				menu_widgets::color( "outline color##inferno overlay", &GET_VARIABLE( g_variables.m_inferno_overlay_outline_color, c_color ), color_picker_alpha_flags );
				menu_widgets::slider_float( "outline thickness##inferno overlay", &GET_VARIABLE( g_variables.m_inferno_overlay_thickness, float ), 0.5f, 5.f, "%.1f",
				                    ImGuiSliderFlags_AlwaysClamp );
				menu_widgets::checkbox( "glow##inferno overlay", &GET_VARIABLE( g_variables.m_inferno_overlay_glow, bool ) );
				if ( GET_VARIABLE( g_variables.m_inferno_overlay_glow, bool ) )
					menu_widgets::slider_float( "glow strength##inferno overlay", &GET_VARIABLE( g_variables.m_inferno_overlay_glow_strength, float ), 0.1f, 1.f, "%.2f",
					                    ImGuiSliderFlags_AlwaysClamp );
			},
			ImVec2( 220.f, -1.f ) );
	}

	menu_widgets::checkbox( "landing indicators", &GET_VARIABLE( g_variables.m_grenade_indicators, bool ) );
	if ( GET_VARIABLE( g_variables.m_grenade_indicators, bool ) ) {
		ImGui::OptionPopup(
			"landing indicator settings",
			[ & ]( ) {
				const auto group = [ ]( const char* name, const std::uint32_t enabled, const std::uint32_t arc, const std::uint32_t icon, const std::uint32_t background,
				                        const std::uint32_t glow, const std::uint32_t strength ) {
					const std::string id = std::string( "##landing indicator " ) + name;
					menu_widgets::checkbox( ( std::string( name ) + id ).c_str( ), &GET_VARIABLE( enabled, bool ) );
					if ( !GET_VARIABLE( enabled, bool ) )
						return;
					menu_widgets::color( ( "arc color" + id ).c_str( ), &GET_VARIABLE( arc, c_color ), color_picker_alpha_flags );
					menu_widgets::color( ( "icon color" + id ).c_str( ), &GET_VARIABLE( icon, c_color ), color_picker_alpha_flags );
					menu_widgets::color( ( "background color" + id ).c_str( ), &GET_VARIABLE( background, c_color ), color_picker_alpha_flags );
					menu_widgets::checkbox( ( "glow" + id ).c_str( ), &GET_VARIABLE( glow, bool ) );
					if ( GET_VARIABLE( glow, bool ) )
						menu_widgets::slider_float( ( "glow strength" + id ).c_str( ), &GET_VARIABLE( strength, float ), 0.1f, 1.f, "%.2f", ImGuiSliderFlags_AlwaysClamp );
				};
				group( "he grenade", g_variables.m_grenade_indicator_he, g_variables.m_grenade_indicator_he_arc_color, g_variables.m_grenade_indicator_he_icon_color,
				       g_variables.m_grenade_indicator_he_background_color, g_variables.m_grenade_indicator_he_glow, g_variables.m_grenade_indicator_he_glow_strength );
				group( "molotov", g_variables.m_grenade_indicator_molotov, g_variables.m_grenade_indicator_molotov_arc_color,
				       g_variables.m_grenade_indicator_molotov_icon_color, g_variables.m_grenade_indicator_molotov_background_color,
				       g_variables.m_grenade_indicator_molotov_glow, g_variables.m_grenade_indicator_molotov_glow_strength );
				group( "inferno", g_variables.m_grenade_indicator_inferno, g_variables.m_grenade_indicator_inferno_arc_color,
				       g_variables.m_grenade_indicator_inferno_icon_color, g_variables.m_grenade_indicator_inferno_background_color,
				       g_variables.m_grenade_indicator_inferno_glow, g_variables.m_grenade_indicator_inferno_glow_strength );
			},
			ImVec2( 240.f, -1.f ) );
	}
}
