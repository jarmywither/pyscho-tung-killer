#include "menu_esp_materials.h"
#include "menu_esp_state.h"
#include "menu_internal.h"

void menu_vp_items( );
void menu_vp_grenade( );
void menu_vp_items_dropped( );
void menu_vp_items_preview( );

void esp_ui::draw_page( )
{
	constexpr int bar_side_corner      = 4;
	menu_columns_begin( );

	if ( menu_group_begin( "players" ) ) {
		menu_widgets::checkbox( "esp preview", &GET_VARIABLE( g_variables.m_players_preview, bool ) );
		menu_vp_items_preview( );
		menu_widgets::checkbox( "players", &GET_VARIABLE( g_variables.m_players, bool ) );
		if ( GET_VARIABLE( g_variables.m_players, bool ) ) {
			ImGui::OptionPopup(
				"esp settings##player esp settings",
				[ & ]( ) {
					ImGui::Label( "esp keybind" );
					menu_widgets::keybind( "esp key##players", &GET_VARIABLE( g_variables.m_players_key, key_bind_t ) );

					menu_widgets::checkbox( "include teammates", &GET_VARIABLE( g_variables.m_players_teammates, bool ) );

					menu_widgets::slider_float( "max distance##player esp", &GET_VARIABLE( g_variables.m_players_max_distance, float ), 0.f, 6000.f, "%.0f u", ImGuiSliderFlags_AlwaysClamp );

					if ( GET_VARIABLE( g_variables.m_players_max_distance, float ) > 0.f )
						menu_widgets::checkbox( "fade with distance", &GET_VARIABLE( g_variables.m_players_distance_fade, bool ) );

					menu_widgets::checkbox( "only on sound", &GET_VARIABLE( g_variables.m_players_sound_only, bool ) );

					if ( GET_VARIABLE( g_variables.m_players_sound_only, bool ) ) {
						menu_widgets::slider_float( "sound duration##player esp", &GET_VARIABLE( g_variables.m_players_sound_duration, float ), 0.2f, 5.f, "%.1f s" );
						menu_widgets::checkbox( "sound fade##player esp", &GET_VARIABLE( g_variables.m_players_sound_fade, bool ) );

						menu_widgets::slider_float( "min volume##sound esp players", &GET_VARIABLE( g_variables.m_sound_esp_min_volume, float ), 0.f, 1.f, "%.2f",
					                        ImGuiSliderFlags_AlwaysClamp );
						menu_widgets::slider_float( "sound max distance##sound esp players", &GET_VARIABLE( g_variables.m_sound_esp_max_distance, float ), 0.f, 6000.f, "%.0f u",
					                        ImGuiSliderFlags_AlwaysClamp );
					}
				},
				ImVec2( 220.f, -1.f ) );

			menu_widgets::checkbox( "bounding box##player", &GET_VARIABLE( g_variables.m_players_box, bool ) );
			if ( GET_VARIABLE( g_variables.m_players_box, bool ) ) {
				ImGui::OptionPopup(
					"bounding box settings##player bounding box settings",
					[ & ]( ) {
						menu_widgets::checkbox( "visibility colors##player box", &GET_VARIABLE( g_variables.m_players_box_visibility_colors, bool ) );

						if ( GET_VARIABLE( g_variables.m_players_box_visibility_colors, bool ) ) {
							menu_widgets::color( "visible##player box visible color", &GET_VARIABLE( g_variables.m_players_box_visible_color, c_color ), color_picker_alpha_flags );
							menu_widgets::color( "invisible##player box invisible color", &GET_VARIABLE( g_variables.m_players_box_invisible_color, c_color ), color_picker_alpha_flags );
						} else {
							menu_widgets::color( "box color##player bounding box color", &GET_VARIABLE( g_variables.m_players_box_color, c_color ), color_picker_alpha_flags );
						}

						menu_widgets::checkbox( "3d bounding box##player", &GET_VARIABLE( g_variables.m_players_box_3d, bool ) );

						if ( !GET_VARIABLE( g_variables.m_players_box_3d, bool ) )
							menu_widgets::checkbox( "corner bounding box##player", &GET_VARIABLE( g_variables.m_players_box_corner, bool ) );

						menu_widgets::slider_float( "thickness##player box thickness", &GET_VARIABLE( g_variables.m_players_box_thickness, float ), 1.f, 5.f, "%.0f px",
					                        ImGuiSliderFlags_AlwaysClamp );

						menu_widgets::slider_float( "rounding##player box rounding", &GET_VARIABLE( g_variables.m_players_box_rounding, float ), 0.f, 20.f, "%.0f px",
					                        ImGuiSliderFlags_AlwaysClamp );

						menu_widgets::checkbox( "bounding box outline##player", &GET_VARIABLE( g_variables.m_players_box_outline, bool ) );

						if ( GET_VARIABLE( g_variables.m_players_box_outline, bool ) ) {
							menu_widgets::color( "outline color##player bounding box outline color", &GET_VARIABLE( g_variables.m_players_box_outline_color, c_color ),
						                       color_picker_alpha_flags );

							menu_widgets::slider_float( "outline thickness##player box outline thickness", &GET_VARIABLE( g_variables.m_players_box_outline_thickness, float ), 1.f, 5.f,
						                        "%.0f px", ImGuiSliderFlags_AlwaysClamp );

							if ( !GET_VARIABLE( g_variables.m_players_box_corner, bool ) && !GET_VARIABLE( g_variables.m_players_box_3d, bool ) )
								menu_widgets::combo( "outline side##player box outline side", &GET_VARIABLE( g_variables.m_players_box_outline_side, int ), "inside\0outside\0both\0" );
						}
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "box fill##player", &GET_VARIABLE( g_variables.m_players_box_fill, bool ) );
			if ( GET_VARIABLE( g_variables.m_players_box_fill, bool ) ) {
				ImGui::OptionPopup(
					"box fill settings##player box fill settings",
					[ & ]( ) {
						menu_widgets::color( GET_VARIABLE( g_variables.m_players_box_fill_gradient, bool ) ? "top color##player box fill color" : "fill color##player box fill color",
					                       &GET_VARIABLE( g_variables.m_players_box_fill_color, c_color ), color_picker_alpha_flags );

						menu_widgets::checkbox( "gradient##player box fill", &GET_VARIABLE( g_variables.m_players_box_fill_gradient, bool ) );

						if ( GET_VARIABLE( g_variables.m_players_box_fill_gradient, bool ) )
							menu_widgets::color( "bottom color##player box fill bottom color", &GET_VARIABLE( g_variables.m_players_box_fill_bottom_color, c_color ),
						                       color_picker_alpha_flags );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "name##player", &GET_VARIABLE( g_variables.m_players_name, bool ) );
			if ( GET_VARIABLE( g_variables.m_players_name, bool ) ) {
				ImGui::OptionPopup(
					"name settings##player name settings",
					[ & ]( ) {
						menu_widgets::combo( "position##player name", &GET_VARIABLE( g_variables.m_players_name_position, int ), "above box\0below box\0inside top\0inside bottom\0" );

						menu_widgets::checkbox( "visibility colors##player name", &GET_VARIABLE( g_variables.m_players_name_visibility_colors, bool ) );

						if ( GET_VARIABLE( g_variables.m_players_name_visibility_colors, bool ) ) {
							menu_widgets::color( "visible##player name visible color", &GET_VARIABLE( g_variables.m_players_name_visible_color, c_color ), color_picker_alpha_flags );
							menu_widgets::color( "invisible##player name invisible color", &GET_VARIABLE( g_variables.m_players_name_invisible_color, c_color ), color_picker_alpha_flags );
						} else {
							menu_widgets::color( "name color##player name color", &GET_VARIABLE( g_variables.m_players_name_color, c_color ), color_picker_alpha_flags );
						}
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "health bar##player", &GET_VARIABLE( g_variables.m_players_health_bar, bool ) );
			if ( GET_VARIABLE( g_variables.m_players_health_bar, bool ) ) {
				ImGui::OptionPopup(
					"health bar settings##player health bar settings",
					[ & ]( ) {
						menu_widgets::combo( "bar style##player health bar", &GET_VARIABLE( g_variables.m_players_health_bar_style, int ), "default\0interwebz\0" );
						const bool interwebz = GET_VARIABLE( g_variables.m_players_health_bar_style, int ) == 1;

						if ( !interwebz )
							menu_widgets::combo( "bar side##player health bar", &GET_VARIABLE( g_variables.m_players_health_bar_side, int ), "left\0right\0top\0bottom\0corner\0" );

						if ( !interwebz && GET_VARIABLE( g_variables.m_players_health_bar_side, int ) == bar_side_corner )
							menu_widgets::combo( "which corner##player health bar", &GET_VARIABLE( g_variables.m_players_health_bar_corner_pick, int ),
						                  "bottom left\0bottom right\0top left\0top right\0" );

						if ( !interwebz && GET_VARIABLE( g_variables.m_players_health_bar_side, int ) == bar_side_corner && !GET_VARIABLE( g_variables.m_players_box, bool ) ) {
							menu_widgets::slider_float( "corner rounding##player health bar", &GET_VARIABLE( g_variables.m_players_health_bar_corner_rounding, float ), 0.f, 20.f, "%.0f px",
						                        ImGuiSliderFlags_AlwaysClamp );
							menu_widgets::slider_float( "corner size##player health bar", &GET_VARIABLE( g_variables.m_players_health_bar_corner_size, float ), 0.1f, 1.f, "%.2f",
						                        ImGuiSliderFlags_AlwaysClamp );
						}

						if ( !interwebz ) {
							menu_widgets::slider_float( "bar thickness##player health bar", &GET_VARIABLE( g_variables.m_players_health_bar_thickness, float ), 1.f, 10.f, "%.0f px",
						                        ImGuiSliderFlags_AlwaysClamp );

							menu_widgets::checkbox( "health bar outline", &GET_VARIABLE( g_variables.m_players_health_bar_outline, bool ) );
						}
						menu_widgets::checkbox( "custom health bar color", &GET_VARIABLE( g_variables.m_players_health_bar_custom_color, bool ) );

						if ( GET_VARIABLE( g_variables.m_players_health_bar_custom_color, bool ) ) {
							menu_widgets::color( !interwebz && GET_VARIABLE( g_variables.m_players_health_bar_gradient, bool ) ? "top color##health bar color"
						                                                                   : "bar color##health bar color",
						                       &GET_VARIABLE( g_variables.m_players_health_bar_color, c_color ), color_picker_alpha_flags );

							if ( !interwebz )
								menu_widgets::checkbox( "gradient##health bar", &GET_VARIABLE( g_variables.m_players_health_bar_gradient, bool ) );

							if ( !interwebz && GET_VARIABLE( g_variables.m_players_health_bar_gradient, bool ) )
								menu_widgets::color( "bottom color##health bar bottom color", &GET_VARIABLE( g_variables.m_players_health_bar_bottom_color, c_color ),
							                       color_picker_alpha_flags );
						}

						menu_widgets::color( "background color##health bar background color", &GET_VARIABLE( g_variables.m_players_health_bar_bg_color, c_color ),
					                       color_picker_alpha_flags );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "health number##player", &GET_VARIABLE( g_variables.m_players_health_text, bool ) );
			if ( GET_VARIABLE( g_variables.m_players_health_text, bool ) ) {
				ImGui::OptionPopup(
					"health number settings##player health number settings",
					[ & ]( ) {
						menu_widgets::checkbox( "health number suffix", &GET_VARIABLE( g_variables.m_players_health_suffix, bool ) );
						menu_widgets::combo( "health number style", &GET_VARIABLE( g_variables.m_players_health_text_style, int ), "standalone bottom\0follow health bar\0" );

						menu_widgets::checkbox( "custom health number color", &GET_VARIABLE( g_variables.m_players_health_text_custom_color, bool ) );

						if ( GET_VARIABLE( g_variables.m_players_health_text_custom_color, bool ) )
							menu_widgets::color( "number color##player health number color", &GET_VARIABLE( g_variables.m_players_health_text_color, c_color ), color_picker_alpha_flags );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "weapon name##player", &GET_VARIABLE( g_variables.m_weapon_name, bool ) );
			if ( GET_VARIABLE( g_variables.m_weapon_name, bool ) ) {
				ImGui::SameLine( );
				menu_widgets::color( "##weapon name color", &GET_VARIABLE( g_variables.m_weapon_name_color, c_color ), color_picker_alpha_flags );
			}

			menu_widgets::checkbox( "weapon icon##player", &GET_VARIABLE( g_variables.m_weapon_icon, bool ) );
			if ( GET_VARIABLE( g_variables.m_weapon_icon, bool ) ) {
				ImGui::SameLine( );
				menu_widgets::color( "##weapon icon color", &GET_VARIABLE( g_variables.m_weapon_icon_color, c_color ), color_picker_alpha_flags );
			}

			menu_widgets::checkbox( "weapon ammo bar##player", &GET_VARIABLE( g_variables.m_player_ammo_bar, bool ) );
			if ( GET_VARIABLE( g_variables.m_player_ammo_bar, bool ) ) {
				ImGui::SameLine( );
				menu_widgets::color( "##player ammo bar color", &GET_VARIABLE( g_variables.m_player_ammo_bar_color, c_color ), color_picker_alpha_flags );
			}

			menu_widgets::checkbox( "distance##player", &GET_VARIABLE( g_variables.m_players_distance, bool ) );
			if ( GET_VARIABLE( g_variables.m_players_distance, bool ) ) {
				ImGui::OptionPopup(
					"distance settings##player distance settings",
					[ & ]( ) {
						menu_widgets::combo( "unit##player distance", &GET_VARIABLE( g_variables.m_players_distance_unit, int ), "meters\0units\0feet\0" );

						menu_widgets::color( "distance color##player distance color", &GET_VARIABLE( g_variables.m_players_distance_color, c_color ), color_picker_alpha_flags );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "flags##player", &GET_VARIABLE( g_variables.m_players_flags, bool ) );
			if ( GET_VARIABLE( g_variables.m_players_flags, bool ) ) {
				ImGui::OptionPopup(
					"flag settings##player flag settings",
					[ & ]( ) {
						menu_widgets::multiselect( "flags##player flag list", GET_VARIABLE( g_variables.m_player_flags, std::vector< bool > ),
					                       { "money", "armor", "helmet", "defuse kit", "defusing", "walking", "scoped", "flashed", "carrying bomb",
					                         "grabbing hostage", "immune", "wallbangable", "flashkill" },
					                       GET_VARIABLE( g_variables.m_player_flags, std::vector< bool > ).size( ) );

						menu_widgets::color( "flag color##player flag color", &GET_VARIABLE( g_variables.m_players_flags_color, c_color ), color_picker_alpha_flags );

						menu_widgets::color( "alert color##player flag alert color", &GET_VARIABLE( g_variables.m_players_flags_alert_color, c_color ), color_picker_alpha_flags );
					},
					ImVec2( 220.f, -1.f ) );
			}
		}

		ImGui::BeginDisabled( !GET_VARIABLE( g_variables.m_players, bool ) );

		menu_widgets::checkbox( "player skeleton", &GET_VARIABLE( g_variables.m_players_skeleton, bool ) );
		if ( GET_VARIABLE( g_variables.m_players_skeleton, bool ) ) {
			ImGui::OptionPopup(
				"skeleton settings##player skeleton settings",
				[ & ]( ) {
					menu_widgets::checkbox( "visibility colors##player skeleton", &GET_VARIABLE( g_variables.m_players_skeleton_visibility_colors, bool ) );

					if ( GET_VARIABLE( g_variables.m_players_skeleton_visibility_colors, bool ) ) {
						menu_widgets::color( "visible##player skeleton visible color", &GET_VARIABLE( g_variables.m_players_skeleton_visible_color, c_color ), color_picker_alpha_flags );
						menu_widgets::color( "invisible##player skeleton invisible color", &GET_VARIABLE( g_variables.m_players_skeleton_invisible_color, c_color ),
					                       color_picker_alpha_flags );
					} else {
						menu_widgets::color( "skeleton color##player skeleton color", &GET_VARIABLE( g_variables.m_players_skeleton_color, c_color ), color_picker_alpha_flags );
					}

					menu_widgets::combo( "skeleton type##player skeleton", &GET_VARIABLE( g_variables.m_players_skeleton_type, int ), "normal\0lag compensated\0smooth\0" );
					menu_widgets::slider_float( "thickness##player skeleton", &GET_VARIABLE( g_variables.m_players_skeleton_thickness, float ), 0.5f, 5.f, "%.1f px",
				                        ImGuiSliderFlags_AlwaysClamp );
					menu_widgets::checkbox( "circle joints##player skeleton", &GET_VARIABLE( g_variables.m_players_skeleton_circle_joints, bool ) );
				},
				ImVec2( 220.f, -1.f ) );
		}


		menu_widgets::checkbox( "show hitboxes", &GET_VARIABLE( g_variables.m_players_hitboxes, bool ) );
		if ( GET_VARIABLE( g_variables.m_players_hitboxes, bool ) ) {
			ImGui::OptionPopup(
				"hitboxes settings##player hitboxes settings",
				[ & ]( ) {
					menu_widgets::combo( "show##player hitboxes", &GET_VARIABLE( g_variables.m_players_hitboxes_mode, int ), "always\0on hit\0" );
					menu_widgets::color( "color##player hitboxes color", &GET_VARIABLE( g_variables.m_players_hitboxes_color, c_color ), color_picker_alpha_flags );
					menu_widgets::slider_float( "thickness##player hitboxes", &GET_VARIABLE( g_variables.m_players_hitboxes_thickness, float ), 0.5f, 5.f, "%.1f px",
				                        ImGuiSliderFlags_AlwaysClamp );
					if ( GET_VARIABLE( g_variables.m_players_hitboxes_mode, int ) == 1 )
						menu_widgets::slider_float( "duration##player hitboxes", &GET_VARIABLE( g_variables.m_players_hitboxes_duration, float ), 0.1f, 10.f, "%.1f s",
					                        ImGuiSliderFlags_AlwaysClamp );
				},
				ImVec2( 220.f, -1.f ) );
		}


		menu_widgets::checkbox( "damage numbers", &GET_VARIABLE( g_variables.m_damage_numbers, bool ) );
		if ( GET_VARIABLE( g_variables.m_damage_numbers, bool ) ) {
			ImGui::OptionPopup(
				"damage numbers settings",
				[ & ]( ) {
					menu_widgets::color( "damage numbers color##damage numbers color", &GET_VARIABLE( g_variables.m_damage_numbers_color, c_color ), color_picker_alpha_flags );
					menu_widgets::slider_float( "duration", &GET_VARIABLE( g_variables.m_damage_numbers_duration, float ), 0.2f, 5.f, "%.1f s" );
					menu_widgets::slider_float( "rise speed", &GET_VARIABLE( g_variables.m_damage_numbers_speed, float ), 0.f, 100.f, "%.0f u/s" );
					menu_widgets::checkbox( "stack fast hits", &GET_VARIABLE( g_variables.m_damage_numbers_stack, bool ) );
				},
				ImVec2( 220.f, -1.f ) );
		}

		menu_widgets::checkbox( ( "out of fov arrows" ), &GET_VARIABLE( g_variables.m_out_of_fov_arrows, bool ) );
		if ( GET_VARIABLE( g_variables.m_out_of_fov_arrows, bool ) ) {
			ImGui::OptionPopup(
				"fov arrows settings",
				[ & ]( ) {
					menu_widgets::combo( "arrows show##out of fov arrows type", &GET_VARIABLE( g_variables.m_out_of_fov_arrows_type, int ), "players\0enemy sounds\0players + sounds\0" );

					const int arrows_type = GET_VARIABLE( g_variables.m_out_of_fov_arrows_type, int );

					if ( arrows_type != 1 ) {
						menu_widgets::color( "visible color##out of fov arrows color", &GET_VARIABLE( g_variables.m_out_of_fov_arrows_color, c_color ), color_picker_alpha_flags );
						menu_widgets::color( "behind wall color##out of fov arrows wall color", &GET_VARIABLE( g_variables.m_out_of_fov_arrows_wall_color, c_color ),
					                       color_picker_alpha_flags );
					}

					if ( arrows_type != 0 ) {
						menu_widgets::color( "sound color##out of fov arrows sound color", &GET_VARIABLE( g_variables.m_out_of_fov_arrows_sound_color, c_color ), color_picker_alpha_flags );
						menu_widgets::slider_float( "sound arrow duration", &GET_VARIABLE( g_variables.m_out_of_fov_arrows_sound_duration, float ), 0.2f, 5.f, "%.1f s" );
						menu_widgets::checkbox( "sound arrow fade", &GET_VARIABLE( g_variables.m_out_of_fov_arrows_sound_fade, bool ) );

						menu_widgets::slider_float( "min volume##sound esp arrows", &GET_VARIABLE( g_variables.m_sound_esp_min_volume, float ), 0.f, 1.f, "%.2f", ImGuiSliderFlags_AlwaysClamp );
						menu_widgets::slider_float( "max distance##sound esp arrows", &GET_VARIABLE( g_variables.m_sound_esp_max_distance, float ), 0.f, 6000.f, "%.0f u",
					                        ImGuiSliderFlags_AlwaysClamp );
					}

					menu_widgets::combo( "arrows style##out of fov arrows style", &GET_VARIABLE( g_variables.m_out_of_fov_arrows_style, int ), "default\0interium\0" );
					menu_widgets::slider_float( "arrows width", &GET_VARIABLE( g_variables.m_out_of_fov_arrows_width, float ), 1.f, 60.f, "%.1f px" );
					menu_widgets::slider_float( "arrows height", &GET_VARIABLE( g_variables.m_out_of_fov_arrows_height, float ), 1.f, 60.f, "%.1f px" );
					menu_widgets::slider_int( "arrows distance", &GET_VARIABLE( g_variables.m_out_of_fov_arrows_distance, int ), 10, 500, "%d px" );
					if ( arrows_type != 1 )

					menu_widgets::checkbox( "follow aspect ratio", &GET_VARIABLE( g_variables.m_out_of_fov_arrows_aspect, bool ) );
				},
				ImVec2( 220.f, -1.f ) );
		}

		ImGui::EndDisabled( );
	}
	menu_group_end( );

	menu_columns_next( );

	if ( menu_group_begin( "chams" ) ) {
		menu_widgets::checkbox( "enable enemy chams", &GET_VARIABLE( g_variables.m_chams_enable, bool ) );

		ImGui::BeginDisabled( !GET_VARIABLE( g_variables.m_chams_enable, bool ) );

		chams_dropdown( "visible material", GET_VARIABLE( g_variables.m_chams_visible_layers, std::vector< int > ), GET_VARIABLE( g_variables.m_chams_visible_colors, std::vector< c_color > ), GET_VARIABLE( g_variables.m_chams_visible_dark_colors, std::vector< c_color > ) );
		chams_dropdown( "occluded material", GET_VARIABLE( g_variables.m_chams_occluded_layers, std::vector< int > ), GET_VARIABLE( g_variables.m_chams_occluded_colors, std::vector< c_color > ), GET_VARIABLE( g_variables.m_chams_occluded_dark_colors, std::vector< c_color > ) );

		menu_widgets::checkbox( "ragdolls##chams ragdolls", &GET_VARIABLE( g_variables.m_chams_ragdolls, bool ) );

		chams_dropdown( "shot material", GET_VARIABLE( g_variables.m_chams_shot_layers, std::vector< int > ), GET_VARIABLE( g_variables.m_chams_shot_colors, std::vector< c_color > ), GET_VARIABLE( g_variables.m_chams_shot_dark_colors, std::vector< c_color > ) );

		if ( has_layers( GET_VARIABLE( g_variables.m_chams_shot_layers, std::vector< int > ) ) ) {
			menu_widgets::slider_float( "shot duration", &GET_VARIABLE( g_variables.m_chams_shot_duration, float ), 0.2f, 10.f, "%.1f s", ImGuiSliderFlags_AlwaysClamp );
			menu_widgets::checkbox( "shot xqz", &GET_VARIABLE( g_variables.m_chams_shot_xqz, bool ) );
		}

		chams_dropdown( "sound material", GET_VARIABLE( g_variables.m_chams_sound_layers, std::vector< int > ), GET_VARIABLE( g_variables.m_chams_sound_colors, std::vector< c_color > ), GET_VARIABLE( g_variables.m_chams_sound_dark_colors, std::vector< c_color > ) );

		if ( has_layers( GET_VARIABLE( g_variables.m_chams_sound_layers, std::vector< int > ) ) ) {
			menu_widgets::slider_float( "sound duration", &GET_VARIABLE( g_variables.m_chams_sound_duration, float ), 0.2f, 5.f, "%.1f s" );
			menu_widgets::checkbox( "sound fade", &GET_VARIABLE( g_variables.m_chams_sound_fade, bool ) );

			menu_widgets::slider_float( "sound min volume##sound esp chams", &GET_VARIABLE( g_variables.m_sound_esp_min_volume, float ), 0.f, 1.f, "%.2f", ImGuiSliderFlags_AlwaysClamp );
			menu_widgets::slider_float( "sound max distance##sound esp chams", &GET_VARIABLE( g_variables.m_sound_esp_max_distance, float ), 0.f, 6000.f, "%.0f u",
			                    ImGuiSliderFlags_AlwaysClamp );
		}

		ImGui::EndDisabled( );

		menu_widgets::checkbox( "enable local chams", &GET_VARIABLE( g_variables.m_chams_local_enable, bool ) );

		ImGui::BeginDisabled( !GET_VARIABLE( g_variables.m_chams_local_enable, bool ) );

		chams_dropdown( "weapon material", GET_VARIABLE( g_variables.m_chams_weapon_layers, std::vector< int > ), GET_VARIABLE( g_variables.m_chams_weapon_colors, std::vector< c_color > ), GET_VARIABLE( g_variables.m_chams_weapon_dark_colors, std::vector< c_color > ) );
		chams_dropdown( "gloves material", GET_VARIABLE( g_variables.m_chams_arms_layers, std::vector< int > ), GET_VARIABLE( g_variables.m_chams_arms_colors, std::vector< c_color > ), GET_VARIABLE( g_variables.m_chams_arms_dark_colors, std::vector< c_color > ) );
		chams_dropdown( "sleeve material", GET_VARIABLE( g_variables.m_chams_sleeve_layers, std::vector< int > ), GET_VARIABLE( g_variables.m_chams_sleeve_colors, std::vector< c_color > ), GET_VARIABLE( g_variables.m_chams_sleeve_dark_colors, std::vector< c_color > ) );
		chams_dropdown( "trail material", GET_VARIABLE( g_variables.m_chams_trail_layers, std::vector< int > ), GET_VARIABLE( g_variables.m_chams_trail_colors, std::vector< c_color > ), GET_VARIABLE( g_variables.m_chams_trail_dark_colors, std::vector< c_color > ) );

		if ( has_layers( GET_VARIABLE( g_variables.m_chams_trail_layers, std::vector< int > ) ) ) {
			menu_widgets::slider_float( "trail length", &GET_VARIABLE( g_variables.m_chams_trail_time, float ), 0.05f, 1.5f, "%.2f s", ImGuiSliderFlags_AlwaysClamp );
			menu_widgets::slider_int( "trail ghosts", &GET_VARIABLE( g_variables.m_chams_trail_ghosts, int ), 1, 64, "%d", ImGuiSliderFlags_AlwaysClamp );
			menu_widgets::checkbox( "trail gradient", &GET_VARIABLE( g_variables.m_chams_trail_gradient, bool ) );
		}

		ImGui::EndDisabled( );
	}
	menu_group_end( );

	if ( menu_group_begin( "glow" ) ) {
		menu_widgets::checkbox( "player glow", &GET_VARIABLE( g_variables.m_glow_enable, bool ) );
		if ( GET_VARIABLE( g_variables.m_glow_enable, bool ) ) {
			ImGui::OptionPopup(
				"player glow settings",
				[ & ]( ) {
					const bool legacy   = GET_VARIABLE( g_variables.m_glow_legacy, bool );
					const bool gradient = !legacy && GET_VARIABLE( g_variables.m_glow_gradient, bool );

					menu_widgets::color( gradient ? "visible inner##player vis glow color" : "player visible##player vis glow color", &GET_VARIABLE( g_variables.m_glow_vis_color, c_color ),
				                       color_picker_alpha_flags );

					if ( gradient )
						menu_widgets::color( "visible outer##player vis glow outer color", &GET_VARIABLE( g_variables.m_glow_vis_outer_color, c_color ), color_picker_alpha_flags );

					menu_widgets::color( gradient ? "invisible inner##player invis glow color" : "player invisible##player invis glow color",
				                       &GET_VARIABLE( g_variables.m_glow_invis_color, c_color ), color_picker_alpha_flags );

					if ( gradient )
						menu_widgets::color( "invisible outer##player invis glow outer color", &GET_VARIABLE( g_variables.m_glow_invis_outer_color, c_color ), color_picker_alpha_flags );

					menu_widgets::checkbox( "accent wave##player glow", &GET_VARIABLE( g_variables.m_glow_wave, bool ) );
					if ( GET_VARIABLE( g_variables.m_glow_wave, bool ) ) {
						menu_widgets::color( "wave color##player glow wave", &GET_VARIABLE( g_variables.m_glow_wave_color, c_color ), color_picker_no_alpha_flags );
						menu_widgets::slider_float( "wave speed##player glow wave", &GET_VARIABLE( g_variables.m_glow_wave_speed, float ), 0.05f, 4.f, "%.2fx", ImGuiSliderFlags_AlwaysClamp );
						if ( !legacy )
							menu_widgets::slider_float( "wave size##player glow wave", &GET_VARIABLE( g_variables.m_glow_wave_size, float ), 0.05f, 2.f, "%.2f", ImGuiSliderFlags_AlwaysClamp );
						menu_widgets::slider_float( "wave strength##player glow wave", &GET_VARIABLE( g_variables.m_glow_wave_strength, float ), 0.f, 1.f, "%.2f",
					                        ImGuiSliderFlags_AlwaysClamp );
						if ( !legacy ) {
							menu_widgets::slider_float( "wave angle##player glow wave", &GET_VARIABLE( g_variables.m_glow_wave_angle, float ), -180.f, 180.f, "%.0f deg",
						                        ImGuiSliderFlags_AlwaysClamp );
							menu_widgets::checkbox( "follow player##player glow wave", &GET_VARIABLE( g_variables.m_glow_wave_player, bool ) );
						}
					}

					menu_widgets::checkbox( "edge pulse##player glow", &GET_VARIABLE( g_variables.m_glow_pulse, bool ) );
					if ( GET_VARIABLE( g_variables.m_glow_pulse, bool ) ) {
						menu_widgets::slider_float( "pulse speed##player glow pulse", &GET_VARIABLE( g_variables.m_glow_pulse_speed, float ), 0.1f, 4.f, "%.1fx", ImGuiSliderFlags_AlwaysClamp );
						menu_widgets::slider_float( "pulse min##player glow pulse", &GET_VARIABLE( g_variables.m_glow_pulse_min, float ), 0.f, 95.f, "%.0f%%", ImGuiSliderFlags_AlwaysClamp );
					}

					menu_widgets::checkbox( "legacy##player glow", &GET_VARIABLE( g_variables.m_glow_legacy, bool ) );
					if ( legacy ) {
						menu_widgets::combo( "style##player glow legacy", &GET_VARIABLE( g_variables.m_glow_legacy_style, int ), "default\0rim\0outline\0pulse\0" );
						return;
					}

					menu_widgets::checkbox( "normal blending##player glow", &GET_VARIABLE( g_variables.m_glow_normal_blend, bool ) );

					if ( GET_VARIABLE( g_variables.m_glow_normal_blend, bool ) )
						menu_widgets::slider_float( "thickness##player glow", &GET_VARIABLE( g_variables.m_glow_thickness, float ), 2.f, 30.f, "%.0f px", ImGuiSliderFlags_AlwaysClamp );

					menu_widgets::checkbox( "gradient##player glow", &GET_VARIABLE( g_variables.m_glow_gradient, bool ) );

					if ( gradient )
						menu_widgets::slider_float( "inner size##player glow gradient", &GET_VARIABLE( g_variables.m_glow_gradient_inner, float ), 0.f, 100.f, "%.0f%%",
					                        ImGuiSliderFlags_AlwaysClamp );
				},
				ImVec2( 220.f, -1.f ) );
		}

		/* inner glow targets come from the player esp pass ( esp.cpp collect_players ), player glow runs alone */
		ImGui::BeginDisabled( !GET_VARIABLE( g_variables.m_players, bool ) );
		menu_widgets::checkbox( "internal player glow", &GET_VARIABLE( g_variables.m_inner_glow, bool ) );
		if ( GET_VARIABLE( g_variables.m_inner_glow, bool ) ) {
			ImGui::OptionPopup(
				"internal player glow settings",
				[ & ]( ) {
					menu_widgets::color( "player visible##inner glow vis color", &GET_VARIABLE( g_variables.m_inner_glow_vis_color, c_color ), color_picker_alpha_flags );
					menu_widgets::color( "player invisible##inner glow invis color", &GET_VARIABLE( g_variables.m_inner_glow_invis_color, c_color ), color_picker_alpha_flags );
					menu_widgets::checkbox( "follow bones##inner glow", &GET_VARIABLE( g_variables.m_inner_glow_bones, bool ) );
					if ( GET_VARIABLE( g_variables.m_inner_glow_bones, bool ) )
						menu_widgets::slider_float( "width##inner glow", &GET_VARIABLE( g_variables.m_inner_glow_bone_width, float ), 10.f, 150.f, "%.0f%%", ImGuiSliderFlags_AlwaysClamp );
					else
						menu_widgets::slider_float( "size##inner glow", &GET_VARIABLE( g_variables.m_inner_glow_size, float ), 2.f, 30.f, "%.0f px", ImGuiSliderFlags_AlwaysClamp );
					menu_widgets::slider_float( "intensity##inner glow", &GET_VARIABLE( g_variables.m_inner_glow_intensity, float ), 0.25f, 4.f, "%.2fx", ImGuiSliderFlags_AlwaysClamp );
				},
				ImVec2( 220.f, -1.f ) );
		}
		ImGui::EndDisabled( );
	}
	menu_group_end( );

	if ( menu_group_begin( "items" ) ) {
<<<<<<< HEAD
=======
		menu_widgets::checkbox( "dropped weapons", &GET_VARIABLE( g_variables.m_dropped_weapons, bool ) );
		if ( GET_VARIABLE( g_variables.m_dropped_weapons, bool ) ) {
			ImGui::OptionPopup(
				"dropped weapons settings",
				[ & ]( ) {
					menu_widgets::checkbox( "bounding box##dropped weapons", &GET_VARIABLE( g_variables.m_dropped_weapons_box, bool ) );
					if ( GET_VARIABLE( g_variables.m_dropped_weapons_box, bool ) ) {
						menu_widgets::color( "box color##dropped weapons bounding box color", &GET_VARIABLE( g_variables.m_dropped_weapons_box_color, c_color ), color_picker_alpha_flags );

						menu_widgets::checkbox( "corner bounding box##dropped weapons", &GET_VARIABLE( g_variables.m_dropped_weapons_box_corner, bool ) );
						menu_widgets::checkbox( "bounding box outline##dropped weapons", &GET_VARIABLE( g_variables.m_dropped_weapons_box_outline, bool ) );

						if ( GET_VARIABLE( g_variables.m_dropped_weapons_box_outline, bool ) )
							menu_widgets::color( "outline color##dropped weapons bounding box outline color", &GET_VARIABLE( g_variables.m_dropped_weapons_box_outline_color, c_color ),
						                       color_picker_alpha_flags );
					}

					menu_widgets::checkbox( "name##dropped weapons", &GET_VARIABLE( g_variables.m_dropped_weapons_name, bool ) );
					if ( GET_VARIABLE( g_variables.m_dropped_weapons_name, bool ) ) {
						ImGui::SameLine( );
						menu_widgets::color( "##dropped weapons name color", &GET_VARIABLE( g_variables.m_dropped_weapons_name_color, c_color ), color_picker_alpha_flags );
					}

					menu_widgets::checkbox( "icons##dropped weapons icon", &GET_VARIABLE( g_variables.m_dropped_weapons_icon, bool ) );
					if ( GET_VARIABLE( g_variables.m_dropped_weapons_icon, bool ) ) {
						ImGui::SameLine( );
						menu_widgets::color( "##dropped weapons icon color", &GET_VARIABLE( g_variables.m_dropped_weapons_icon_color, c_color ), color_picker_alpha_flags );
					}

					menu_widgets::checkbox( "glow##dropped weapons", &GET_VARIABLE( g_variables.m_dropped_weapons_glow, bool ) );
					if ( GET_VARIABLE( g_variables.m_dropped_weapons_glow, bool ) ) {
						menu_widgets::color( "glow visible##dropped weapons glow vis color", &GET_VARIABLE( g_variables.m_dropped_weapons_glow_vis_color, c_color ),
					                       color_picker_alpha_flags );
						menu_widgets::color( "glow invisible##dropped weapons glow invis color", &GET_VARIABLE( g_variables.m_dropped_weapons_glow_invis_color, c_color ),
					                       color_picker_alpha_flags );
					}
					menu_vp_items_dropped( );
				},
				ImVec2( 220.f, -1.f ) );
		}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

		menu_widgets::checkbox( "planted bomb", &GET_VARIABLE( g_variables.m_bomb_esp, bool ) );
		if ( GET_VARIABLE( g_variables.m_bomb_esp, bool ) ) {
			ImGui::OptionPopup(
				"planted bomb settings",
				[ & ]( ) {
					menu_widgets::checkbox( "icon##bomb esp", &GET_VARIABLE( g_variables.m_bomb_esp_icon, bool ) );
					menu_widgets::checkbox( "countdown##bomb esp", &GET_VARIABLE( g_variables.m_bomb_esp_timer, bool ) );

					menu_widgets::color( "ticking##bomb esp color", &GET_VARIABLE( g_variables.m_bomb_esp_color, c_color ), color_picker_alpha_flags );

					menu_widgets::color( "defuse in time##bomb esp defuse color", &GET_VARIABLE( g_variables.m_bomb_esp_defuse_color, c_color ), color_picker_alpha_flags );

					menu_widgets::color( "defuse too late##bomb esp fail color", &GET_VARIABLE( g_variables.m_bomb_esp_fail_color, c_color ), color_picker_alpha_flags );
				},
				ImVec2( 220.f, -1.f ) );
		}

		menu_widgets::checkbox( "bomb timer bar", &GET_VARIABLE( g_variables.m_bomb_timer_bar, bool ) );
		if ( GET_VARIABLE( g_variables.m_bomb_timer_bar, bool ) ) {
			ImGui::OptionPopup(
				"bomb timer bar settings", [ & ]( ) { menu_widgets::slider_int( "height##bomb timer bar", &GET_VARIABLE( g_variables.m_bomb_timer_bar_position, int ), 0, 1000, "%d px" ); },
				ImVec2( 220.f, -1.f ) );
		}

		menu_vp_items( );
	}
	menu_group_end( );

	menu_columns_end( );
}
