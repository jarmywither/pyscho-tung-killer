#include "menu_internal.h"
#include "../features/world/vp_surface.h"

/* visuals > world page "materials" group rows ( Mori world page: model wetness / model frosting / surface snow, map visual controls: map wireframe ) */
void menu_vp_surface( )
{
	menu_widgets::checkbox( "model wetness", &GET_VARIABLE( g_variables.m_model_wetness, bool ) );
	if ( GET_VARIABLE( g_variables.m_model_wetness, bool ) ) {
		ImGui::OptionPopup(
			"model wetness settings",
			[ & ]( ) {
				menu_widgets::slider_float( "coverage##model wetness", &GET_VARIABLE( g_variables.m_model_wetness_coverage, float ), 0.f, 4.f, "%.2f" );
				menu_widgets::slider_float( "speed##model wetness", &GET_VARIABLE( g_variables.m_model_wetness_speed, float ), 0.f, 10.f, "%.2f" );
			},
			ImVec2( 220.f, -1.f ) );
	}

	menu_widgets::checkbox( "model frosting", &GET_VARIABLE( g_variables.m_model_frosting, bool ) );
	if ( GET_VARIABLE( g_variables.m_model_frosting, bool ) ) {
		ImGui::OptionPopup(
			"model frosting settings",
			[ & ]( ) { menu_widgets::slider_float( "amount##model frosting", &GET_VARIABLE( g_variables.m_model_frosting_amount, float ), 0.f, 1.f, "%.2f" ); },
			ImVec2( 220.f, -1.f ) );
	}

	menu_widgets::checkbox( "surface snow", &GET_VARIABLE( g_variables.m_surface_snow, bool ) );
	if ( GET_VARIABLE( g_variables.m_surface_snow, bool ) ) {
		ImGui::OptionPopup(
			"surface snow settings",
			[ & ]( ) {
				ImGui::TextWrapped( "Blends snow onto upward-facing supported world materials. Visual only; collision and movement stay unchanged." );
				ImGui::TextWrapped( "%s", n_vp_surface::status( ).c_str( ) );
			},
			ImVec2( 220.f, -1.f ) );
	}

	menu_widgets::checkbox( "map wireframe", &GET_VARIABLE( g_variables.m_world_wireframe, bool ) );
	if ( GET_VARIABLE( g_variables.m_world_wireframe, bool ) ) {
		ImGui::OptionPopup(
			"map wireframe settings",
			[ & ]( ) {
				menu_widgets::color( "color##map wireframe", &GET_VARIABLE( g_variables.m_world_wireframe_color, c_color ), color_picker_alpha_flags );
				ImGui::TextWrapped( "Draws edges of the rendered world meshes, independently of mat_wireframe." );
				ImGui::TextWrapped( "%s", n_vp_surface::status( ).c_str( ) );
			},
			ImVec2( 220.f, -1.f ) );
	}
}
