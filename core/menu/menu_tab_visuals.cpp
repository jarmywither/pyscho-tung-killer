#include "menu_internal.h"
#include "menu_esp_state.h"
#include "particle_shapes.h"
#include "websurf_math.h"

void menu_vp_weather_precip( );
void menu_vp_removals( );
void menu_vp_hud_scope( );
void menu_vp_hud_hat( );
void menu_vp_hud_misc( );
void menu_vp_mapgeo( );
void menu_vp_world_modulation( );
void menu_vp_world_light( );
void menu_vp_world_fog( );
void menu_vp_world_removals( );
void menu_vp_surface( );
void menu_vp_impacts( );

static void bool_combo( const char* label, std::initializer_list< std::pair< const char*, bool* > > items )
{
	std::vector< const char* > names;
	std::vector< bool > flags;
	for ( const auto& [ name, var ] : items ) {
		names.push_back( name );
		flags.push_back( *var );
	}
	if ( !ImGui::MultiCombo( label, flags, names, static_cast< int >( names.size( ) ) ) )
		return;
	int i = 0;
	for ( const auto& item : items )
		*item.second = flags[ i++ ];
}

void n_menu::impl_t::tab_visuals( )
{
	switch ( this->m_subtab ) {
	case 0: esp_ui::draw_page( ); break;
	case 1: {
		menu_columns_begin( );

		if ( menu_group_begin( "world" ) ) {
			modulation_row( "world modulation", g_variables.m_world_modulation, g_variables.m_world_modulation_color,
			                g_variables.m_world_modulation_brightness );
			modulation_row( "prop modulation", g_variables.m_prop_modulation, g_variables.m_prop_modulation_color,
			                g_variables.m_prop_modulation_brightness );
			modulation_row( "skybox modulation", g_variables.m_skybox_modulation, g_variables.m_skybox_modulation_color,
			                g_variables.m_skybox_modulation_brightness );

			menu_vp_world_modulation( );

			ImGui::Checkbox( "lighting modulation", &GET_VARIABLE( g_variables.m_lighting_modulation, bool ) );
			if ( GET_VARIABLE( g_variables.m_lighting_modulation, bool ) ) {
				ImGui::OptionPopup(
					"lighting modulation settings",
					[ & ]( ) {
						ImGui::ColorEdit4( "color##lighting modulation", &GET_VARIABLE( g_variables.m_lighting_modulation_color, c_color ),
						                   color_picker_no_alpha_flags );
						ImGui::SliderFloat( "intensity##lighting modulation", &GET_VARIABLE( g_variables.m_lighting_modulation_scale, float ), 0.f, 2.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );
						ImGui::Checkbox( "light glows##lighting modulation", &GET_VARIABLE( g_variables.m_lighting_modulation_glows, bool ) );
						if ( GET_VARIABLE( g_variables.m_lighting_modulation_glows, bool ) )
							ImGui::SliderFloat( "glow brightness##lighting modulation",
							                    &GET_VARIABLE( g_variables.m_lighting_modulation_glow_brightness, float ), 0.f, 400.f, "%.0f%%",
							                    ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_vp_world_light( );

			ImGui::Label( "visual preset" );
			if ( ImGui::Button( "apply CS:GO-style lighting##world preset", ImVec2( -1.f, 22.f ) ) ) {
				// Preset is a one-shot setup of existing CS2-native controls; users can tune them afterward.
				GET_VARIABLE( g_variables.m_nightmode, bool ) = false;
				GET_VARIABLE( g_variables.m_volumetric_fog, bool ) = false;
				GET_VARIABLE( g_variables.m_fog, bool ) = false;
				GET_VARIABLE( g_variables.m_fullbright, bool ) = false;
				GET_VARIABLE( g_variables.m_sun_angle, bool ) = false;
				GET_VARIABLE( g_variables.m_world_modulation, bool ) = false;
				GET_VARIABLE( g_variables.m_prop_modulation, bool ) = false;
				GET_VARIABLE( g_variables.m_skybox_modulation, bool ) = false;
				GET_VARIABLE( g_variables.m_sun_modulation, bool ) = false;
				GET_VARIABLE( g_variables.m_cloud_modulation, bool ) = false;
				GET_VARIABLE( g_variables.m_engine_bloom, bool ) = false;
				GET_VARIABLE( g_variables.m_engine_bloom_intensity, float ) = 0.f;
				GET_VARIABLE( g_variables.m_engine_gamma, bool ) = true;
				GET_VARIABLE( g_variables.m_engine_gamma_value, float ) = 2.2f;
				GET_VARIABLE( g_variables.m_engine_exposure, bool ) = true;
				GET_VARIABLE( g_variables.m_engine_exposure_value, float ) = 100.f;
				GET_VARIABLE( g_variables.m_ambient_light, bool ) = false;
				GET_VARIABLE( g_variables.m_lighting_modulation, bool ) = false;
				reset_color_correction( );
				GET_VARIABLE( g_variables.m_color_correction, bool ) = true;
				GET_VARIABLE( g_variables.m_color_correction_contrast, float ) = 1.05f;
				GET_VARIABLE( g_variables.m_color_correction_saturation, float ) = 1.03f;
			}
			ImGui::TextDisabled( "CS2-native controls only. Applying overwrites the world-lighting and color-grade settings above." );

			ImGui::Checkbox( "fullbright", &GET_VARIABLE( g_variables.m_fullbright, bool ) );

			ImGui::Checkbox( "skybox changer", &GET_VARIABLE( g_variables.m_skybox_enabled, bool ) );
			if ( GET_VARIABLE( g_variables.m_skybox_enabled, bool ) ) {
				ImGui::OptionPopup(
					"skybox changer settings",
					[ & ]( ) {
						// CS2-native skies; custom Source 2 cubemaps are rescanned when the combo opens.
						static const char* const k_skyboxes[] = { "off",        "cloudy", "night",   nullptr,      nullptr, nullptr, nullptr,
						                                          nullptr,      nullptr,  "italy",   "jungle",     "office", "daylight", nullptr,
						                                          nullptr,      nullptr,  nullptr,   "nuke",       nullptr, nullptr, "vertigo",
						                                          nullptr,      "dust",   "aztec" };
						static_assert( IM_ARRAYSIZE( k_skyboxes ) == e_skybox_type::skybox_minecraft );

						int& skybox         = GET_VARIABLE( g_variables.m_skybox, int );
						std::string& custom = GET_VARIABLE( g_variables.m_skybox_custom, std::string );
						const char* preview = skybox == e_skybox_type::skybox_custom ? custom.c_str( )
						                      : skybox >= 0 && skybox < e_skybox_type::skybox_minecraft && k_skyboxes[ skybox ]
						                          ? k_skyboxes[ skybox ]
						                          : "off";
						if ( ImGui::BeginCombo( "skybox##cs2", preview ) ) {
							if ( ImGui::IsWindowAppearing( ) )
								g_edicts.scan_custom_skyboxes( );

							for ( int i = 0; i < e_skybox_type::skybox_minecraft; i++ )
								if ( k_skyboxes[ i ] && ImGui::Selectable( k_skyboxes[ i ], skybox == i ) )
									skybox = i;

							for ( const std::string& name : g_edicts.m_custom_skyboxes )
								if ( ImGui::Selectable( name.c_str( ), skybox == e_skybox_type::skybox_custom && custom == name ) ) {
									skybox = e_skybox_type::skybox_custom;
									custom = name;
								}

							ImGui::EndCombo( );
						}
					},
					ImVec2( 240.f, -1.f ) );
			}

			ImGui::Checkbox( "sun angle", &GET_VARIABLE( g_variables.m_sun_angle, bool ) );
			if ( GET_VARIABLE( g_variables.m_sun_angle, bool ) ) {
				ImGui::OptionPopup(
					"sun angle settings",
					[ & ]( ) {
						ImGui::SliderFloat( "pitch##sun angle", &GET_VARIABLE( g_variables.m_sun_angle_pitch, float ), -180.f, 180.f, "%.1f" );
						ImGui::SliderFloat( "yaw##sun angle", &GET_VARIABLE( g_variables.m_sun_angle_yaw, float ), -180.f, 180.f, "%.1f" );
						ImGui::SliderFloat( "roll##sun angle", &GET_VARIABLE( g_variables.m_sun_angle_roll, float ), -180.f, 180.f, "%.1f" );

						ImGui::SliderFloat( "rotation speed##sun angle", &GET_VARIABLE( g_variables.m_sun_angle_speed, float ), 0.f, 90.f,
						                    "%.1f deg/s" );

						ImGui::SliderFloat( "shadow distance##sun angle", &GET_VARIABLE( g_variables.m_sun_angle_shadow_distance, float ), 0.f,
						                    3000.f, "%.0f u" );
					},
					ImVec2( 220.f, -1.f ) );
			}

			ImGui::Checkbox( "fog", &GET_VARIABLE( g_variables.m_fog, bool ) );
			if ( GET_VARIABLE( g_variables.m_fog, bool ) ) {
				ImGui::OptionPopup(
					"fog settings",
					[ & ]( ) {
						ImGui::ColorEdit4( "color##fog color picker", &GET_VARIABLE( g_variables.m_fog_color, c_color ), color_picker_alpha_flags );

						ImGui::SliderFloat( "start##fog", &GET_VARIABLE( g_variables.m_fog_start, float ), -5000.f, 5000.f, "%.0f u" );
						ImGui::SliderFloat( "end##fog", &GET_VARIABLE( g_variables.m_fog_end, float ), -5000.f, 5000.f, "%.0f u" );
						ImGui::SliderFloat( "density##fog", &GET_VARIABLE( g_variables.m_fog_density, float ), 0.f, 100.f, "%.0f%%",
						                    ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_vp_world_fog( );

			ImGui::Checkbox( "depth of field", &GET_VARIABLE( g_variables.m_engine_dof, bool ) );
			if ( GET_VARIABLE( g_variables.m_engine_dof, bool ) ) {
				ImGui::OptionPopup(
					"depth of field settings",
					[ & ]( ) {
						ImGui::SliderFloat( "near blurry##dof", &GET_VARIABLE( g_variables.m_engine_dof_near_blurry, float ), -500.f, 1000.f, "%.0f u" );
						ImGui::SliderFloat( "near crisp##dof", &GET_VARIABLE( g_variables.m_engine_dof_near_crisp, float ), -500.f, 1000.f, "%.0f u" );
						ImGui::SliderFloat( "far crisp##dof", &GET_VARIABLE( g_variables.m_engine_dof_far_crisp, float ), 0.f, 5000.f, "%.0f u" );
						ImGui::SliderFloat( "far blurry##dof", &GET_VARIABLE( g_variables.m_engine_dof_far_blurry, float ), 0.f, 10000.f, "%.0f u" );
						ImGui::SliderFloat( "tilt to ground##dof", &GET_VARIABLE( g_variables.m_engine_dof_tilt, float ), 0.f, 1.f, "%.2f" );
						ImGui::SliderFloat( "radius scale##dof", &GET_VARIABLE( g_variables.m_engine_dof_radius_scale, float ), 0.f, 2.f, "%.2f" );
						ImGui::SliderFloat( "max blur##dof", &GET_VARIABLE( g_variables.m_engine_dof_max_blur, float ), 0.f, 20.f, "%.1f" );
					},
					ImVec2( 220.f, -1.f ) );
			}
		}
		menu_group_end( );

		if ( menu_group_begin( "weather" ) ) {
			ImGui::Checkbox( "precipitation", &GET_VARIABLE( g_variables.m_precipitation, bool ) );
			if ( GET_VARIABLE( g_variables.m_precipitation, bool ) ) {
				ImGui::OptionPopup(
					"precipitation settings##precipitation settings",
					[ & ]( ) {
						ImGui::Combo( "type##precipitation", &GET_VARIABLE( g_variables.m_precipitation_type, int ),
						              "rain\0ash\0rain storm\0snow\0clipart\0embers\0stars\0glow stars\0glow snow\0meteor ash\0color snow\0wind rain\0color stars\0" );
						const int precip_type = GET_VARIABLE( g_variables.m_precipitation_type, int );
						menu_vp_weather_precip( );
						if ( ( precip_type > k_precip_clipart && precip_type < k_precip_clipart + 3 ) || precip_type == k_precip_clipart - 1 )
							ImGui::SliderFloat( "density##precipitation", &GET_VARIABLE( g_variables.m_precipitation_density, float ), 0.f, 200.f, "%.0f" );
						if ( precip_type != k_precip_clipart )
							return;
						ImGui::Combo( "shape##clipart", &GET_VARIABLE( g_variables.m_precipitation_clipart_shape, int ), n_particle_shape::k_names );
						// glow stars knobs; old configs' multicolor ( 2 modes back then ) = rainbow
						int& color_mode = GET_VARIABLE( g_variables.m_precipitation_clipart_color_mode, int );
						color_mode      = std::clamp( color_mode, 0, 1 );
						ImGui::Combo( "color mode##clipart", &color_mode, "single\0rainbow\0" );
						if ( !color_mode )
							ImGui::ColorEdit4( "color##clipart", &GET_VARIABLE( g_variables.m_precipitation_clipart_color, c_color ), color_picker_no_alpha_flags );
						else {
							ImGui::SliderFloat( "saturation##clipart", &GET_VARIABLE( g_variables.m_precipitation_clipart_saturation, float ), 0.f, 1.f, "%.2f" );
							ImGui::SliderFloat( "rainbow speed##clipart", &GET_VARIABLE( g_variables.m_precipitation_clipart_rainbow_speed, float ), 0.01f, 2.f, "%.2f" );
						}
						// labels swapped vs the vars like glow stars ( donor ui )
						ImGui::SliderFloat( "intensity##clipart", &GET_VARIABLE( g_variables.m_precipitation_clipart_glow_intensity, float ), 0.f, 5.f, "%.1f" );
						ImGui::SliderFloat( "glow intensity##clipart", &GET_VARIABLE( g_variables.m_precipitation_clipart_intensity, float ), 0.1f, 5.f, "%.1f" );
						ImGui::SliderInt( "density##clipart", &GET_VARIABLE( g_variables.m_precipitation_clipart_density, int ), 100, 1000 );
						ImGui::SliderFloat( "direction x##clipart", &GET_VARIABLE( g_variables.m_precipitation_clipart_gravity_x, float ), -1000.f, 1000.f, "%.0f" );
						ImGui::SliderFloat( "direction y##clipart", &GET_VARIABLE( g_variables.m_precipitation_clipart_gravity_y, float ), -1000.f, 1000.f, "%.0f" );
						ImGui::SliderFloat( "direction z##clipart", &GET_VARIABLE( g_variables.m_precipitation_clipart_gravity_z, float ), -1000.f, 1000.f, "%.0f" );
					},
					ImVec2( 220.f, -1.f ) );
			}

		}
		menu_group_end( );

		if ( menu_group_begin( "materials" ) ) {
			ImGui::Checkbox( "world texture", &GET_VARIABLE( g_variables.m_world_texture, bool ) );
			if ( GET_VARIABLE( g_variables.m_world_texture, bool ) ) {
				ImGui::OptionPopup(
					"world texture settings",
					[ & ]( ) {
						constexpr auto preset_label = []( void*, int index, const char** out ) {
							*out = n_misc::world_texture_presets[ index ].m_label;
							return true;
						};

						auto& presets = GET_VARIABLE( g_variables.m_world_texture_preset, std::vector< int > );
						auto& customs = GET_VARIABLE( g_variables.m_world_texture_custom, std::vector< std::string > );
						constexpr std::size_t category_count = n_misc::world_texture_category_count;
						if ( presets.size( ) < category_count )
							presets.resize( category_count, 0 );
						if ( customs.size( ) < category_count )
							customs.resize( category_count );

						int all = presets[ 0 ];
						for ( int category = 1; category < n_misc::world_texture_category_count; category++ )
							all = presets[ category ] == all ? all : -1;

						if ( ImGui::Combo( "all##world texture", &all, preset_label, nullptr, n_misc::world_texture_preset_count ) )
							std::fill( presets.begin( ), presets.begin( ) + n_misc::world_texture_category_count, all );

						ImGui::TextWrapped( "Custom textures need a compiled CS2 VMAT. Legacy VMT/VTF files must be staged and converted first." );
						ImGui::Checkbox( "remove decals", &GET_VARIABLE( g_variables.m_world_texture_remove_decals, bool ) );

						static char custom_buffers[ n_misc::world_texture_category_count ][ 128 ] = { };

						for ( int category = 0; category < n_misc::world_texture_category_count; category++ ) {
							ImGui::PushID( category );
							ImGui::Combo( n_misc::world_texture_categories[ category ], &presets[ category ], preset_label, nullptr,
							              n_misc::world_texture_preset_count );

							if ( presets[ category ] == n_misc::world_texture_preset_custom ) {
								char* buffer = custom_buffers[ category ];
								ImGui::InputTextWithHint( "##custom", "materials/... VMAT resource path", buffer, sizeof( custom_buffers[ category ] ) );
								if ( ImGui::IsItemDeactivatedAfterEdit( ) )
									customs[ category ] = buffer;
								else if ( !ImGui::IsItemActive( ) && customs[ category ] != buffer ) {
									std::strncpy( buffer, customs[ category ].c_str( ), sizeof( custom_buffers[ category ] ) - 1 );
									buffer[ sizeof( custom_buffers[ category ] ) - 1 ] = '\0';
								}
							}
							ImGui::PopID( );
						}
					},
					ImVec2( 260.f, -1.f ) );
			}

			ImGui::Checkbox( "prop texture", &GET_VARIABLE( g_variables.m_prop_texture, bool ) );
			if ( GET_VARIABLE( g_variables.m_prop_texture, bool ) ) {
				ImGui::OptionPopup(
					"prop texture settings",
					[ & ]( ) {
						constexpr auto preset_label = []( void*, int index, const char** out ) {
							*out = n_misc::world_texture_presets[ index ].m_label;
							return true;
						};

						auto& preset = GET_VARIABLE( g_variables.m_prop_texture_preset, int );
						auto& custom = GET_VARIABLE( g_variables.m_prop_texture_custom, std::string );

						ImGui::Combo( "texture##prop texture", &preset, preset_label, nullptr, n_misc::world_texture_preset_count );

						if ( preset == n_misc::world_texture_preset_custom ) {
							static char buffer[ 128 ] = { };
							ImGui::InputTextWithHint( "##prop custom", "materials/... VMAT resource path", buffer, sizeof( buffer ) );
							if ( ImGui::IsItemDeactivatedAfterEdit( ) )
								custom = buffer;
							else if ( !ImGui::IsItemActive( ) && custom != buffer ) {
								std::strncpy( buffer, custom.c_str( ), sizeof( buffer ) - 1 );
								buffer[ sizeof( buffer ) - 1 ] = '\0';
							}
						}
					},
					ImVec2( 220.f, -1.f ) );
			}

			/* every world material's base texture -> one pixel of its own colour ( wins over world texture ) */
			ImGui::Checkbox( "flat textures", &GET_VARIABLE( g_variables.m_flat_textures, bool ) );

			menu_vp_surface( );

			if ( GET_VARIABLE( g_variables.m_web, bool ) ) {
				ImGui::OptionPopup(
					"web settings",
					[]( ) {
						ImGui::TextWrapped( "%s", Web_Status( ) );

						static char url_buffer[ 512 ] = { };
						static std::string url_seen   = { };
						auto& url_var                 = GET_VARIABLE( g_variables.m_web_url, std::string );

						if ( url_var != url_seen ) {
							strncpy_s( url_buffer, url_var.c_str( ), _TRUNCATE );
							url_seen = url_var;
						}

						const bool url_enter = ImGui::InputTextWithHint( "address##web url", "address or search", url_buffer, sizeof( url_buffer ),
						                                                 ImGuiInputTextFlags_EnterReturnsTrue );

						if ( ImGui::Button( "go##web url", ImVec2( -1.f, 15.f ) ) || url_enter ) {
							url_var  = url_buffer;
							url_seen = url_var;
							Web_Navigate( url_var.c_str( ) );
						}

						auto& resolution = GET_VARIABLE( g_variables.m_web_resolution, int );
						int resolution_index = resolution >= 1080 ? 2 : ( resolution >= 720 ? 1 : 0 );

						if ( ImGui::Combo( "resolution##web", &resolution_index, "480p\0" "720p\0" "1080p\0" ) ) {
							constexpr int heights[ 3 ] = { 480, 720, 1080 };
							resolution                 = heights[ resolution_index ];
						}

						auto& aspect = GET_VARIABLE( g_variables.m_web_aspect, int );
						if ( aspect < 0 || aspect >= k_wsAspectCount )
							aspect = 0;

						static const char* aspect_names[ k_wsAspectCount ] = { };
						if ( !aspect_names[ 0 ] ) {
							for ( int i = 0; i < k_wsAspectCount; ++i )
								aspect_names[ i ] = k_wsAspects[ i ].name;
						}

						ImGui::Combo( "shape##web", &aspect, aspect_names, k_wsAspectCount );

						if ( ImGui::Button( "place at crosshair##web", ImVec2( -1.f, 15.f ) ) )
							Web_PlaceAtCrosshair( );

						if ( ImGui::Button( "remove##web", ImVec2( -1.f, 15.f ) ) )
							Web_Unplace( );

						ImGui::SliderFloat( "size##web", &GET_VARIABLE( g_variables.m_web_scale, float ), 0.1f, 8.f, "%.2fx" );
						ImGui::SliderFloat( "corner rounding##web", &GET_VARIABLE( g_variables.m_web_round, float ), 0.f, 128.f, "%.0f" );
						ImGui::SliderFloat( "opacity##web world", &GET_VARIABLE( g_variables.m_web_world_opacity, float ), 0.f, 1.f, "%.2f" );
						ImGui::Combo( "draw##web", &GET_VARIABLE( g_variables.m_web_depth_mode, int ), "decal\0under hud\0on top\0" );
						ImGui::Combo( "back side##web", &GET_VARIABLE( g_variables.m_web_back_mode, int ), "mirror\0hidden\0readable\0" );

						ImGui::SliderFloat( "volume##web", &GET_VARIABLE( g_variables.m_web_volume, float ), 0.f, 1.f, "%.2f" );
						ImGui::Checkbox( "fade with distance##web", &GET_VARIABLE( g_variables.m_web_volume_distance, bool ) );
						if ( GET_VARIABLE( g_variables.m_web_volume_distance, bool ) ) {
							ImGui::SliderFloat( "full volume within##web", &GET_VARIABLE( g_variables.m_web_volume_near, float ), 0.f, 2048.f, "%.0f" );
							ImGui::SliderFloat( "silent past##web", &GET_VARIABLE( g_variables.m_web_volume_far, float ), 16.f, 4096.f, "%.0f" );
						}

						bool_combo( "playback##web", { { "play when placed", &GET_VARIABLE( g_variables.m_web_auto_play, bool ) },
						                               { "from the beginning", &GET_VARIABLE( g_variables.m_web_play_from_start, bool ) },
						                               { "remove when video ends", &GET_VARIABLE( g_variables.m_web_auto_remove, bool ) } } );

						bool_combo( "controls##web", { { "crosshair is the mouse", &GET_VARIABLE( g_variables.m_web_crosshair_pointer, bool ) },
						                               { "hover only on click", &GET_VARIABLE( g_variables.m_web_click_only, bool ) },
						                               { "don't shoot at the screen", &GET_VARIABLE( g_variables.m_web_block_fire, bool ) },
						                               { "wheel / arrows scroll page", &GET_VARIABLE( g_variables.m_web_scroll_input, bool ) } } );

						ImGui::Label( "place key" );
						ImGui::Keybind( "place key##web", &GET_VARIABLE( g_variables.m_web_place_key, key_bind_t ) );
						ImGui::Label( "remove key" );
						ImGui::Keybind( "remove key##web", &GET_VARIABLE( g_variables.m_web_remove_key, key_bind_t ) );
						ImGui::Label( "click key" );
						ImGui::Keybind( "click key##web", &GET_VARIABLE( g_variables.m_web_click_key, key_bind_t ) );
						ImGui::Label( "right click key" );
						ImGui::Keybind( "right click key##web", &GET_VARIABLE( g_variables.m_web_right_click_key, key_bind_t ) );

						bool_combo( "browser window##web", { { "show", &GET_VARIABLE( g_variables.m_web_panel, bool ) },
						                                     { "keep with menu closed", &GET_VARIABLE( g_variables.m_web_panel_always, bool ) } } );
						if ( GET_VARIABLE( g_variables.m_web_panel, bool ) )
							ImGui::SliderFloat( "window opacity##web", &GET_VARIABLE( g_variables.m_web_panel_opacity, float ), 0.05f, 1.f, "%.2f" );

						if ( ImGui::Button( "clear cache##web", ImVec2( -1.f, 15.f ) ) )
							Web_ClearCache( );

						if ( ImGui::Button( "clear memory##web", ImVec2( -1.f, 15.f ) ) )
							Web_ClearMemory( );
					},
					ImVec2( 220.f, -1.f ) );
			}
		}
		menu_group_end( );

		if ( menu_group_begin( "view" ) ) {
			ImGui::Checkbox( "world fov", &GET_VARIABLE( g_variables.m_world_fov_enable, bool ) );
			if ( GET_VARIABLE( g_variables.m_world_fov_enable, bool ) ) {
				ImGui::SliderFloat( "fov##world", &GET_VARIABLE( g_variables.m_world_fov, float ), -30.f, 60.f, "%.1f" );
			}






		}
		menu_group_end( );

		menu_columns_next( );

		if ( menu_group_begin( "effects" ) ) {
			ImGui::Checkbox( "bullet tracers", &GET_VARIABLE( g_variables.m_bullet_tracers, bool ) );
			if ( GET_VARIABLE( g_variables.m_bullet_tracers, bool ) ) {
				ImGui::OptionPopup(
					"bullet tracers settings",
					[ & ]( ) {
						ImGui::Checkbox( "local##bullet tracers", &GET_VARIABLE( g_variables.m_bullet_tracers_local, bool ) );
						ImGui::SameLine( );
						ImGui::ColorEdit4( "##bullet tracers local color", &GET_VARIABLE( g_variables.m_bullet_tracers_local_color, c_color ),
						                   color_picker_alpha_flags );

						ImGui::Checkbox( "teammates##bullet tracers", &GET_VARIABLE( g_variables.m_bullet_tracers_team, bool ) );
						ImGui::SameLine( );
						ImGui::ColorEdit4( "##bullet tracers team color", &GET_VARIABLE( g_variables.m_bullet_tracers_team_color, c_color ),
						                   color_picker_alpha_flags );

						/* particle = velocity vp_tracer.vpcf ( bullets.cpp k_tracer_particle ), no width */
						ImGui::Combo( "style##bullet tracers", &GET_VARIABLE( g_variables.m_bullet_tracers_sprite, int ),
						              "purple laser\0phys beam\0laser beam\0white\0particle\0" );
						ImGui::SliderFloat( "life##bullet tracers", &GET_VARIABLE( g_variables.m_bullet_tracers_life, float ), 0.1f, 10.f, "%.1f s",
						                    ImGuiSliderFlags_AlwaysClamp );
						if ( GET_VARIABLE( g_variables.m_bullet_tracers_sprite, int ) != 4 )
							ImGui::SliderFloat( "width##bullet tracers", &GET_VARIABLE( g_variables.m_bullet_tracers_width, float ), 0.5f, 10.f, "%.1f",
							                    ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

			ImGui::Checkbox( "bullet impacts", &GET_VARIABLE( g_variables.m_bullet_impacts, bool ) );
			if ( GET_VARIABLE( g_variables.m_bullet_impacts, bool ) ) {
				ImGui::OptionPopup(
					"bullet impacts settings",
					[ & ]( ) {
						ImGui::ColorEdit4( "client color##bullet impacts", &GET_VARIABLE( g_variables.m_bullet_impacts_client_color, c_color ),
						                   color_picker_alpha_flags );
						ImGui::ColorEdit4( "server color##bullet impacts", &GET_VARIABLE( g_variables.m_bullet_impacts_server_color, c_color ),
						                   color_picker_alpha_flags );
						ImGui::SliderFloat( "size##bullet impacts", &GET_VARIABLE( g_variables.m_bullet_impacts_size, float ), 0.5f, 10.f, "%.1f u",
						                    ImGuiSliderFlags_AlwaysClamp );
						ImGui::SliderFloat( "duration##bullet impacts", &GET_VARIABLE( g_variables.m_bullet_impacts_duration, float ), 0.1f, 30.f,
						                    "%.1f s", ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

			ImGui::Checkbox( "world hit marker", &GET_VARIABLE( g_variables.m_world_hit_marker, bool ) );
			if ( GET_VARIABLE( g_variables.m_world_hit_marker, bool ) ) {
				ImGui::OptionPopup(
					"world hit marker settings",
					[ & ]( ) {
						ImGui::ColorEdit4( "color##world hit marker", &GET_VARIABLE( g_variables.m_world_hit_marker_color, c_color ),
						                   color_picker_alpha_flags );
						ImGui::SliderFloat( "size##world hit marker", &GET_VARIABLE( g_variables.m_world_hit_marker_size, float ), 2.f, 20.f, "%.0f px",
						                    ImGuiSliderFlags_AlwaysClamp );
						ImGui::SliderFloat( "duration##world hit marker", &GET_VARIABLE( g_variables.m_world_hit_marker_duration, float ), 0.1f, 5.f,
						                    "%.1f s", ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_vp_impacts( );

			ImGui::Checkbox( "movement trail", &GET_VARIABLE( g_variables.m_movement_trail, bool ) );
			if ( GET_VARIABLE( g_variables.m_movement_trail, bool ) ) {
				ImGui::OptionPopup(
					"movement trail settings",
					[ & ]( ) {
						ImGui::ColorEdit4( "color##movement trail", &GET_VARIABLE( g_variables.m_movement_trail_color, c_color ), color_picker_alpha_flags );
						ImGui::ColorEdit4( "crouch color##movement trail", &GET_VARIABLE( g_variables.m_movement_trail_crouch_color, c_color ),
						                   color_picker_alpha_flags );
						ImGui::Checkbox( "rainbow##movement trail", &GET_VARIABLE( g_variables.m_movement_trail_rainbow, bool ) );
						ImGui::Checkbox( "air only##movement trail", &GET_VARIABLE( g_variables.m_movement_trail_air_only, bool ) );
						ImGui::Combo( "sprite##movement trail", &GET_VARIABLE( g_variables.m_movement_trail_sprite, int ),
						              "purple laser\0phys beam\0laser beam\0white\0" );
						ImGui::SliderFloat( "life##movement trail", &GET_VARIABLE( g_variables.m_movement_trail_life, float ), 0.1f, 10.f, "%.1f s",
						                    ImGuiSliderFlags_AlwaysClamp );
						ImGui::SliderFloat( "width##movement trail", &GET_VARIABLE( g_variables.m_movement_trail_width, float ), 0.5f, 20.f, "%.1f",
						                    ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}


			ImGui::Combo( "ragdoll gravity", &GET_VARIABLE( g_variables.m_ragdoll_gravity, int ), "off\0away\0fly up\0" );
			if ( GET_VARIABLE( g_variables.m_ragdoll_gravity, int ) > 0 )
				ImGui::SliderFloat( "strength##ragdoll gravity", &GET_VARIABLE( g_variables.m_ragdoll_gravity_strength, float ), 0.1f, 5.f, "%.1fx",
				                    ImGuiSliderFlags_AlwaysClamp );

			ImGui::Checkbox( "custom smoke color", &GET_VARIABLE( g_variables.m_custom_smoke, bool ) );
			if ( GET_VARIABLE( g_variables.m_custom_smoke, bool ) ) {
				ImGui::SameLine( );
				ImGui::ColorEdit4( "##custom smoke color picker", &GET_VARIABLE( g_variables.m_custom_smoke_color, c_color ),
				                   color_picker_alpha_flags );
			}

		}
		menu_group_end( );

		if ( menu_group_begin( "removals" ) ) {
			safe_checkbox( "disable post processing", &GET_VARIABLE( g_variables.m_disable_post_processing, bool ) );

			ImGui::Checkbox( "remove hud elements", &GET_VARIABLE( g_variables.m_remove_hud_elements, bool ) );
			if ( GET_VARIABLE( g_variables.m_remove_hud_elements, bool ) ) {
static const std::vector< const char* > removals_names = { "health & armor", "ammo", "weapon selection", "money", "timer & team counter", "chat",
							  "alerts", "hint text", "radio", "vote", "spectator panel", "death cam", "win panel", "c4 icon (under radar)",
							  "left health bar" };
			ImGui::MultiCombo( "elements##remove hud", GET_VARIABLE( g_variables.m_removed_hud_elements, std::vector< bool > ), removals_names, static_cast< int >( removals_names.size( ) ) );
			}

			ImGui::Checkbox( "remove ragdolls", &GET_VARIABLE( g_variables.m_remove_ragdolls, bool ) );
			ImGui::Checkbox( "remove smoke", &GET_VARIABLE( g_variables.m_remove_smoke, bool ) );
			ImGui::Checkbox( "remove flash", &GET_VARIABLE( g_variables.m_remove_flash, bool ) );
			if ( GET_VARIABLE( g_variables.m_remove_flash, bool ) ) {
				ImGui::OptionPopup(
					"remove flash settings",
					[]( ) {
						ImGui::SliderFloat( "opacity##remove flash", &GET_VARIABLE( g_variables.m_remove_flash_opacity, float ), 0.f,
					                        100.f, "%.0f%%", ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}
			ImGui::Checkbox( "remove first person legs", &GET_VARIABLE( g_variables.m_remove_first_person_legs, bool ) );
			ImGui::Checkbox( "remove visual recoil", &GET_VARIABLE( g_variables.m_remove_visual_recoil, bool ) );
			ImGui::Checkbox( "remove scope overlay", &GET_VARIABLE( g_variables.m_remove_scope, bool ) );
		menu_group_end( );

		menu_columns_end( );
		break;
	}
	case 2: {
		menu_columns_begin( );

		if ( menu_group_begin( "screen" ) ) {
			ImGui::Checkbox( "aspect ratio", &GET_VARIABLE( g_variables.m_aspect_ratio_enable, bool ) );
			if ( GET_VARIABLE( g_variables.m_aspect_ratio_enable, bool ) ) {
				ImGui::OptionPopup(
					"aspect ratio settings",
					[ & ]( ) {
						auto& live_ratio = GET_VARIABLE( g_variables.m_aspect_ratio, float );

						static float pending_ratio = 0.f;
						static float applied_ratio = 0.f;

						if ( pending_ratio <= 0.f || applied_ratio != live_ratio ) {
							pending_ratio = live_ratio;
							applied_ratio = live_ratio;
						}

						ImGui::SliderFloat( "ratio##aspect ratio", &pending_ratio, 0.5f, 4.f, "%.3f", ImGuiSliderFlags_AlwaysClamp );

						if ( ImGui::Button( "apply##aspect ratio", ImVec2( -1.f, 15.f ) ) ) {
							live_ratio    = pending_ratio;
							applied_ratio = pending_ratio;
						}

						ImGui::Checkbox( "stretch hud##aspect ratio", &GET_VARIABLE( g_variables.m_aspect_ratio_hud, bool ) );

						ImGui::Checkbox( "stretch crosshair##aspect ratio", &GET_VARIABLE( g_variables.m_aspect_ratio_overlay, bool ) );

						ImGui::Checkbox( "stretch cheat overlays##aspect ratio",
						                 &GET_VARIABLE( g_variables.m_aspect_ratio_cheat_overlay, bool ) );
					},
					ImVec2( 220.f, -1.f ) );
			}


							ImGui::EndCombo( );
						}

						// off: square pixels at the res's line count, world keeps the screen shape
						ImGui::Checkbox( "stretch to fill##res spoof", &GET_VARIABLE( g_variables.m_resolution_spoof_stretch, bool ) );

			}

			/* one shader pass over the finished back buffer in end_scene; menu drawn after, never graded */
			ImGui::Checkbox( "color correction", &GET_VARIABLE( g_variables.m_color_correction, bool ) );
			if ( GET_VARIABLE( g_variables.m_color_correction, bool ) ) {
				ImGui::OptionPopup(
					"color correction settings",
					[ & ]( ) {
						ImGui::SliderFloat( "exposure##color correction", &GET_VARIABLE( g_variables.m_color_correction_exposure, float ), -3.f,
						                    3.f, "%+.2f ev" );

						ImGui::Label( "levels" );
						ImGui::SliderFloat( "in black##color correction", &GET_VARIABLE( g_variables.m_color_correction_levels_in_black, float ),
						                    0.f, 0.99f, "%.2f", ImGuiSliderFlags_AlwaysClamp );
						ImGui::SliderFloat( "in white##color correction", &GET_VARIABLE( g_variables.m_color_correction_levels_in_white, float ),
						                    0.01f, 1.f, "%.2f", ImGuiSliderFlags_AlwaysClamp );
						ImGui::SliderFloat( "gamma##color correction", &GET_VARIABLE( g_variables.m_color_correction_levels_gamma, float ), 0.1f,
						                    10.f, "%.2f", ImGuiSliderFlags_AlwaysClamp );
						ImGui::SliderFloat( "out black##color correction",
						                    &GET_VARIABLE( g_variables.m_color_correction_levels_out_black, float ), 0.f, 1.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );
						ImGui::SliderFloat( "out white##color correction",
						                    &GET_VARIABLE( g_variables.m_color_correction_levels_out_white, float ), 0.f, 1.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );

						// the remap divides by ( in white - in black ), so they can never meet
						if ( GET_VARIABLE( g_variables.m_color_correction_levels_in_black, float ) >=
						     GET_VARIABLE( g_variables.m_color_correction_levels_in_white, float ) )
							GET_VARIABLE( g_variables.m_color_correction_levels_in_white, float ) =
								GET_VARIABLE( g_variables.m_color_correction_levels_in_black, float ) + 0.01f;

						draw_color_correction_curves( );

						ImGui::Label( "tone" );
						ImGui::SliderFloat( "highlights##color correction", &GET_VARIABLE( g_variables.m_color_correction_highlights, float ),
						                    -1.f, 1.f, "%+.2f" );
						ImGui::SliderFloat( "shadows##color correction", &GET_VARIABLE( g_variables.m_color_correction_shadows, float ), -1.f,
						                    1.f, "%+.2f" );

						ImGui::Label( "color" );
						ImGui::SliderFloat( "red##color correction", &GET_VARIABLE( g_variables.m_color_correction_red, float ), 0.f, 2.f,
						                    "%.2f" );
						ImGui::SliderFloat( "green##color correction", &GET_VARIABLE( g_variables.m_color_correction_green, float ), 0.f, 2.f,
						                    "%.2f" );
						ImGui::SliderFloat( "blue##color correction", &GET_VARIABLE( g_variables.m_color_correction_blue, float ), 0.f, 2.f,
						                    "%.2f" );
						ImGui::SliderFloat( "hue##color correction", &GET_VARIABLE( g_variables.m_color_correction_hue, float ), -180.f, 180.f,
						                    "%.1f" );
						ImGui::SliderFloat( "saturation##color correction", &GET_VARIABLE( g_variables.m_color_correction_saturation, float ),
						                    0.f, 3.f, "%.2f" );
						ImGui::SliderFloat( "contrast##color correction", &GET_VARIABLE( g_variables.m_color_correction_contrast, float ), 0.5f,
						                    1.5f, "%.3f" );
						ImGui::SliderFloat( "temperature##color correction", &GET_VARIABLE( g_variables.m_color_correction_temperature, float ),
						                    -1.f, 1.f, "%+.2f" );

						if ( ImGui::Button( "reset##color correction", ImVec2( -1.f, 15.f ) ) )
							reset_color_correction( );
					},
					ImVec2( 260.f, -1.f ) );
			}

			ImGui::Checkbox( "sharpen", &GET_VARIABLE( g_variables.m_sharpen, bool ) );
			if ( GET_VARIABLE( g_variables.m_sharpen, bool ) ) {
				ImGui::OptionPopup(
					"sharpen settings",
					[ & ]( ) {
						ImGui::SliderFloat( "strength##sharpen", &GET_VARIABLE( g_variables.m_sharpen_strength, float ), 0.f, 5.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );

						ImGui::SliderFloat( "threshold##sharpen", &GET_VARIABLE( g_variables.m_sharpen_threshold, float ), 0.f, 0.2f, "%.3f",
						                    ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

			ImGui::Checkbox( "film grain", &GET_VARIABLE( g_variables.m_film_grain, bool ) );
			if ( GET_VARIABLE( g_variables.m_film_grain, bool ) ) {
				ImGui::OptionPopup(
					"film grain settings",
					[ & ]( ) {
						ImGui::SliderFloat( "intensity##film grain", &GET_VARIABLE( g_variables.m_film_grain_intensity, float ), 0.f, 0.3f,
						                    "%.3f", ImGuiSliderFlags_AlwaysClamp );

						ImGui::SliderFloat( "size##film grain", &GET_VARIABLE( g_variables.m_film_grain_size, float ), 1.f, 4.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );

						ImGui::SliderFloat( "response position##film grain", &GET_VARIABLE( g_variables.m_film_grain_response_position, float ),
						                    0.f, 1.f, "%.2f", ImGuiSliderFlags_AlwaysClamp );
						ImGui::SliderFloat( "response range##film grain", &GET_VARIABLE( g_variables.m_film_grain_response_range, float ), 0.05f,
						                    1.f, "%.2f", ImGuiSliderFlags_AlwaysClamp );
						ImGui::SliderFloat( "minimum response##film grain", &GET_VARIABLE( g_variables.m_film_grain_response_minimum, float ),
						                    0.f, 1.f, "%.2f", ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

			ImGui::Checkbox( "vignette", &GET_VARIABLE( g_variables.m_vignette, bool ) );
			if ( GET_VARIABLE( g_variables.m_vignette, bool ) ) {
				ImGui::OptionPopup(
					"vignette settings",
					[ & ]( ) {
						ImGui::ColorEdit4( "color##vignette", &GET_VARIABLE( g_variables.m_vignette_color, c_color ), color_picker_alpha_flags );

						ImGui::SliderFloat( "radius##vignette", &GET_VARIABLE( g_variables.m_vignette_radius, float ), 0.f, 1.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );
						ImGui::SliderFloat( "feather##vignette", &GET_VARIABLE( g_variables.m_vignette_feather, float ), 0.f, 1.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );

						ImGui::SliderFloat( "aspect ratio##vignette", &GET_VARIABLE( g_variables.m_vignette_aspect, float ), 0.25f, 4.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );

						ImGui::SliderFloat( "blur##vignette", &GET_VARIABLE( g_variables.m_vignette_blur, float ), 0.f, 32.f, "%.1f",
						                    ImGuiSliderFlags_AlwaysClamp );

						ImGui::Checkbox( "invert##vignette", &GET_VARIABLE( g_variables.m_vignette_invert, bool ) );
					},
					ImVec2( 220.f, -1.f ) );
			}

			ImGui::Checkbox( "invert", &GET_VARIABLE( g_variables.m_invert_filter, bool ) );
			if ( GET_VARIABLE( g_variables.m_invert_filter, bool ) ) {
				ImGui::OptionPopup(
					"invert settings",
					[ & ]( ) {
						ImGui::Combo( "mode##invert", &GET_VARIABLE( g_variables.m_invert_filter_mode, int ), "color\0" "brightness\0" );
						ImGui::SliderFloat( "strength##invert", &GET_VARIABLE( g_variables.m_invert_filter_strength, float ), 0.f, 1.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

			ImGui::Checkbox( "posterize", &GET_VARIABLE( g_variables.m_posterize, bool ) );
			if ( GET_VARIABLE( g_variables.m_posterize, bool ) ) {
				ImGui::OptionPopup(
					"posterize settings",
					[ & ]( ) {
						ImGui::SliderInt( "levels##posterize", &GET_VARIABLE( g_variables.m_posterize_levels, int ), 2, 64, "%d",
						                  ImGuiSliderFlags_AlwaysClamp );
						ImGui::SliderFloat( "dither##posterize", &GET_VARIABLE( g_variables.m_posterize_dither, float ), 0.f, 1.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );
						ImGui::SliderFloat( "strength##posterize", &GET_VARIABLE( g_variables.m_posterize_strength, float ), 0.f, 1.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

			ImGui::Checkbox( "deband", &GET_VARIABLE( g_variables.m_deband, bool ) );
			if ( GET_VARIABLE( g_variables.m_deband, bool ) ) {
				ImGui::OptionPopup(
					"deband settings",
					[ & ]( ) {
						ImGui::SliderInt( "quality##deband", &GET_VARIABLE( g_variables.m_deband_iterations, int ), 1, 4, "%d",
						                  ImGuiSliderFlags_AlwaysClamp );
						ImGui::SliderFloat( "strength##deband", &GET_VARIABLE( g_variables.m_deband_strength, float ), 1.f, 50.f, "%.0f",
						                    ImGuiSliderFlags_AlwaysClamp );
						ImGui::SliderFloat( "radius##deband", &GET_VARIABLE( g_variables.m_deband_radius, float ), 4.f, 48.f, "%.0f px",
						                    ImGuiSliderFlags_AlwaysClamp );
						ImGui::SliderFloat( "dither##deband", &GET_VARIABLE( g_variables.m_deband_grain, float ), 0.f, 64.f, "%.0f",
						                    ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

			ImGui::Checkbox( "channel shift", &GET_VARIABLE( g_variables.m_channel_shift, bool ) );
			if ( GET_VARIABLE( g_variables.m_channel_shift, bool ) ) {
				ImGui::OptionPopup(
					"channel shift settings",
					[ & ]( ) {
						ImGui::SliderFloat( "red x##channel shift", &GET_VARIABLE( g_variables.m_channel_shift_red_x, float ), -32.f, 32.f, "%.1f px" );
						ImGui::SliderFloat( "red y##channel shift", &GET_VARIABLE( g_variables.m_channel_shift_red_y, float ), -32.f, 32.f, "%.1f px" );
						ImGui::SliderFloat( "green x##channel shift", &GET_VARIABLE( g_variables.m_channel_shift_green_x, float ), -32.f, 32.f,
						                    "%.1f px" );
						ImGui::SliderFloat( "green y##channel shift", &GET_VARIABLE( g_variables.m_channel_shift_green_y, float ), -32.f, 32.f,
						                    "%.1f px" );
						ImGui::SliderFloat( "blue x##channel shift", &GET_VARIABLE( g_variables.m_channel_shift_blue_x, float ), -32.f, 32.f,
						                    "%.1f px" );
						ImGui::SliderFloat( "blue y##channel shift", &GET_VARIABLE( g_variables.m_channel_shift_blue_y, float ), -32.f, 32.f,
						                    "%.1f px" );
					},
					ImVec2( 220.f, -1.f ) );
			}

			ImGui::Checkbox( "bloom", &GET_VARIABLE( g_variables.m_bloom, bool ) );

			if ( GET_VARIABLE( g_variables.m_bloom, bool ) ) {
				ImGui::OptionPopup(
					"bloom settings",
					[ & ]( ) {
						ImGui::SliderFloat( "intensity##bloom", &GET_VARIABLE( g_variables.m_bloom_intensity, float ), 0.f, 3.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );

						ImGui::SliderFloat( "threshold##bloom", &GET_VARIABLE( g_variables.m_bloom_curve, float ), 0.f, 10.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );

						ImGui::SliderFloat( "radius##bloom", &GET_VARIABLE( g_variables.m_bloom_radius, float ), 0.f, 1.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );

						ImGui::SliderFloat( "saturation##bloom", &GET_VARIABLE( g_variables.m_bloom_saturation, float ), 0.f, 3.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );

						ImGui::SliderFloat( "aspect ratio##bloom", &GET_VARIABLE( g_variables.m_bloom_aspect, float ), -1.f, 1.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}
		}
		menu_group_end( );

		if ( menu_group_begin( "crosshair" ) ) {
			ImGui::Checkbox( "custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair, bool ) );

			if ( GET_VARIABLE( g_variables.m_custom_crosshair, bool ) ) {
				ImGui::OptionPopup(
					"custom crosshair settings",
					[ & ]( ) {
						static bool s_test_running = false;
						static float s_test_speed  = 0.f;
						static double s_test_t0    = 0.0;
						static bool s_preview_bg   = false;

						const auto sides = []( const char* id, bool* left, bool* right, bool* top, bool* bottom ) {
							ImGui::PushID( id );
							ImGui::Checkbox( "left", left );
							ImGui::Checkbox( "right", right );
							ImGui::Checkbox( "top", top );
							ImGui::Checkbox( "bottom", bottom );
							ImGui::PopID( );
						};

						/* popup = AlwaysAutoResize -> default table sizing is FixedFit, force stretch */
						if ( !ImGui::BeginTable( "##custom crosshair columns", 2, ImGuiTableFlags_SizingStretchSame ) )
							return;
						ImGui::TableNextColumn( );

						ImGui::Checkbox( "antialiased##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_antialias, bool ) );
						ImGui::Checkbox( "dot##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_dot, bool ) );
						ImGui::Checkbox( "outline##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_outline, bool ) );
						ImGui::Checkbox( "only some sides##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_sides_only, bool ) );
						if ( GET_VARIABLE( g_variables.m_custom_crosshair_sides_only, bool ) )
							sides( "custom crosshair sides", &GET_VARIABLE( g_variables.m_custom_crosshair_side_left, bool ),
							       &GET_VARIABLE( g_variables.m_custom_crosshair_side_right, bool ),
							       &GET_VARIABLE( g_variables.m_custom_crosshair_side_top, bool ),
							       &GET_VARIABLE( g_variables.m_custom_crosshair_side_bottom, bool ) );

						if ( n_custom_crosshair::blend_combo( "blend##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_blend, int ) ) )
							ImGui::SetTooltip( "how the arms + dot mix with the frame under them.\n"
							                   "additive adds light; the rest work like photoshop layer modes.\n"
							                   "alpha is the opacity. the outline always draws normal." );

						ImGui::SliderFloat( "thickness##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_thickness, float ), 0.5f, 5.f,
						                    "%.1f" );
						ImGui::SliderFloat( "length##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_length, float ), 0.5f, 20.f,
						                    "%.1f" );
						ImGui::SliderFloat( "gap##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_gap, float ), -10.f, 10.f, "%.1f" );
						ImGui::SliderFloat( "aspect##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_aspect, float ), 0.1f, 10.f,
						                    "%.2f" );
						ImGui::SliderFloat( "gap aspect##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_gap_aspect, float ), 0.1f,
						                    5.f, "%.2f" );
						ImGui::SliderFloat( "rotation##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_rotation, float ), 0.f, 360.f,
						                    "%.0f deg" );
						ImGui::Checkbox( "taper##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_taper, bool ) );
						if ( GET_VARIABLE( g_variables.m_custom_crosshair_taper, bool ) ) {
							ImGui::SliderFloat( "near width##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_taper_near, float ), 0.f,
							                    10.f, "%.2f" );
							ImGui::SliderFloat( "far width##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_taper_far, float ), 0.f,
							                    10.f, "%.2f" );
						}

						ImGui::ColorEdit4( "color##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_color, c_color ),
						                   color_picker_alpha_flags );

						ImGui::Checkbox( "gradient##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_gradient, bool ) );
						if ( GET_VARIABLE( g_variables.m_custom_crosshair_gradient, bool ) ) {
							ImGui::ColorEdit4( "center / outer##custom crosshair gradient",
							                   &GET_VARIABLE( g_variables.m_custom_crosshair_gradient_center, c_color ), color_picker_alpha_flags );
							ImGui::SameLine( );
							ImGui::ColorEdit4( "##custom crosshair gradient outer", &GET_VARIABLE( g_variables.m_custom_crosshair_gradient_outer, c_color ),
							                   color_picker_alpha_flags, 1 );
							ImGui::SliderFloat( "gradient start##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_gradient_start, float ),
							                    0.f, 1.f, "%.2f" );
							ImGui::SliderFloat( "gradient end##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_gradient_end, float ), 0.f,
							                    1.f, "%.2f" );
							float& grad_end = GET_VARIABLE( g_variables.m_custom_crosshair_gradient_end, float );
							grad_end        = ImMax( grad_end, GET_VARIABLE( g_variables.m_custom_crosshair_gradient_start, float ) );
						}

						ImGui::TableNextColumn( );

						if ( GET_VARIABLE( g_variables.m_custom_crosshair_dot, bool ) ) {
							ImGui::Checkbox( "round dot##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_dot_circle, bool ) );
							ImGui::Checkbox( "custom dot color##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_dot_custom_color, bool ) );
							if ( GET_VARIABLE( g_variables.m_custom_crosshair_dot_custom_color, bool ) ) {
								ImGui::SameLine( );
								ImGui::ColorEdit4( "##custom crosshair dot color", &GET_VARIABLE( g_variables.m_custom_crosshair_dot_color, c_color ),
								                   color_picker_alpha_flags );
							}
						}

						if ( GET_VARIABLE( g_variables.m_custom_crosshair_outline, bool ) ) {
							ImGui::Checkbox( "outline on lines##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_outline_on_lines, bool ) );
							ImGui::Checkbox( "outline on dot##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_outline_on_dot, bool ) );
							float& outline_thickness = GET_VARIABLE( g_variables.m_custom_crosshair_outline_thickness, float );
							ImGui::SliderFloat( "outline thickness##custom crosshair", &outline_thickness, 0.1f, 5.f, "%.1f" );
							outline_thickness = roundf( outline_thickness * 10.f ) / 10.f;
							ImGui::ColorEdit4( "outline color##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_outline_color, c_color ),
							                   color_picker_alpha_flags );
							ImGui::Checkbox( "soft outline (drop shadow)##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_outline_blur, bool ) );
							if ( GET_VARIABLE( g_variables.m_custom_crosshair_outline_blur, bool ) )
								ImGui::SliderFloat( "softness##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_outline_blur_radius, float ),
								                    0.5f, 10.f, "%.1f" );
							ImGui::Checkbox( "outline only some sides##custom crosshair",
							                 &GET_VARIABLE( g_variables.m_custom_crosshair_outline_sides_only, bool ) );
							if ( GET_VARIABLE( g_variables.m_custom_crosshair_outline_sides_only, bool ) )
								sides( "custom crosshair outline sides", &GET_VARIABLE( g_variables.m_custom_crosshair_outline_side_left, bool ),
								       &GET_VARIABLE( g_variables.m_custom_crosshair_outline_side_right, bool ),
								       &GET_VARIABLE( g_variables.m_custom_crosshair_outline_side_top, bool ),
								       &GET_VARIABLE( g_variables.m_custom_crosshair_outline_side_bottom, bool ) );
						}

						ImGui::Checkbox( "dynamic spread##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_dynamic, bool ) );
						if ( GET_VARIABLE( g_variables.m_custom_crosshair_dynamic, bool ) ) {
							float& dyn_min = GET_VARIABLE( g_variables.m_custom_crosshair_dynamic_min, float );
							float& dyn_ref = GET_VARIABLE( g_variables.m_custom_crosshair_dynamic_ref, float );
ImGui::SliderFloat( "dynamic min##dynamic speed response", &dyn_min, 0.f, 900.f, "%.0f u/s" );
		ImGui::SliderFloat( "dynamic ref##dynamic speed response", &dyn_ref, 1.f, 1000.f, "%.0f u/s" );
							dyn_ref = ImClamp( dyn_ref, 1.f, 1000.f );
							if ( dyn_min >= dyn_ref )
								dyn_min = ImMax( 0.f, dyn_ref - 1.f );
							ImGui::SliderFloat( "max spread##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_dynamic_max, float ), 0.f,
							                    20.f, "%.1f" );

							if ( ImGui::Button( s_test_running ? "stop test##custom crosshair" : "test##custom crosshair", ImVec2( -1.f, 15.f ) ) ) {
								s_test_running = !s_test_running;
								s_test_t0      = ImGui::GetTime( );
							}
						} else
							s_test_running = false;

						/* 0 -> "full at" over 3 s, then restart */
						s_test_speed = 0.f;
						if ( s_test_running ) {
							const float dyn_ref = GET_VARIABLE( g_variables.m_custom_crosshair_dynamic_ref, float );
							s_test_speed        = static_cast< float >( ImGui::GetTime( ) - s_test_t0 ) / 3.f * dyn_ref;
							if ( s_test_speed >= dyn_ref ) {
								s_test_speed = 0.f;
								s_test_t0    = ImGui::GetTime( );
							}
						}

						ImGui::Checkbox( "moving preview background##custom crosshair", &s_preview_bg );

						const float side = ImGui::GetContentRegionAvail( ).x;
						if ( side > 4.f ) {
							ImDrawList* const list = ImGui::GetWindowDrawList( );
							const ImVec2 p0        = ImGui::GetCursorScreenPos( );
							const ImVec2 p1( p0.x + side, p0.y + side );
							list->AddRectFilled( p0, p1, IM_COL32( 20, 20, 20, 220 ), 4.f );

							if ( s_preview_bg )
								n_custom_crosshair::draw_preview_scene( list, p0, side );

							n_custom_crosshair::draw_preview( list, p0, p1, s_test_running ? s_test_speed : -1.f );

							if ( s_test_running ) {
								char speed_text[ 32 ];
								snprintf( speed_text, sizeof( speed_text ), "%.0f u/s", s_test_speed );
								const ImVec2 ts = ImGui::CalcTextSize( speed_text );
								list->AddText( ImVec2( p0.x + ( side - ts.x ) * 0.5f, p1.y - ts.y - 4.f ), IM_COL32( 200, 200, 200, 210 ), speed_text );
							}

							ImGui::Dummy( ImVec2( side, side ) );
						}

						ImGui::EndTable( );
					},
					ImVec2( 440.f, -1.f ) );
			}

			ImGui::Checkbox( "csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair, bool ) );

			if ( GET_VARIABLE( g_variables.m_csgo_crosshair, bool ) ) {
				ImGui::OptionPopup(
					"csgo crosshair settings",
					[ & ]( ) {
						ImGui::Combo( "style##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_style, int ), "default\0default static\0" );
						ImGui::ColorEdit4( "color##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_color, c_color ), color_picker_alpha_flags );
						ImGui::SliderFloat( "gap offset##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_gap, float ), -20.f, 20.f, "%.1f" );
						ImGui::SliderFloat( "gap aspect##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_gap_aspect, float ), 0.25f, 4.f,
						                    "%.2f" );
						ImGui::SliderFloat( "arm aspect##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_aspect, float ), 0.25f, 4.f,
						                    "%.2f" );
						ImGui::SliderFloat( "scale##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_scale, float ), 0.5f, 8.f, "%.2f" );
						ImGui::Checkbox( "crisp##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_crisp, bool ) );
						ImGui::Checkbox( "additive##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_additive, bool ) );
						ImGui::SliderFloat( "black##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_black, float ), 0.f, 1.f, "%.2f" );
						ImGui::SliderFloat( "velocity sens##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_vel_sens, float ), 0.f, 2.f,
						                    "%.2f" );
						ImGui::SliderFloat( "velocity smooth##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_smooth, float ), 0.f, 0.5f,
						                    "%.2f s" );
						if ( GET_VARIABLE( g_variables.m_csgo_crosshair_style, int ) == 0 )
							ImGui::Checkbox( "spread lines##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_arcs, bool ) );
						ImGui::Checkbox( "arms##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_pips, bool ) );
						ImGui::Checkbox( "enemy red##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_enemy_red, bool ) );
					},
					ImVec2( 220.f, -1.f ) );
			}

			safe_checkbox( "force crosshair", &GET_VARIABLE( g_variables.m_force_crosshair, bool ) );

			ImGui::Checkbox( "default crosshair color", &GET_VARIABLE( g_variables.m_panorama_crosshair_color, bool ) );

			if ( GET_VARIABLE( g_variables.m_panorama_crosshair_color, bool ) ) {
				ImGui::SameLine( );
				ImGui::ColorEdit4( "##default crosshair color picker",
				                   &GET_VARIABLE( g_variables.m_panorama_crosshair_color_value, c_color ), color_picker_alpha_flags );
			}

			ImGui::Checkbox( "inaccuracy overlay", &GET_VARIABLE( g_variables.m_inaccuracy_overlay, bool ) );
			if ( GET_VARIABLE( g_variables.m_inaccuracy_overlay, bool ) ) {
				ImGui::SameLine( );
				ImGui::ColorEdit4( "##inaccuracy overlay color", &GET_VARIABLE( g_variables.m_inaccuracy_overlay_color, c_color ), color_picker_alpha_flags );
			}

			menu_vp_hud_scope( );
		}
		menu_group_end( );

		menu_columns_next( );

		if ( menu_group_begin( "hud" ) ) {
			ImGui::Checkbox( "hud color", &GET_VARIABLE( g_variables.m_panorama_hud_color, bool ) );

			if ( GET_VARIABLE( g_variables.m_panorama_hud_color, bool ) ) {
				ImGui::OptionPopup(
					"hud color settings",
					[ & ]( ) {
						ImGui::ColorEdit4( "color##hud color picker", &GET_VARIABLE( g_variables.m_panorama_hud_color_value, c_color ),
						                   color_picker_alpha_flags );

						ImGui::Checkbox( "additive##hud color", &GET_VARIABLE( g_variables.m_panorama_hud_color_additive, bool ) );

						ImGui::Checkbox( "rainbow##hud color", &GET_VARIABLE( g_variables.m_panorama_hud_color_rainbow, bool ) );
						if ( GET_VARIABLE( g_variables.m_panorama_hud_color_rainbow, bool ) )
							ImGui::SliderFloat( "rainbow speed##hud color", &GET_VARIABLE( g_variables.m_panorama_hud_color_rainbow_speed, float ),
							                    0.1f, 3.f, "%.2f" );
					},
					ImVec2( 220.f, -1.f ) );
			}



			menu_vp_hud_misc( );

		menu_group_end( );

		if ( menu_group_begin( "hud style" ) ) {
			/* scaleform-hud-cs2 1:1: colour + plate alpha follow cl_hud_color / cl_hud_radar_background_alpha, no own settings */
			ImGui::Checkbox( "scaleform hud", &GET_VARIABLE( g_variables.m_scaleform, bool ) );

			ImGui::Checkbox( "chud hud", &GET_VARIABLE( g_variables.m_chud_hud, bool ) );

			if ( GET_VARIABLE( g_variables.m_chud_hud, bool ) ) {
				ImGui::OptionPopup(
					"chud hud settings",
					[ & ]( ) {
						ImGui::ColorEdit4( "primary color##chud hud color", &GET_VARIABLE( g_variables.m_chud_hud_color, c_color ),
						                   color_picker_alpha_flags );

						ImGui::ColorEdit4( "secondary color##chud hud secondary color", &GET_VARIABLE( g_variables.m_chud_hud_secondary, c_color ),
						                   color_picker_alpha_flags );

						ImGui::SliderFloat( "hud scale", &GET_VARIABLE( g_variables.m_chud_hud_scale, float ), 50.f, 150.f, "%.0f%%" );

						ImGui::SliderFloat( "hud padding", &GET_VARIABLE( g_variables.m_chud_hud_padding, float ), 0.f, 120.f, "%.0f" );

						ImGui::Checkbox( "background blur", &GET_VARIABLE( g_variables.m_chud_hud_blur, bool ) );
						if ( ImGui::IsItemHovered( ) )
							ImGui::SetTooltip( "lower background alpha to see it" );

						ImGui::Checkbox( "watermark background", &GET_VARIABLE( g_variables.m_chud_hud_watermark_bg, bool ) );

						ImGui::Checkbox( "spectator list", &GET_VARIABLE( g_variables.m_chud_hud_spectators, bool ) );

						if ( GET_VARIABLE( g_variables.m_chud_hud_spectators, bool ) ) {

							ImGui::SliderInt( "spectator max width##chud",
							                  &GET_VARIABLE( g_variables.m_chud_hud_spectator_max_width, int ), 60, 600, "%d px" );
						}

						ImGui::ColorEdit4( "background color##chud hud bg color", &GET_VARIABLE( g_variables.m_chud_hud_bg, c_color ),
						                   color_picker_alpha_flags );

						ImGui::Checkbox( "dropshadow", &GET_VARIABLE( g_variables.m_chud_hud_shadow, bool ) );

						if ( GET_VARIABLE( g_variables.m_chud_hud_shadow, bool ) ) {
							ImGui::SliderFloat( "shadow blur", &GET_VARIABLE( g_variables.m_chud_hud_shadow_blur, float ), 0.f, 32.f,
							                    "%.0f" );
							ImGui::SliderFloat( "shadow offset x", &GET_VARIABLE( g_variables.m_chud_hud_shadow_x, float ), -20.f, 20.f,
							                    "%.0f" );
							ImGui::SliderFloat( "shadow offset y", &GET_VARIABLE( g_variables.m_chud_hud_shadow_y, float ), -20.f, 20.f,
							                    "%.0f" );

							ImGui::SliderFloat( "shadow spread (bars)", &GET_VARIABLE( g_variables.m_chud_hud_shadow_spread, float ), 0.f,
							                    20.f, "%.0f" );

							ImGui::ColorEdit4( "shadow color##chud hud shadow color", &GET_VARIABLE( g_variables.m_chud_hud_shadow_color, c_color ),
							                   color_picker_alpha_flags );
						}
					},
					ImVec2( 220.f, -1.f ) );
			}

			ImGui::Checkbox( "minecraft hud", &GET_VARIABLE( g_variables.m_mc_hud, bool ) );

			if ( GET_VARIABLE( g_variables.m_mc_hud, bool ) ) {
				ImGui::OptionPopup(
					"minecraft hud settings",
					[ & ]( ) {
						ImGui::Checkbox( "minecraft crosshair", &GET_VARIABLE( g_variables.m_mc_hud_crosshair, bool ) );

						int& gui_scale = GET_VARIABLE( g_variables.m_mc_hud_gui_scale, int );
						ImGui::SliderInt( "gui scale##mc hud", &gui_scale, 0, 6, gui_scale == 0 ? "auto" : "%d" );
					},
					ImVec2( 220.f, -1.f ) );
			}

			if ( ImGui::Button( "force hud update", ImVec2( -1.f, 15.f ) ) ) {
				g_scaleform.m_should_force_reload = true;
				g_scaleform.m_should_force_update = true;
				g_chud.m_should_force_update      = true;
			}

#ifdef _DEBUG

			static int ctx_panel = 0;
			static char buffer[ 1024 * 16 ];
			ImGui::InputText( "panorama script text", buffer, IM_ARRAYSIZE( buffer ) );

			ImGui::Combo( "context panel##panel", &ctx_panel, "CSGOHud\0CSGOMainMenu\0" );

			if ( ImGui::Button( "run panorama script", ImVec2( -1.f, 15.f ) ) )
				g_scaleform.m_uiengine->run_script( ctx_panel == 0 ? g_scaleform.m_hud_panel : g_scaleform.m_menu_panel, buffer,
				                                    ctx_panel == 0 ? "panorama/layout/hud/hud.xml" : "panorama/layout/mainmenu.xml", 8, 10,
				                                    false );

#endif
		}
		menu_group_end( );

		menu_columns_end( );
		break;
	}

	case 3: {
		/* Screen images: a persistent list with one selected image's transform controls. */
		menu_columns_begin( );

		static int selected = 0;
		auto& text   = GET_VARIABLE( g_variables.m_screen_images_list, std::string );
		auto& images = n_misc::screen_images( text );
		const bool on = GET_VARIABLE( g_variables.m_screen_images, bool );

		if ( menu_group_begin( "images" ) ) {
			ImGui::Checkbox( "images", &GET_VARIABLE( g_variables.m_screen_images, bool ) );

			if ( on ) {
				/* Keep list items stable while the native file picker is open. */
				ImGui::BeginDisabled( g_image_pick_alive );
				for ( int i = 0; i < static_cast< int >( images.size( ) ); ++i ) {
					const std::string& path = images[ i ].path;
					const std::size_t slash = path.find_last_of( "\\/" );
					const std::string name  = path.empty( ) ? "empty" : path.substr( slash == std::string::npos ? 0 : slash + 1 );
					if ( ImGui::Selectable( ( std::to_string( i + 1 ) + ". " + name + "##screen image " + std::to_string( i ) ).c_str( ), selected == i ) )
						selected = i;
				}

				if ( ImGui::Button( "add image##screen images", ImVec2( -1.f, 15.f ) ) ) {
					images.emplace_back( );
					selected = static_cast< int >( images.size( ) ) - 1;
				}
				if ( !images.empty( ) && ImGui::Button( "remove image##screen images", ImVec2( -1.f, 15.f ) ) )
					images.erase( images.begin( ) + ImClamp( selected, 0, static_cast< int >( images.size( ) ) - 1 ) );
				ImGui::EndDisabled( );
			}
		}
		menu_group_end( );

		menu_columns_next( );
		selected = ImClamp( selected, 0, ImMax( static_cast< int >( images.size( ) ) - 1, 0 ) );

		if ( on && !images.empty( ) ) {
			if ( menu_group_begin( "image settings" ) ) {
				auto& image = images[ selected ];
				static std::string path_box, path_box_seen;
				static int path_box_for = -1;
				if ( path_box_for != selected || image.path != path_box_seen )
					path_box = image.path;

				ImGui::Checkbox( "show image##screen image", &image.show );
				image_path_input( "file path##screen image", "C:\\image.png or imgur link", path_box, false );
				image.path    = path_box;
				path_box_seen = path_box;
				path_box_for  = selected;

				int width = 0, height = 0, frames = 0;
				if ( n_misc::screen_image_info( image.path, width, height, frames ) )
					ImGui::Label( "%dx%d, %d frame%s", width, height, frames, frames == 1 ? "" : "s" );
				else if ( !image.path.empty( ) )
					ImGui::Label( "not loaded" );

				if ( !image.path.empty( ) ) {
					if ( ImGui::Button( "reload##screen image", ImVec2( -1.f, 15.f ) ) )
						n_misc::screen_image_reload( image.path );
					if ( ImGui::Button( "clear##screen image", ImVec2( -1.f, 15.f ) ) )
						image.path.clear( );
				}

				ImGui::SliderFloat( "scale##screen image", &image.scale, 0.05f, 5.f, "%.2fx", ImGuiSliderFlags_AlwaysClamp );
				ImGui::SliderFloat( "rotation##screen image", &image.rotation, -180.f, 180.f, "%.0f deg", ImGuiSliderFlags_AlwaysClamp );
				ImGui::SliderFloat( "opacity##screen image", &image.alpha, 0.f, 100.f, "%.0f%%", ImGuiSliderFlags_AlwaysClamp );
				ImGui::Checkbox( "pixel art##screen image", &image.pixel_art );
				ImGui::Combo( "position##screen image", &image.anchor, "free\0next to watermark\0" );

				if ( image.anchor == 1 ) {
					ImGui::SliderFloat( "offset x##screen image", &image.offset_x, -500.f, 500.f, "%.0f px", ImGuiSliderFlags_AlwaysClamp );
					ImGui::SliderFloat( "offset y##screen image", &image.offset_y, -500.f, 500.f, "%.0f px", ImGuiSliderFlags_AlwaysClamp );
				} else {
					ImGui::SliderFloat( "x##screen image", &image.x, -4000.f, 4000.f, "%.0f px", ImGuiSliderFlags_AlwaysClamp );
					ImGui::SliderFloat( "y##screen image", &image.y, -4000.f, 4000.f, "%.0f px", ImGuiSliderFlags_AlwaysClamp );
				}
			}
			menu_group_end( );
		}

		n_misc::screen_images_commit( text );
		menu_columns_end( );
		break;
	}

	}
}
