#include "menu_internal.h"

/* visual port 12-07 unit world rows, split across the visuals > world page groups */
void menu_vp_world_modulation( )
{
	modulation_row( "sun modulation", g_variables.m_sun_modulation, g_variables.m_sun_modulation_color, g_variables.m_sun_modulation_brightness );
	modulation_row( "cloud modulation", g_variables.m_cloud_modulation, g_variables.m_cloud_modulation_color, g_variables.m_cloud_modulation_brightness );
	menu_widgets::checkbox( "remove clouds", &GET_VARIABLE( g_variables.m_remove_clouds, bool ) );
}

void menu_vp_world_light( )
{
	menu_widgets::checkbox( "ambient light", &GET_VARIABLE( g_variables.m_ambient_light, bool ) );
	if ( GET_VARIABLE( g_variables.m_ambient_light, bool ) ) {
		ImGui::SameLine( );
		menu_widgets::color( "##ambient light color picker", &GET_VARIABLE( g_variables.m_ambient_light_color, c_color ), color_picker_alpha_flags );
		menu_widgets::slider_float( "intensity##ambient light", &GET_VARIABLE( g_variables.m_ambient_light_intensity, float ), 0.f, 4.f, "%.2f",
		                    ImGuiSliderFlags_AlwaysClamp );
	}

	menu_widgets::checkbox( "night mode", &GET_VARIABLE( g_variables.m_nightmode, bool ) );
	if ( GET_VARIABLE( g_variables.m_nightmode, bool ) )
		menu_widgets::slider_float( "darkness##night mode", &GET_VARIABLE( g_variables.m_nightmode_darkness, float ), 0.f, 1.f, "%.2f",
		                    ImGuiSliderFlags_AlwaysClamp );

	menu_widgets::checkbox( "engine bloom", &GET_VARIABLE( g_variables.m_engine_bloom, bool ) );
	if ( GET_VARIABLE( g_variables.m_engine_bloom, bool ) )
		menu_widgets::slider_float( "intensity##engine bloom", &GET_VARIABLE( g_variables.m_engine_bloom_intensity, float ), 0.f, 3.f, "%.2f",
		                    ImGuiSliderFlags_AlwaysClamp );

	menu_widgets::checkbox( "engine gamma", &GET_VARIABLE( g_variables.m_engine_gamma, bool ) );
	if ( GET_VARIABLE( g_variables.m_engine_gamma, bool ) )
		menu_widgets::slider_float( "value##engine gamma", &GET_VARIABLE( g_variables.m_engine_gamma_value, float ), .22f, 6.6f, "%.2f",
		                    ImGuiSliderFlags_AlwaysClamp );

	menu_widgets::checkbox( "engine exposure", &GET_VARIABLE( g_variables.m_engine_exposure, bool ) );
	if ( GET_VARIABLE( g_variables.m_engine_exposure, bool ) )
		menu_widgets::slider_float( "value##engine exposure", &GET_VARIABLE( g_variables.m_engine_exposure_value, float ), 0.f, 300.f, "%.0f%%",
		                    ImGuiSliderFlags_AlwaysClamp );
}

void menu_vp_world_fog( )
{
	menu_widgets::checkbox( "volumetric fog", &GET_VARIABLE( g_variables.m_volumetric_fog, bool ) );
	if ( GET_VARIABLE( g_variables.m_volumetric_fog, bool ) ) {
		ImGui::OptionPopup(
			"volumetric fog settings",
			[ & ]( ) {
				menu_widgets::color( "color##volumetric fog", &GET_VARIABLE( g_variables.m_volumetric_fog_color, c_color ), color_picker_no_alpha_flags );
				menu_widgets::slider_float( "density##volumetric fog", &GET_VARIABLE( g_variables.m_volumetric_fog_density, float ), 0.f, 1.f, "%.2f",
				                    ImGuiSliderFlags_AlwaysClamp );
				menu_widgets::slider_float( "anisotropy##volumetric fog", &GET_VARIABLE( g_variables.m_volumetric_fog_anisotropy, float ), 0.f, 1.f, "%.2f",
				                    ImGuiSliderFlags_AlwaysClamp );
				menu_widgets::slider_float( "draw distance##volumetric fog", &GET_VARIABLE( g_variables.m_volumetric_fog_distance, float ), 500.f, 20000.f, "%.0f u",
				                    ImGuiSliderFlags_AlwaysClamp );
			},
			ImVec2( 220.f, -1.f ) );
	}
}

void menu_vp_world_removals( )
{
	menu_widgets::multiselect( "world removals", GET_VARIABLE( g_variables.m_world_removals, std::vector< bool > ), { "3d skybox", "2d skybox", "lighting", "skybox fog" },
	                   4 );
}
