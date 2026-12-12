#include "menu_internal.h"

/* velocity misc > impacts rows ( menu.misc.cpp ), visuals > world > effects. logs removed 12-08; particle tracer = bullet tracers style,
   death fade = death particles type */
void menu_vp_impacts( )
{
	menu_widgets::checkbox( "impact effect##vpimp", &GET_VARIABLE( g_variables.m_vp_impacts_bullet_impact, bool ) );
	if ( GET_VARIABLE( g_variables.m_vp_impacts_bullet_impact, bool ) ) {
		ImGui::OptionPopup(
			"impact effect settings##vpimp",
			[ ]( ) {
				menu_widgets::combo( "type##vpimpbulletfx", &GET_VARIABLE( g_variables.m_vp_impacts_bullet_impact_type, int ), "overlay\0sparks\0both\0" );
				const int type = GET_VARIABLE( g_variables.m_vp_impacts_bullet_impact_type, int );
				if ( type != 1 ) {
					menu_widgets::slider_float( "duration##vpimpbulletfx", &GET_VARIABLE( g_variables.m_vp_impacts_bullet_impact_duration, float ), 0.1f, 5.f, "%.1f s",
					                    ImGuiSliderFlags_AlwaysClamp );
					menu_widgets::color( "fill##vpimpbulletfx", &GET_VARIABLE( g_variables.m_vp_impacts_bullet_impact_fill_color, c_color ), color_picker_alpha_flags );
					menu_widgets::color( "edge##vpimpbulletfx", &GET_VARIABLE( g_variables.m_vp_impacts_bullet_impact_edge_color, c_color ), color_picker_alpha_flags );
					menu_widgets::checkbox( "glow##vpimpbulletfx", &GET_VARIABLE( g_variables.m_vp_impacts_bullet_impact_glow, bool ) );
					if ( GET_VARIABLE( g_variables.m_vp_impacts_bullet_impact_glow, bool ) )
						menu_widgets::slider_float( "glow strength##vpimpbulletfx", &GET_VARIABLE( g_variables.m_vp_impacts_bullet_impact_glow_strength, float ), 0.1f, 1.f,
						                    "%.2f", ImGuiSliderFlags_AlwaysClamp );
				}
				if ( type != 0 )
					menu_widgets::color( "spark##vpimpbulletfx", &GET_VARIABLE( g_variables.m_vp_impacts_bullet_impact_spark_color, c_color ),
					                   color_picker_no_alpha_flags );
			},
			ImVec2( 220.f, -1.f ) );
	}

	menu_widgets::checkbox( "velocity hit marker##vpimp", &GET_VARIABLE( g_variables.m_vp_impacts_hit_marker, bool ) );
	if ( GET_VARIABLE( g_variables.m_vp_impacts_hit_marker, bool ) ) {
		ImGui::OptionPopup(
			"velocity hit marker settings##vpimp",
			[ ]( ) {
				menu_widgets::combo( "type##vpimphm", &GET_VARIABLE( g_variables.m_vp_impacts_hit_marker_type, int ), "classic\0damage\0both\0" );
				menu_widgets::slider_float( "duration##vpimphm", &GET_VARIABLE( g_variables.m_vp_impacts_hit_marker_duration, float ), 0.1f, 5.f, "%.1f s",
				                    ImGuiSliderFlags_AlwaysClamp );
				menu_widgets::color( "color##vpimphm", &GET_VARIABLE( g_variables.m_vp_impacts_hit_marker_color, c_color ), color_picker_alpha_flags );
				menu_widgets::checkbox( "glow##vpimphm", &GET_VARIABLE( g_variables.m_vp_impacts_hit_marker_glow, bool ) );
				if ( GET_VARIABLE( g_variables.m_vp_impacts_hit_marker_glow, bool ) )
					menu_widgets::slider_float( "glow strength##vpimphm", &GET_VARIABLE( g_variables.m_vp_impacts_hit_marker_glow_strength, float ), 0.1f, 1.f, "%.2f",
					                    ImGuiSliderFlags_AlwaysClamp );
			},
			ImVec2( 220.f, -1.f ) );
	}

	menu_widgets::checkbox( "hit effect##vpimp", &GET_VARIABLE( g_variables.m_vp_impacts_hit_effect, bool ) );
	if ( GET_VARIABLE( g_variables.m_vp_impacts_hit_effect, bool ) ) {
		ImGui::OptionPopup(
			"hit effect settings##vpimp",
			[ ]( ) {
				menu_widgets::color( "color##vpimphitfx", &GET_VARIABLE( g_variables.m_vp_impacts_hit_effect_color, c_color ), color_picker_no_alpha_flags );
				menu_widgets::slider_float( "duration##vpimphitfx", &GET_VARIABLE( g_variables.m_vp_impacts_hit_effect_duration, float ), 0.1f, 5.f, "%.1f s",
				                    ImGuiSliderFlags_AlwaysClamp );
				menu_widgets::slider_float( "strength##vpimphitfx", &GET_VARIABLE( g_variables.m_vp_impacts_hit_effect_strength, float ), 1.f, 100.f, "%.0f%%",
				                    ImGuiSliderFlags_AlwaysClamp );
			},
			ImVec2( 220.f, -1.f ) );
	}
}
