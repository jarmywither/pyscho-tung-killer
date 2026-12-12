#include "menu_internal.h"
#include "menu_esp_state.h"
#include "particle_shapes.h"
#include "websurf_math.h"

void menu_vp_weather_precip( );
void menu_vp_removals( );
<<<<<<< HEAD
=======
void menu_vp_removals_viewmodel( );
void menu_vp_removals_viewmodel_popup( );
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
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
	if ( !menu_widgets::multiselect( label, flags, names, static_cast< int >( names.size( ) ) ) )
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

			menu_widgets::checkbox( "lighting modulation", &GET_VARIABLE( g_variables.m_lighting_modulation, bool ) );
			if ( GET_VARIABLE( g_variables.m_lighting_modulation, bool ) ) {
				ImGui::OptionPopup(
					"lighting modulation settings",
					[ & ]( ) {
						menu_widgets::color( "color##lighting modulation", &GET_VARIABLE( g_variables.m_lighting_modulation_color, c_color ),
						                   color_picker_no_alpha_flags );
						menu_widgets::slider_float( "intensity##lighting modulation", &GET_VARIABLE( g_variables.m_lighting_modulation_scale, float ), 0.f, 2.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );
						menu_widgets::checkbox( "light glows##lighting modulation", &GET_VARIABLE( g_variables.m_lighting_modulation_glows, bool ) );
						if ( GET_VARIABLE( g_variables.m_lighting_modulation_glows, bool ) )
							menu_widgets::slider_float( "glow brightness##lighting modulation",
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

			menu_widgets::checkbox( "fullbright", &GET_VARIABLE( g_variables.m_fullbright, bool ) );

			menu_widgets::checkbox( "skybox changer", &GET_VARIABLE( g_variables.m_skybox_enabled, bool ) );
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

			menu_widgets::checkbox( "sun angle", &GET_VARIABLE( g_variables.m_sun_angle, bool ) );
			if ( GET_VARIABLE( g_variables.m_sun_angle, bool ) ) {
				ImGui::OptionPopup(
					"sun angle settings",
					[ & ]( ) {
						menu_widgets::slider_float( "pitch##sun angle", &GET_VARIABLE( g_variables.m_sun_angle_pitch, float ), -180.f, 180.f, "%.1f" );
						menu_widgets::slider_float( "yaw##sun angle", &GET_VARIABLE( g_variables.m_sun_angle_yaw, float ), -180.f, 180.f, "%.1f" );
						menu_widgets::slider_float( "roll##sun angle", &GET_VARIABLE( g_variables.m_sun_angle_roll, float ), -180.f, 180.f, "%.1f" );

						menu_widgets::slider_float( "rotation speed##sun angle", &GET_VARIABLE( g_variables.m_sun_angle_speed, float ), 0.f, 90.f,
						                    "%.1f deg/s" );

						menu_widgets::slider_float( "shadow distance##sun angle", &GET_VARIABLE( g_variables.m_sun_angle_shadow_distance, float ), 0.f,
						                    3000.f, "%.0f u" );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "fog", &GET_VARIABLE( g_variables.m_fog, bool ) );
			if ( GET_VARIABLE( g_variables.m_fog, bool ) ) {
				ImGui::OptionPopup(
					"fog settings",
					[ & ]( ) {
						menu_widgets::color( "color##fog color picker", &GET_VARIABLE( g_variables.m_fog_color, c_color ), color_picker_alpha_flags );

						menu_widgets::slider_float( "start##fog", &GET_VARIABLE( g_variables.m_fog_start, float ), -5000.f, 5000.f, "%.0f u" );
						menu_widgets::slider_float( "end##fog", &GET_VARIABLE( g_variables.m_fog_end, float ), -5000.f, 5000.f, "%.0f u" );
						menu_widgets::slider_float( "density##fog", &GET_VARIABLE( g_variables.m_fog_density, float ), 0.f, 100.f, "%.0f%%",
						                    ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_vp_world_fog( );

			menu_widgets::checkbox( "depth of field", &GET_VARIABLE( g_variables.m_engine_dof, bool ) );
			if ( GET_VARIABLE( g_variables.m_engine_dof, bool ) ) {
				ImGui::OptionPopup(
					"depth of field settings",
					[ & ]( ) {
						menu_widgets::slider_float( "near blurry##dof", &GET_VARIABLE( g_variables.m_engine_dof_near_blurry, float ), -500.f, 1000.f, "%.0f u" );
						menu_widgets::slider_float( "near crisp##dof", &GET_VARIABLE( g_variables.m_engine_dof_near_crisp, float ), -500.f, 1000.f, "%.0f u" );
						menu_widgets::slider_float( "far crisp##dof", &GET_VARIABLE( g_variables.m_engine_dof_far_crisp, float ), 0.f, 5000.f, "%.0f u" );
						menu_widgets::slider_float( "far blurry##dof", &GET_VARIABLE( g_variables.m_engine_dof_far_blurry, float ), 0.f, 10000.f, "%.0f u" );
						menu_widgets::slider_float( "tilt to ground##dof", &GET_VARIABLE( g_variables.m_engine_dof_tilt, float ), 0.f, 1.f, "%.2f" );
						menu_widgets::slider_float( "radius scale##dof", &GET_VARIABLE( g_variables.m_engine_dof_radius_scale, float ), 0.f, 2.f, "%.2f" );
						menu_widgets::slider_float( "max blur##dof", &GET_VARIABLE( g_variables.m_engine_dof_max_blur, float ), 0.f, 20.f, "%.1f" );
					},
					ImVec2( 220.f, -1.f ) );
			}
		}
		menu_group_end( );

		if ( menu_group_begin( "weather" ) ) {
			menu_widgets::checkbox( "precipitation", &GET_VARIABLE( g_variables.m_precipitation, bool ) );
			if ( GET_VARIABLE( g_variables.m_precipitation, bool ) ) {
				ImGui::OptionPopup(
					"precipitation settings##precipitation settings",
					[ & ]( ) {
						menu_widgets::combo( "type##precipitation", &GET_VARIABLE( g_variables.m_precipitation_type, int ),
						              "rain\0ash\0rain storm\0snow\0clipart\0embers\0stars\0glow stars\0glow snow\0meteor ash\0color snow\0wind rain\0color stars\0" );
						const int precip_type = GET_VARIABLE( g_variables.m_precipitation_type, int );
						menu_vp_weather_precip( );
						if ( ( precip_type > k_precip_clipart && precip_type < k_precip_clipart + 3 ) || precip_type == k_precip_clipart - 1 )
							menu_widgets::slider_float( "density##precipitation", &GET_VARIABLE( g_variables.m_precipitation_density, float ), 0.f, 200.f, "%.0f" );
						if ( precip_type != k_precip_clipart )
							return;
						menu_widgets::combo( "shape##clipart", &GET_VARIABLE( g_variables.m_precipitation_clipart_shape, int ), n_particle_shape::k_names );
						// glow stars knobs; old configs' multicolor ( 2 modes back then ) = rainbow
						int& color_mode = GET_VARIABLE( g_variables.m_precipitation_clipart_color_mode, int );
						color_mode      = std::clamp( color_mode, 0, 1 );
						menu_widgets::combo( "color mode##clipart", &color_mode, "single\0rainbow\0" );
						if ( !color_mode )
							menu_widgets::color( "color##clipart", &GET_VARIABLE( g_variables.m_precipitation_clipart_color, c_color ), color_picker_no_alpha_flags );
						else {
							menu_widgets::slider_float( "saturation##clipart", &GET_VARIABLE( g_variables.m_precipitation_clipart_saturation, float ), 0.f, 1.f, "%.2f" );
							menu_widgets::slider_float( "rainbow speed##clipart", &GET_VARIABLE( g_variables.m_precipitation_clipart_rainbow_speed, float ), 0.01f, 2.f, "%.2f" );
						}
						// labels swapped vs the vars like glow stars ( donor ui )
						menu_widgets::slider_float( "intensity##clipart", &GET_VARIABLE( g_variables.m_precipitation_clipart_glow_intensity, float ), 0.f, 5.f, "%.1f" );
						menu_widgets::slider_float( "glow intensity##clipart", &GET_VARIABLE( g_variables.m_precipitation_clipart_intensity, float ), 0.1f, 5.f, "%.1f" );
						menu_widgets::slider_int( "density##clipart", &GET_VARIABLE( g_variables.m_precipitation_clipart_density, int ), 100, 1000 );
						menu_widgets::slider_float( "direction x##clipart", &GET_VARIABLE( g_variables.m_precipitation_clipart_gravity_x, float ), -1000.f, 1000.f, "%.0f" );
						menu_widgets::slider_float( "direction y##clipart", &GET_VARIABLE( g_variables.m_precipitation_clipart_gravity_y, float ), -1000.f, 1000.f, "%.0f" );
						menu_widgets::slider_float( "direction z##clipart", &GET_VARIABLE( g_variables.m_precipitation_clipart_gravity_z, float ), -1000.f, 1000.f, "%.0f" );
					},
					ImVec2( 220.f, -1.f ) );
			}

		}
		menu_group_end( );

		if ( menu_group_begin( "materials" ) ) {
			menu_widgets::checkbox( "world texture", &GET_VARIABLE( g_variables.m_world_texture, bool ) );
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

						if ( menu_widgets::combo( "all##world texture", &all, preset_label, nullptr, n_misc::world_texture_preset_count ) )
							std::fill( presets.begin( ), presets.begin( ) + n_misc::world_texture_category_count, all );

						ImGui::TextWrapped( "Custom textures need a compiled CS2 VMAT. Legacy VMT/VTF files must be staged and converted first." );
						menu_widgets::checkbox( "remove decals", &GET_VARIABLE( g_variables.m_world_texture_remove_decals, bool ) );

						static char custom_buffers[ n_misc::world_texture_category_count ][ 128 ] = { };

						for ( int category = 0; category < n_misc::world_texture_category_count; category++ ) {
							ImGui::PushID( category );
							menu_widgets::combo( n_misc::world_texture_categories[ category ], &presets[ category ], preset_label, nullptr,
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

			menu_widgets::checkbox( "prop texture", &GET_VARIABLE( g_variables.m_prop_texture, bool ) );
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

						menu_widgets::combo( "texture##prop texture", &preset, preset_label, nullptr, n_misc::world_texture_preset_count );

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
			menu_widgets::checkbox( "flat textures", &GET_VARIABLE( g_variables.m_flat_textures, bool ) );

			menu_vp_surface( );

<<<<<<< HEAD
=======
			menu_widgets::checkbox( "web on surface", &GET_VARIABLE( g_variables.m_web, bool ) );
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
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

						if ( menu_widgets::combo( "resolution##web", &resolution_index, "480p\0" "720p\0" "1080p\0" ) ) {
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

						menu_widgets::combo( "shape##web", &aspect, aspect_names, k_wsAspectCount );

						if ( ImGui::Button( "place at crosshair##web", ImVec2( -1.f, 15.f ) ) )
							Web_PlaceAtCrosshair( );

						if ( ImGui::Button( "remove##web", ImVec2( -1.f, 15.f ) ) )
							Web_Unplace( );

						menu_widgets::slider_float( "size##web", &GET_VARIABLE( g_variables.m_web_scale, float ), 0.1f, 8.f, "%.2fx" );
						menu_widgets::slider_float( "corner rounding##web", &GET_VARIABLE( g_variables.m_web_round, float ), 0.f, 128.f, "%.0f" );
						menu_widgets::slider_float( "opacity##web world", &GET_VARIABLE( g_variables.m_web_world_opacity, float ), 0.f, 1.f, "%.2f" );
						menu_widgets::combo( "draw##web", &GET_VARIABLE( g_variables.m_web_depth_mode, int ), "decal\0under hud\0on top\0" );
						menu_widgets::combo( "back side##web", &GET_VARIABLE( g_variables.m_web_back_mode, int ), "mirror\0hidden\0readable\0" );

						menu_widgets::slider_float( "volume##web", &GET_VARIABLE( g_variables.m_web_volume, float ), 0.f, 1.f, "%.2f" );
						menu_widgets::checkbox( "fade with distance##web", &GET_VARIABLE( g_variables.m_web_volume_distance, bool ) );
						if ( GET_VARIABLE( g_variables.m_web_volume_distance, bool ) ) {
							menu_widgets::slider_float( "full volume within##web", &GET_VARIABLE( g_variables.m_web_volume_near, float ), 0.f, 2048.f, "%.0f" );
							menu_widgets::slider_float( "silent past##web", &GET_VARIABLE( g_variables.m_web_volume_far, float ), 16.f, 4096.f, "%.0f" );
						}

						bool_combo( "playback##web", { { "play when placed", &GET_VARIABLE( g_variables.m_web_auto_play, bool ) },
						                               { "from the beginning", &GET_VARIABLE( g_variables.m_web_play_from_start, bool ) },
						                               { "remove when video ends", &GET_VARIABLE( g_variables.m_web_auto_remove, bool ) } } );

						bool_combo( "controls##web", { { "crosshair is the mouse", &GET_VARIABLE( g_variables.m_web_crosshair_pointer, bool ) },
						                               { "hover only on click", &GET_VARIABLE( g_variables.m_web_click_only, bool ) },
						                               { "don't shoot at the screen", &GET_VARIABLE( g_variables.m_web_block_fire, bool ) },
						                               { "wheel / arrows scroll page", &GET_VARIABLE( g_variables.m_web_scroll_input, bool ) } } );

						ImGui::Label( "place key" );
						menu_widgets::keybind( "place key##web", &GET_VARIABLE( g_variables.m_web_place_key, key_bind_t ), false );
						ImGui::Label( "remove key" );
						menu_widgets::keybind( "remove key##web", &GET_VARIABLE( g_variables.m_web_remove_key, key_bind_t ), false );
						ImGui::Label( "click key" );
						menu_widgets::keybind( "click key##web", &GET_VARIABLE( g_variables.m_web_click_key, key_bind_t ), false );
						ImGui::Label( "right click key" );
						menu_widgets::keybind( "right click key##web", &GET_VARIABLE( g_variables.m_web_right_click_key, key_bind_t ), false );

						bool_combo( "browser window##web", { { "show", &GET_VARIABLE( g_variables.m_web_panel, bool ) },
						                                     { "keep with menu closed", &GET_VARIABLE( g_variables.m_web_panel_always, bool ) } } );
						if ( GET_VARIABLE( g_variables.m_web_panel, bool ) )
							menu_widgets::slider_float( "window opacity##web", &GET_VARIABLE( g_variables.m_web_panel_opacity, float ), 0.05f, 1.f, "%.2f" );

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
			menu_widgets::checkbox( "world fov", &GET_VARIABLE( g_variables.m_world_fov_enable, bool ) );
			if ( GET_VARIABLE( g_variables.m_world_fov_enable, bool ) ) {
				menu_widgets::slider_float( "fov##world", &GET_VARIABLE( g_variables.m_world_fov, float ), -30.f, 60.f, "%.1f" );
			}

<<<<<<< HEAD





=======
			menu_widgets::checkbox( "flip world", &GET_VARIABLE( g_variables.m_flip_world, bool ) );
			if ( GET_VARIABLE( g_variables.m_flip_world, bool ) )
				menu_widgets::checkbox( "gun other side##flip world", &GET_VARIABLE( g_variables.m_flip_world_mirror_hand, bool ) );

			menu_widgets::checkbox( "viewmodel offset", &GET_VARIABLE( g_variables.m_viewmodel_offset_enable, bool ) );
			if ( GET_VARIABLE( g_variables.m_viewmodel_offset_enable, bool ) ) {
				ImGui::OptionPopup(
					"viewmodel offset settings",
					[ & ]( ) {
						menu_widgets::slider_float( "x##viewmodel", &GET_VARIABLE( g_variables.m_viewmodel_x, float ), -30.f, 30.f, "%.2f" );
						menu_widgets::slider_float( "y##viewmodel", &GET_VARIABLE( g_variables.m_viewmodel_y, float ), -30.f, 30.f, "%.2f" );
						menu_widgets::slider_float( "z##viewmodel", &GET_VARIABLE( g_variables.m_viewmodel_z, float ), -30.f, 30.f, "%.2f" );
						menu_widgets::slider_float( "roll##viewmodel", &GET_VARIABLE( g_variables.m_viewmodel_roll, float ), -180.f, 180.f, "%.1f" );
						menu_vp_removals_viewmodel_popup( );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "viewmodel fov", &GET_VARIABLE( g_variables.m_viewmodel_fov_enable, bool ) );
			if ( GET_VARIABLE( g_variables.m_viewmodel_fov_enable, bool ) ) {
				ImGui::OptionPopup(
					"viewmodel fov settings",
					[ & ]( ) { menu_widgets::slider_float( "fov##viewmodel", &GET_VARIABLE( g_variables.m_viewmodel_fov, float ), 1.f, 179.f, "%.1f" ); },
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "weapon sway", &GET_VARIABLE( g_variables.m_weapon_sway, bool ) );
			if ( GET_VARIABLE( g_variables.m_weapon_sway, bool ) ) {
				ImGui::OptionPopup(
					"weapon sway settings",
					[ & ]( ) {
						menu_widgets::slider_float( "scale##weapon sway", &GET_VARIABLE( g_variables.m_weapon_sway_scale, float ), 0.f, 50.f, "%.2f" );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "weapon sheen", &GET_VARIABLE( g_variables.m_weapon_sheen, bool ) );
			if ( GET_VARIABLE( g_variables.m_weapon_sheen, bool ) ) {
				ImGui::OptionPopup(
					"weapon sheen settings",
					[ & ]( ) {
						menu_widgets::color( "color##weapon sheen color", &GET_VARIABLE( g_variables.m_weapon_sheen_color, c_color ),
						                   color_picker_alpha_flags );
						menu_widgets::slider_float( "delay##weapon sheen", &GET_VARIABLE( g_variables.m_weapon_sheen_delay, float ), 0.f, 10.f, "%.1f s",
						                    ImGuiSliderFlags_AlwaysClamp );
						menu_widgets::checkbox( "normal blend##weapon sheen", &GET_VARIABLE( g_variables.m_weapon_sheen_normal, bool ) );
						if ( GET_VARIABLE( g_variables.m_weapon_sheen_normal, bool ) )
							menu_widgets::slider_float( "envmap##weapon sheen", &GET_VARIABLE( g_variables.m_weapon_sheen_env, float ), 0.f, 10.f, "%.1f",
							                    ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "bob changer", &GET_VARIABLE( g_variables.m_viewmodel_bob, bool ) );
			if ( GET_VARIABLE( g_variables.m_viewmodel_bob, bool ) ) {
				ImGui::OptionPopup(
					"bob changer settings",
					[ & ]( ) {
						menu_widgets::slider_float( "cycle", &GET_VARIABLE( g_variables.m_viewmodel_bob_cycle, float ), 0.f, 5.f, "%.2f" );
						menu_widgets::slider_float( "vertical", &GET_VARIABLE( g_variables.m_viewmodel_bob_vertical, float ), 0.f, 10.f, "%.2f" );
						menu_widgets::slider_float( "lateral", &GET_VARIABLE( g_variables.m_viewmodel_bob_lateral, float ), 0.f, 10.f, "%.2f" );
						menu_widgets::slider_float( "lower amount", &GET_VARIABLE( g_variables.m_viewmodel_bob_lower, float ), 0.f, 100.f, "%.1f" );
					},
					ImVec2( 220.f, -1.f ) );
			}
			menu_vp_removals_viewmodel( );
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
		}
		menu_group_end( );

		menu_columns_next( );

		if ( menu_group_begin( "effects" ) ) {
			menu_widgets::checkbox( "bullet tracers", &GET_VARIABLE( g_variables.m_bullet_tracers, bool ) );
			if ( GET_VARIABLE( g_variables.m_bullet_tracers, bool ) ) {
				ImGui::OptionPopup(
					"bullet tracers settings",
					[ & ]( ) {
						menu_widgets::checkbox( "local##bullet tracers", &GET_VARIABLE( g_variables.m_bullet_tracers_local, bool ) );
						ImGui::SameLine( );
						menu_widgets::color( "##bullet tracers local color", &GET_VARIABLE( g_variables.m_bullet_tracers_local_color, c_color ),
						                   color_picker_alpha_flags );

						menu_widgets::checkbox( "teammates##bullet tracers", &GET_VARIABLE( g_variables.m_bullet_tracers_team, bool ) );
						ImGui::SameLine( );
						menu_widgets::color( "##bullet tracers team color", &GET_VARIABLE( g_variables.m_bullet_tracers_team_color, c_color ),
						                   color_picker_alpha_flags );

						/* particle = velocity vp_tracer.vpcf ( bullets.cpp k_tracer_particle ), no width */
						menu_widgets::combo( "style##bullet tracers", &GET_VARIABLE( g_variables.m_bullet_tracers_sprite, int ),
						              "purple laser\0phys beam\0laser beam\0white\0particle\0" );
						menu_widgets::slider_float( "life##bullet tracers", &GET_VARIABLE( g_variables.m_bullet_tracers_life, float ), 0.1f, 10.f, "%.1f s",
						                    ImGuiSliderFlags_AlwaysClamp );
						if ( GET_VARIABLE( g_variables.m_bullet_tracers_sprite, int ) != 4 )
							menu_widgets::slider_float( "width##bullet tracers", &GET_VARIABLE( g_variables.m_bullet_tracers_width, float ), 0.5f, 10.f, "%.1f",
							                    ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "bullet impacts", &GET_VARIABLE( g_variables.m_bullet_impacts, bool ) );
			if ( GET_VARIABLE( g_variables.m_bullet_impacts, bool ) ) {
				ImGui::OptionPopup(
					"bullet impacts settings",
					[ & ]( ) {
						menu_widgets::color( "client color##bullet impacts", &GET_VARIABLE( g_variables.m_bullet_impacts_client_color, c_color ),
						                   color_picker_alpha_flags );
						menu_widgets::color( "server color##bullet impacts", &GET_VARIABLE( g_variables.m_bullet_impacts_server_color, c_color ),
						                   color_picker_alpha_flags );
						menu_widgets::slider_float( "size##bullet impacts", &GET_VARIABLE( g_variables.m_bullet_impacts_size, float ), 0.5f, 10.f, "%.1f u",
						                    ImGuiSliderFlags_AlwaysClamp );
						menu_widgets::slider_float( "duration##bullet impacts", &GET_VARIABLE( g_variables.m_bullet_impacts_duration, float ), 0.1f, 30.f,
						                    "%.1f s", ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "world hit marker", &GET_VARIABLE( g_variables.m_world_hit_marker, bool ) );
			if ( GET_VARIABLE( g_variables.m_world_hit_marker, bool ) ) {
				ImGui::OptionPopup(
					"world hit marker settings",
					[ & ]( ) {
						menu_widgets::color( "color##world hit marker", &GET_VARIABLE( g_variables.m_world_hit_marker_color, c_color ),
						                   color_picker_alpha_flags );
						menu_widgets::slider_float( "size##world hit marker", &GET_VARIABLE( g_variables.m_world_hit_marker_size, float ), 2.f, 20.f, "%.0f px",
						                    ImGuiSliderFlags_AlwaysClamp );
						menu_widgets::slider_float( "duration##world hit marker", &GET_VARIABLE( g_variables.m_world_hit_marker_duration, float ), 0.1f, 5.f,
						                    "%.1f s", ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_vp_impacts( );

			menu_widgets::checkbox( "movement trail", &GET_VARIABLE( g_variables.m_movement_trail, bool ) );
			if ( GET_VARIABLE( g_variables.m_movement_trail, bool ) ) {
				ImGui::OptionPopup(
					"movement trail settings",
					[ & ]( ) {
						menu_widgets::color( "color##movement trail", &GET_VARIABLE( g_variables.m_movement_trail_color, c_color ), color_picker_alpha_flags );
						menu_widgets::color( "crouch color##movement trail", &GET_VARIABLE( g_variables.m_movement_trail_crouch_color, c_color ),
						                   color_picker_alpha_flags );
						menu_widgets::checkbox( "rainbow##movement trail", &GET_VARIABLE( g_variables.m_movement_trail_rainbow, bool ) );
						menu_widgets::checkbox( "air only##movement trail", &GET_VARIABLE( g_variables.m_movement_trail_air_only, bool ) );
						menu_widgets::combo( "sprite##movement trail", &GET_VARIABLE( g_variables.m_movement_trail_sprite, int ),
						              "purple laser\0phys beam\0laser beam\0white\0" );
						menu_widgets::slider_float( "life##movement trail", &GET_VARIABLE( g_variables.m_movement_trail_life, float ), 0.1f, 10.f, "%.1f s",
						                    ImGuiSliderFlags_AlwaysClamp );
						menu_widgets::slider_float( "width##movement trail", &GET_VARIABLE( g_variables.m_movement_trail_width, float ), 0.5f, 20.f, "%.1f",
						                    ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

<<<<<<< HEAD
=======
			menu_widgets::checkbox( "footstep fx", &GET_VARIABLE( g_variables.m_footstep_fx, bool ) );
			if ( GET_VARIABLE( g_variables.m_footstep_fx, bool ) ) {
				menu_widgets::combo( "type##footstep fx", &GET_VARIABLE( g_variables.m_footstep_fx_type, int ),
				              "blood\0feathers\0fireball\0slime\0confetti\0splash\0ring trail\0" );
				menu_widgets::checkbox( "custom color##footstep fx", &GET_VARIABLE( g_variables.m_footstep_fx_custom_color, bool ) );
				if ( GET_VARIABLE( g_variables.m_footstep_fx_custom_color, bool ) ) {
					ImGui::SameLine( );
					menu_widgets::color( "##footstep fx color picker", &GET_VARIABLE( g_variables.m_footstep_fx_color, c_color ),
					                   color_picker_alpha_flags );
				}
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

			menu_widgets::combo( "ragdoll gravity", &GET_VARIABLE( g_variables.m_ragdoll_gravity, int ), "off\0away\0fly up\0" );
			if ( GET_VARIABLE( g_variables.m_ragdoll_gravity, int ) > 0 )
				menu_widgets::slider_float( "strength##ragdoll gravity", &GET_VARIABLE( g_variables.m_ragdoll_gravity_strength, float ), 0.1f, 5.f, "%.1fx",
				                    ImGuiSliderFlags_AlwaysClamp );

			menu_widgets::checkbox( "custom smoke color", &GET_VARIABLE( g_variables.m_custom_smoke, bool ) );
			if ( GET_VARIABLE( g_variables.m_custom_smoke, bool ) ) {
				ImGui::SameLine( );
				menu_widgets::color( "##custom smoke color picker", &GET_VARIABLE( g_variables.m_custom_smoke_color, c_color ),
				                   color_picker_alpha_flags );
			}

<<<<<<< HEAD
=======
			menu_vp_hud_hat( );
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
		}
		menu_group_end( );

		if ( menu_group_begin( "removals" ) ) {
			safe_checkbox( "disable post processing", &GET_VARIABLE( g_variables.m_disable_post_processing, bool ) );

			menu_widgets::checkbox( "remove hud elements", &GET_VARIABLE( g_variables.m_remove_hud_elements, bool ) );
			if ( GET_VARIABLE( g_variables.m_remove_hud_elements, bool ) ) {
				menu_widgets::multiselect( "elements##remove hud", GET_VARIABLE( g_variables.m_removed_hud_elements, std::vector< bool > ),
<<<<<<< HEAD
			                       { "health & armor", "ammo", "weapon selection", "money", "timer & team counter", "chat",
=======
			                       { "health & armor", "ammo", "weapon selection", "killfeed", "radar", "money", "timer & team counter", "chat",
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
			                         "alerts", "hint text", "radio", "vote", "spectator panel", "death cam", "win panel", "c4 icon (under radar)",
			                         "left health bar" },
			                       GET_VARIABLE( g_variables.m_removed_hud_elements, std::vector< bool > ).size( ) );
			}

			menu_widgets::checkbox( "remove ragdolls", &GET_VARIABLE( g_variables.m_remove_ragdolls, bool ) );
			menu_widgets::checkbox( "remove smoke", &GET_VARIABLE( g_variables.m_remove_smoke, bool ) );
			menu_widgets::checkbox( "remove flash", &GET_VARIABLE( g_variables.m_remove_flash, bool ) );
			if ( GET_VARIABLE( g_variables.m_remove_flash, bool ) ) {
				ImGui::OptionPopup(
					"remove flash settings",
					[]( ) {
						menu_widgets::slider_float( "opacity##remove flash", &GET_VARIABLE( g_variables.m_remove_flash_opacity, float ), 0.f,
					                        100.f, "%.0f%%", ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}
			menu_widgets::checkbox( "remove first person legs", &GET_VARIABLE( g_variables.m_remove_first_person_legs, bool ) );
			menu_widgets::checkbox( "remove visual recoil", &GET_VARIABLE( g_variables.m_remove_visual_recoil, bool ) );
			menu_widgets::checkbox( "remove scope overlay", &GET_VARIABLE( g_variables.m_remove_scope, bool ) );
<<<<<<< HEAD
=======
			menu_widgets::checkbox( "instant scope", &GET_VARIABLE( g_variables.m_instant_scope, bool ) );
			menu_vp_removals( );

			menu_vp_world_removals( );
		}
		menu_group_end( );

		if ( menu_group_begin( "map geometry" ) ) {
			menu_vp_mapgeo( );
		}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
		menu_group_end( );

		menu_columns_end( );
		break;
	}
	case 2: {
		menu_columns_begin( );

		if ( menu_group_begin( "screen" ) ) {
			menu_widgets::checkbox( "aspect ratio", &GET_VARIABLE( g_variables.m_aspect_ratio_enable, bool ) );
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

						menu_widgets::slider_float( "ratio##aspect ratio", &pending_ratio, 0.5f, 4.f, "%.3f", ImGuiSliderFlags_AlwaysClamp );

						if ( ImGui::Button( "apply##aspect ratio", ImVec2( -1.f, 15.f ) ) ) {
							live_ratio    = pending_ratio;
							applied_ratio = pending_ratio;
						}

						menu_widgets::checkbox( "stretch hud##aspect ratio", &GET_VARIABLE( g_variables.m_aspect_ratio_hud, bool ) );

						menu_widgets::checkbox( "stretch crosshair##aspect ratio", &GET_VARIABLE( g_variables.m_aspect_ratio_overlay, bool ) );

						menu_widgets::checkbox( "stretch cheat overlays##aspect ratio",
						                 &GET_VARIABLE( g_variables.m_aspect_ratio_cheat_overlay, bool ) );
					},
					ImVec2( 220.f, -1.f ) );
			}

<<<<<<< HEAD
=======
			/* real res untouched: finished frame (world + hud + menus + overlays) crunched to the res and scaled back up */
			menu_widgets::checkbox( "resolution spoofer", &GET_VARIABLE( g_variables.m_resolution_spoof, bool ) );
			if ( GET_VARIABLE( g_variables.m_resolution_spoof, bool ) ) {
				ImGui::OptionPopup(
					"resolution spoofer settings",
					[ & ]( ) {
						struct res_t {
							int m_width, m_height;
							const char* m_aspect;
						};

						static constexpr res_t k_resolutions[] = {
							{ 1920, 1440, "4:3" },  { 1920, 1080, "16:9" }, { 1680, 1050, "16:10" }, { 1600, 1200, "4:3" },
							{ 1600, 900, "16:9" },  { 1440, 1080, "4:3" },  { 1440, 900, "16:10" },  { 1366, 768, "16:9" },
							{ 1280, 1024, "5:4" },  { 1280, 960, "4:3" },   { 1280, 800, "16:10" },  { 1280, 720, "16:9" },
							{ 1200, 900, "4:3" },   { 1152, 864, "4:3" },   { 1024, 768, "4:3" },    { 1024, 576, "16:9" },
							{ 960, 720, "4:3" },    { 960, 540, "16:9" },   { 800, 600, "4:3" },     { 640, 480, "4:3" },
						};

						int& width  = GET_VARIABLE( g_variables.m_resolution_spoof_width, int );
						int& height = GET_VARIABLE( g_variables.m_resolution_spoof_height, int );

						// real back buffer from Present; 0 before the first frame = list everything
						const int screen_width  = g_resolution_spoof.m_screen_width;
						const int screen_height = g_resolution_spoof.m_screen_height;

						const std::string preview = std::to_string( width ) + "x" + std::to_string( height );

						if ( ImGui::BeginCombo( "resolution##res spoof", preview.c_str( ) ) ) {
							for ( const res_t& res : k_resolutions ) {
								if ( screen_width > 0 && ( res.m_width > screen_width || res.m_height > screen_height ||
								                           ( res.m_width == screen_width && res.m_height == screen_height ) ) )
									continue;

								const std::string label = std::to_string( res.m_width ) + "x" + std::to_string( res.m_height ) + "  " + res.m_aspect;

								if ( ImGui::Selectable( label.c_str( ), width == res.m_width && height == res.m_height ) ) {
									width  = res.m_width;
									height = res.m_height;
								}
							}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

							ImGui::EndCombo( );
						}

						// off: square pixels at the res's line count, world keeps the screen shape
						menu_widgets::checkbox( "stretch to fill##res spoof", &GET_VARIABLE( g_variables.m_resolution_spoof_stretch, bool ) );

<<<<<<< HEAD
=======
						menu_widgets::checkbox( "scale net graph##res spoof", &GET_VARIABLE( g_variables.m_resolution_spoof_net_graph, bool ) );
					},
					ImVec2( 220.f, -1.f ) );
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
			}

			/* one shader pass over the finished back buffer in end_scene; menu drawn after, never graded */
			menu_widgets::checkbox( "color correction", &GET_VARIABLE( g_variables.m_color_correction, bool ) );
			if ( GET_VARIABLE( g_variables.m_color_correction, bool ) ) {
				ImGui::OptionPopup(
					"color correction settings",
					[ & ]( ) {
						menu_widgets::slider_float( "exposure##color correction", &GET_VARIABLE( g_variables.m_color_correction_exposure, float ), -3.f,
						                    3.f, "%+.2f ev" );

						ImGui::Label( "levels" );
						menu_widgets::slider_float( "in black##color correction", &GET_VARIABLE( g_variables.m_color_correction_levels_in_black, float ),
						                    0.f, 0.99f, "%.2f", ImGuiSliderFlags_AlwaysClamp );
						menu_widgets::slider_float( "in white##color correction", &GET_VARIABLE( g_variables.m_color_correction_levels_in_white, float ),
						                    0.01f, 1.f, "%.2f", ImGuiSliderFlags_AlwaysClamp );
						menu_widgets::slider_float( "gamma##color correction", &GET_VARIABLE( g_variables.m_color_correction_levels_gamma, float ), 0.1f,
						                    10.f, "%.2f", ImGuiSliderFlags_AlwaysClamp );
						menu_widgets::slider_float( "out black##color correction",
						                    &GET_VARIABLE( g_variables.m_color_correction_levels_out_black, float ), 0.f, 1.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );
						menu_widgets::slider_float( "out white##color correction",
						                    &GET_VARIABLE( g_variables.m_color_correction_levels_out_white, float ), 0.f, 1.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );

						// the remap divides by ( in white - in black ), so they can never meet
						if ( GET_VARIABLE( g_variables.m_color_correction_levels_in_black, float ) >=
						     GET_VARIABLE( g_variables.m_color_correction_levels_in_white, float ) )
							GET_VARIABLE( g_variables.m_color_correction_levels_in_white, float ) =
								GET_VARIABLE( g_variables.m_color_correction_levels_in_black, float ) + 0.01f;

						draw_color_correction_curves( );

						ImGui::Label( "tone" );
						menu_widgets::slider_float( "highlights##color correction", &GET_VARIABLE( g_variables.m_color_correction_highlights, float ),
						                    -1.f, 1.f, "%+.2f" );
						menu_widgets::slider_float( "shadows##color correction", &GET_VARIABLE( g_variables.m_color_correction_shadows, float ), -1.f,
						                    1.f, "%+.2f" );

						ImGui::Label( "color" );
						menu_widgets::slider_float( "red##color correction", &GET_VARIABLE( g_variables.m_color_correction_red, float ), 0.f, 2.f,
						                    "%.2f" );
						menu_widgets::slider_float( "green##color correction", &GET_VARIABLE( g_variables.m_color_correction_green, float ), 0.f, 2.f,
						                    "%.2f" );
						menu_widgets::slider_float( "blue##color correction", &GET_VARIABLE( g_variables.m_color_correction_blue, float ), 0.f, 2.f,
						                    "%.2f" );
						menu_widgets::slider_float( "hue##color correction", &GET_VARIABLE( g_variables.m_color_correction_hue, float ), -180.f, 180.f,
						                    "%.1f" );
						menu_widgets::slider_float( "saturation##color correction", &GET_VARIABLE( g_variables.m_color_correction_saturation, float ),
						                    0.f, 3.f, "%.2f" );
						menu_widgets::slider_float( "contrast##color correction", &GET_VARIABLE( g_variables.m_color_correction_contrast, float ), 0.5f,
						                    1.5f, "%.3f" );
						menu_widgets::slider_float( "temperature##color correction", &GET_VARIABLE( g_variables.m_color_correction_temperature, float ),
						                    -1.f, 1.f, "%+.2f" );

						if ( ImGui::Button( "reset##color correction", ImVec2( -1.f, 15.f ) ) )
							reset_color_correction( );
					},
					ImVec2( 260.f, -1.f ) );
			}

			menu_widgets::checkbox( "sharpen", &GET_VARIABLE( g_variables.m_sharpen, bool ) );
			if ( GET_VARIABLE( g_variables.m_sharpen, bool ) ) {
				ImGui::OptionPopup(
					"sharpen settings",
					[ & ]( ) {
						menu_widgets::slider_float( "strength##sharpen", &GET_VARIABLE( g_variables.m_sharpen_strength, float ), 0.f, 5.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );

						menu_widgets::slider_float( "threshold##sharpen", &GET_VARIABLE( g_variables.m_sharpen_threshold, float ), 0.f, 0.2f, "%.3f",
						                    ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "film grain", &GET_VARIABLE( g_variables.m_film_grain, bool ) );
			if ( GET_VARIABLE( g_variables.m_film_grain, bool ) ) {
				ImGui::OptionPopup(
					"film grain settings",
					[ & ]( ) {
						menu_widgets::slider_float( "intensity##film grain", &GET_VARIABLE( g_variables.m_film_grain_intensity, float ), 0.f, 0.3f,
						                    "%.3f", ImGuiSliderFlags_AlwaysClamp );

						menu_widgets::slider_float( "size##film grain", &GET_VARIABLE( g_variables.m_film_grain_size, float ), 1.f, 4.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );

						menu_widgets::slider_float( "response position##film grain", &GET_VARIABLE( g_variables.m_film_grain_response_position, float ),
						                    0.f, 1.f, "%.2f", ImGuiSliderFlags_AlwaysClamp );
						menu_widgets::slider_float( "response range##film grain", &GET_VARIABLE( g_variables.m_film_grain_response_range, float ), 0.05f,
						                    1.f, "%.2f", ImGuiSliderFlags_AlwaysClamp );
						menu_widgets::slider_float( "minimum response##film grain", &GET_VARIABLE( g_variables.m_film_grain_response_minimum, float ),
						                    0.f, 1.f, "%.2f", ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "vignette", &GET_VARIABLE( g_variables.m_vignette, bool ) );
			if ( GET_VARIABLE( g_variables.m_vignette, bool ) ) {
				ImGui::OptionPopup(
					"vignette settings",
					[ & ]( ) {
						menu_widgets::color( "color##vignette", &GET_VARIABLE( g_variables.m_vignette_color, c_color ), color_picker_alpha_flags );

						menu_widgets::slider_float( "radius##vignette", &GET_VARIABLE( g_variables.m_vignette_radius, float ), 0.f, 1.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );
						menu_widgets::slider_float( "feather##vignette", &GET_VARIABLE( g_variables.m_vignette_feather, float ), 0.f, 1.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );

						menu_widgets::slider_float( "aspect ratio##vignette", &GET_VARIABLE( g_variables.m_vignette_aspect, float ), 0.25f, 4.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );

						menu_widgets::slider_float( "blur##vignette", &GET_VARIABLE( g_variables.m_vignette_blur, float ), 0.f, 32.f, "%.1f",
						                    ImGuiSliderFlags_AlwaysClamp );

						menu_widgets::checkbox( "invert##vignette", &GET_VARIABLE( g_variables.m_vignette_invert, bool ) );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "invert", &GET_VARIABLE( g_variables.m_invert_filter, bool ) );
			if ( GET_VARIABLE( g_variables.m_invert_filter, bool ) ) {
				ImGui::OptionPopup(
					"invert settings",
					[ & ]( ) {
						menu_widgets::combo( "mode##invert", &GET_VARIABLE( g_variables.m_invert_filter_mode, int ), "color\0" "brightness\0" );
						menu_widgets::slider_float( "strength##invert", &GET_VARIABLE( g_variables.m_invert_filter_strength, float ), 0.f, 1.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "posterize", &GET_VARIABLE( g_variables.m_posterize, bool ) );
			if ( GET_VARIABLE( g_variables.m_posterize, bool ) ) {
				ImGui::OptionPopup(
					"posterize settings",
					[ & ]( ) {
						menu_widgets::slider_int( "levels##posterize", &GET_VARIABLE( g_variables.m_posterize_levels, int ), 2, 64, "%d",
						                  ImGuiSliderFlags_AlwaysClamp );
						menu_widgets::slider_float( "dither##posterize", &GET_VARIABLE( g_variables.m_posterize_dither, float ), 0.f, 1.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );
						menu_widgets::slider_float( "strength##posterize", &GET_VARIABLE( g_variables.m_posterize_strength, float ), 0.f, 1.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "deband", &GET_VARIABLE( g_variables.m_deband, bool ) );
			if ( GET_VARIABLE( g_variables.m_deband, bool ) ) {
				ImGui::OptionPopup(
					"deband settings",
					[ & ]( ) {
						menu_widgets::slider_int( "quality##deband", &GET_VARIABLE( g_variables.m_deband_iterations, int ), 1, 4, "%d",
						                  ImGuiSliderFlags_AlwaysClamp );
						menu_widgets::slider_float( "strength##deband", &GET_VARIABLE( g_variables.m_deband_strength, float ), 1.f, 50.f, "%.0f",
						                    ImGuiSliderFlags_AlwaysClamp );
						menu_widgets::slider_float( "radius##deband", &GET_VARIABLE( g_variables.m_deband_radius, float ), 4.f, 48.f, "%.0f px",
						                    ImGuiSliderFlags_AlwaysClamp );
						menu_widgets::slider_float( "dither##deband", &GET_VARIABLE( g_variables.m_deband_grain, float ), 0.f, 64.f, "%.0f",
						                    ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "channel shift", &GET_VARIABLE( g_variables.m_channel_shift, bool ) );
			if ( GET_VARIABLE( g_variables.m_channel_shift, bool ) ) {
				ImGui::OptionPopup(
					"channel shift settings",
					[ & ]( ) {
						menu_widgets::slider_float( "red x##channel shift", &GET_VARIABLE( g_variables.m_channel_shift_red_x, float ), -32.f, 32.f, "%.1f px" );
						menu_widgets::slider_float( "red y##channel shift", &GET_VARIABLE( g_variables.m_channel_shift_red_y, float ), -32.f, 32.f, "%.1f px" );
						menu_widgets::slider_float( "green x##channel shift", &GET_VARIABLE( g_variables.m_channel_shift_green_x, float ), -32.f, 32.f,
						                    "%.1f px" );
						menu_widgets::slider_float( "green y##channel shift", &GET_VARIABLE( g_variables.m_channel_shift_green_y, float ), -32.f, 32.f,
						                    "%.1f px" );
						menu_widgets::slider_float( "blue x##channel shift", &GET_VARIABLE( g_variables.m_channel_shift_blue_x, float ), -32.f, 32.f,
						                    "%.1f px" );
						menu_widgets::slider_float( "blue y##channel shift", &GET_VARIABLE( g_variables.m_channel_shift_blue_y, float ), -32.f, 32.f,
						                    "%.1f px" );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "bloom", &GET_VARIABLE( g_variables.m_bloom, bool ) );

			if ( GET_VARIABLE( g_variables.m_bloom, bool ) ) {
				ImGui::OptionPopup(
					"bloom settings",
					[ & ]( ) {
						menu_widgets::slider_float( "intensity##bloom", &GET_VARIABLE( g_variables.m_bloom_intensity, float ), 0.f, 3.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );

						menu_widgets::slider_float( "threshold##bloom", &GET_VARIABLE( g_variables.m_bloom_curve, float ), 0.f, 10.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );

						menu_widgets::slider_float( "radius##bloom", &GET_VARIABLE( g_variables.m_bloom_radius, float ), 0.f, 1.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );

						menu_widgets::slider_float( "saturation##bloom", &GET_VARIABLE( g_variables.m_bloom_saturation, float ), 0.f, 3.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );

						menu_widgets::slider_float( "aspect ratio##bloom", &GET_VARIABLE( g_variables.m_bloom_aspect, float ), -1.f, 1.f, "%.2f",
						                    ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}
		}
		menu_group_end( );

		if ( menu_group_begin( "crosshair" ) ) {
<<<<<<< HEAD
=======
			menu_widgets::checkbox( "sniper crosshair", &GET_VARIABLE( g_variables.m_sniper_crosshair, bool ) );

			if ( GET_VARIABLE( g_variables.m_sniper_crosshair, bool ) ) {
				ImGui::OptionPopup(
					"sniper crosshair settings",
					[ & ]( ) {
						menu_widgets::combo( "style##sniper crosshair style", &GET_VARIABLE( g_variables.m_sniper_crosshair_style, int ),
					                  "clarity\0kamidere\0interwebz\0custom\0" );

						const int style = GET_VARIABLE( g_variables.m_sniper_crosshair_style, int );

						menu_widgets::color( "color##sniper crosshair color", &GET_VARIABLE( g_variables.m_sniper_crosshair_color, c_color ),
						                   color_picker_alpha_flags );

						if ( style == 3 ) {
							menu_widgets::slider_float( "size##sniper crosshair", &GET_VARIABLE( g_variables.m_sniper_crosshair_size, float ), 0.f, 10.f,
							                    "%.1f" );
							menu_widgets::slider_float( "thickness##sniper crosshair", &GET_VARIABLE( g_variables.m_sniper_crosshair_thickness, float ),
							                    0.f, 3.f, "%.1f" );
							menu_widgets::slider_float( "gap##sniper crosshair", &GET_VARIABLE( g_variables.m_sniper_crosshair_gap, float ), -5.f, 5.f,
							                    "%.1f" );

							menu_widgets::checkbox( "dot##sniper crosshair", &GET_VARIABLE( g_variables.m_sniper_crosshair_dot, bool ) );

							menu_widgets::checkbox( "t style##sniper crosshair", &GET_VARIABLE( g_variables.m_sniper_crosshair_t, bool ) );

							menu_widgets::checkbox( "outline##sniper crosshair", &GET_VARIABLE( g_variables.m_sniper_crosshair_outline, bool ) );
						}

						if ( style == 2 ) {
							menu_widgets::color( "dot color##sniper crosshair dot color",
							                   &GET_VARIABLE( g_variables.m_sniper_crosshair_dot_color, c_color ), color_picker_alpha_flags );

							menu_widgets::slider_float( "size##sniper crosshair interwebz size",
							                    &GET_VARIABLE( g_variables.m_sniper_crosshair_interwebz_size, float ), 0.5f, 4.f, "%.1fx" );

							menu_widgets::slider_int( "thickness##sniper crosshair interwebz thickness",
							                  &GET_VARIABLE( g_variables.m_sniper_crosshair_interwebz_thickness, int ), 1, 8, "%d px" );

							menu_widgets::slider_int( "gap##sniper crosshair interwebz gap",
							                  &GET_VARIABLE( g_variables.m_sniper_crosshair_interwebz_gap, int ), 0, 20, "%d px" );

							menu_widgets::checkbox( "arm corner outline##sniper crosshair interwebz arm corners",
							                 &GET_VARIABLE( g_variables.m_sniper_crosshair_interwebz_arm_corners, bool ) );

							menu_widgets::checkbox( "dot corner outline##sniper crosshair interwebz dot corners",
							                 &GET_VARIABLE( g_variables.m_sniper_crosshair_interwebz_dot_corners, bool ) );
						}

						if ( style == 1 || style == 2 || ( style == 3 && GET_VARIABLE( g_variables.m_sniper_crosshair_outline, bool ) ) ) {
							menu_widgets::color( "outline color##sniper crosshair outline color",
							                   &GET_VARIABLE( g_variables.m_sniper_crosshair_outline_color, c_color ),
							                   color_picker_alpha_flags );
						}

						if ( style == 3 && GET_VARIABLE( g_variables.m_sniper_crosshair_outline, bool ) ) {
							menu_widgets::slider_float( "outline thickness##sniper crosshair",
							                    &GET_VARIABLE( g_variables.m_sniper_crosshair_outline_thickness, float ), 0.1f, 3.f, "%.1f" );
						}
					},
					ImVec2( 220.f, -1.f ) );
			}

>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
			menu_widgets::checkbox( "custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair, bool ) );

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
							menu_widgets::checkbox( "left", left );
							menu_widgets::checkbox( "right", right );
							menu_widgets::checkbox( "top", top );
							menu_widgets::checkbox( "bottom", bottom );
							ImGui::PopID( );
						};

						/* popup = AlwaysAutoResize -> default table sizing is FixedFit, force stretch */
						if ( !ImGui::BeginTable( "##custom crosshair columns", 2, ImGuiTableFlags_SizingStretchSame ) )
							return;
						ImGui::TableNextColumn( );

						menu_widgets::checkbox( "antialiased##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_antialias, bool ) );
						menu_widgets::checkbox( "dot##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_dot, bool ) );
						menu_widgets::checkbox( "outline##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_outline, bool ) );
						menu_widgets::checkbox( "only some sides##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_sides_only, bool ) );
						if ( GET_VARIABLE( g_variables.m_custom_crosshair_sides_only, bool ) )
							sides( "custom crosshair sides", &GET_VARIABLE( g_variables.m_custom_crosshair_side_left, bool ),
							       &GET_VARIABLE( g_variables.m_custom_crosshair_side_right, bool ),
							       &GET_VARIABLE( g_variables.m_custom_crosshair_side_top, bool ),
							       &GET_VARIABLE( g_variables.m_custom_crosshair_side_bottom, bool ) );

						if ( n_custom_crosshair::blend_combo( "blend##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_blend, int ) ) )
							ImGui::SetTooltip( "how the arms + dot mix with the frame under them.\n"
							                   "additive adds light; the rest work like photoshop layer modes.\n"
							                   "alpha is the opacity. the outline always draws normal." );

						menu_widgets::slider_float( "thickness##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_thickness, float ), 0.5f, 5.f,
						                    "%.1f" );
						menu_widgets::slider_float( "length##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_length, float ), 0.5f, 20.f,
						                    "%.1f" );
						menu_widgets::slider_float( "gap##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_gap, float ), -10.f, 10.f, "%.1f" );
						menu_widgets::slider_float( "aspect##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_aspect, float ), 0.1f, 10.f,
						                    "%.2f" );
						menu_widgets::slider_float( "gap aspect##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_gap_aspect, float ), 0.1f,
						                    5.f, "%.2f" );
						menu_widgets::slider_float( "rotation##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_rotation, float ), 0.f, 360.f,
						                    "%.0f deg" );
						menu_widgets::checkbox( "taper##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_taper, bool ) );
						if ( GET_VARIABLE( g_variables.m_custom_crosshair_taper, bool ) ) {
							menu_widgets::slider_float( "near width##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_taper_near, float ), 0.f,
							                    10.f, "%.2f" );
							menu_widgets::slider_float( "far width##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_taper_far, float ), 0.f,
							                    10.f, "%.2f" );
						}

						menu_widgets::color( "color##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_color, c_color ),
						                   color_picker_alpha_flags );

						menu_widgets::checkbox( "gradient##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_gradient, bool ) );
						if ( GET_VARIABLE( g_variables.m_custom_crosshair_gradient, bool ) ) {
							menu_widgets::color( "center / outer##custom crosshair gradient",
							                   &GET_VARIABLE( g_variables.m_custom_crosshair_gradient_center, c_color ), color_picker_alpha_flags );
							ImGui::SameLine( );
							menu_widgets::color( "##custom crosshair gradient outer", &GET_VARIABLE( g_variables.m_custom_crosshair_gradient_outer, c_color ),
							                   color_picker_alpha_flags, 1 );
							menu_widgets::slider_float( "gradient start##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_gradient_start, float ),
							                    0.f, 1.f, "%.2f" );
							menu_widgets::slider_float( "gradient end##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_gradient_end, float ), 0.f,
							                    1.f, "%.2f" );
							float& grad_end = GET_VARIABLE( g_variables.m_custom_crosshair_gradient_end, float );
							grad_end        = ImMax( grad_end, GET_VARIABLE( g_variables.m_custom_crosshair_gradient_start, float ) );
						}

						ImGui::TableNextColumn( );

						if ( GET_VARIABLE( g_variables.m_custom_crosshair_dot, bool ) ) {
							menu_widgets::checkbox( "round dot##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_dot_circle, bool ) );
							menu_widgets::checkbox( "custom dot color##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_dot_custom_color, bool ) );
							if ( GET_VARIABLE( g_variables.m_custom_crosshair_dot_custom_color, bool ) ) {
								ImGui::SameLine( );
								menu_widgets::color( "##custom crosshair dot color", &GET_VARIABLE( g_variables.m_custom_crosshair_dot_color, c_color ),
								                   color_picker_alpha_flags );
							}
						}

						if ( GET_VARIABLE( g_variables.m_custom_crosshair_outline, bool ) ) {
							menu_widgets::checkbox( "outline on lines##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_outline_on_lines, bool ) );
							menu_widgets::checkbox( "outline on dot##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_outline_on_dot, bool ) );
							float& outline_thickness = GET_VARIABLE( g_variables.m_custom_crosshair_outline_thickness, float );
							menu_widgets::slider_float( "outline thickness##custom crosshair", &outline_thickness, 0.1f, 5.f, "%.1f" );
							outline_thickness = roundf( outline_thickness * 10.f ) / 10.f;
							menu_widgets::color( "outline color##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_outline_color, c_color ),
							                   color_picker_alpha_flags );
							menu_widgets::checkbox( "soft outline (drop shadow)##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_outline_blur, bool ) );
							if ( GET_VARIABLE( g_variables.m_custom_crosshair_outline_blur, bool ) )
								menu_widgets::slider_float( "softness##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_outline_blur_radius, float ),
								                    0.5f, 10.f, "%.1f" );
							menu_widgets::checkbox( "outline only some sides##custom crosshair",
							                 &GET_VARIABLE( g_variables.m_custom_crosshair_outline_sides_only, bool ) );
							if ( GET_VARIABLE( g_variables.m_custom_crosshair_outline_sides_only, bool ) )
								sides( "custom crosshair outline sides", &GET_VARIABLE( g_variables.m_custom_crosshair_outline_side_left, bool ),
								       &GET_VARIABLE( g_variables.m_custom_crosshair_outline_side_right, bool ),
								       &GET_VARIABLE( g_variables.m_custom_crosshair_outline_side_top, bool ),
								       &GET_VARIABLE( g_variables.m_custom_crosshair_outline_side_bottom, bool ) );
						}

						menu_widgets::checkbox( "dynamic spread##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_dynamic, bool ) );
						if ( GET_VARIABLE( g_variables.m_custom_crosshair_dynamic, bool ) ) {
							float& dyn_min = GET_VARIABLE( g_variables.m_custom_crosshair_dynamic_min, float );
							float& dyn_ref = GET_VARIABLE( g_variables.m_custom_crosshair_dynamic_ref, float );
							menu_widgets::range_slider_float( "dynamic speed response", &dyn_min, &dyn_ref, 0.f, 900.f, 1.f, 1000.f,
							                                 "%.0f / %.0f u/s" );
							dyn_ref = ImClamp( dyn_ref, 1.f, 1000.f );
							if ( dyn_min >= dyn_ref )
								dyn_min = ImMax( 0.f, dyn_ref - 1.f );
							menu_widgets::slider_float( "max spread##custom crosshair", &GET_VARIABLE( g_variables.m_custom_crosshair_dynamic_max, float ), 0.f,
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

						menu_widgets::checkbox( "moving preview background##custom crosshair", &s_preview_bg );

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

			menu_widgets::checkbox( "csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair, bool ) );

			if ( GET_VARIABLE( g_variables.m_csgo_crosshair, bool ) ) {
				ImGui::OptionPopup(
					"csgo crosshair settings",
					[ & ]( ) {
						menu_widgets::combo( "style##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_style, int ), "default\0default static\0" );
						menu_widgets::color( "color##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_color, c_color ), color_picker_alpha_flags );
						menu_widgets::slider_float( "gap offset##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_gap, float ), -20.f, 20.f, "%.1f" );
						menu_widgets::slider_float( "gap aspect##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_gap_aspect, float ), 0.25f, 4.f,
						                    "%.2f" );
						menu_widgets::slider_float( "arm aspect##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_aspect, float ), 0.25f, 4.f,
						                    "%.2f" );
						menu_widgets::slider_float( "scale##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_scale, float ), 0.5f, 8.f, "%.2f" );
						menu_widgets::checkbox( "crisp##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_crisp, bool ) );
						menu_widgets::checkbox( "additive##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_additive, bool ) );
						menu_widgets::slider_float( "black##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_black, float ), 0.f, 1.f, "%.2f" );
						menu_widgets::slider_float( "velocity sens##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_vel_sens, float ), 0.f, 2.f,
						                    "%.2f" );
						menu_widgets::slider_float( "velocity smooth##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_smooth, float ), 0.f, 0.5f,
						                    "%.2f s" );
						if ( GET_VARIABLE( g_variables.m_csgo_crosshair_style, int ) == 0 )
							menu_widgets::checkbox( "spread lines##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_arcs, bool ) );
						menu_widgets::checkbox( "arms##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_pips, bool ) );
						menu_widgets::checkbox( "enemy red##csgo crosshair", &GET_VARIABLE( g_variables.m_csgo_crosshair_enemy_red, bool ) );
					},
					ImVec2( 220.f, -1.f ) );
			}

			safe_checkbox( "force crosshair", &GET_VARIABLE( g_variables.m_force_crosshair, bool ) );

			menu_widgets::checkbox( "default crosshair color", &GET_VARIABLE( g_variables.m_panorama_crosshair_color, bool ) );

			if ( GET_VARIABLE( g_variables.m_panorama_crosshair_color, bool ) ) {
				ImGui::SameLine( );
				menu_widgets::color( "##default crosshair color picker",
				                   &GET_VARIABLE( g_variables.m_panorama_crosshair_color_value, c_color ), color_picker_alpha_flags );
			}

			menu_widgets::checkbox( "inaccuracy overlay", &GET_VARIABLE( g_variables.m_inaccuracy_overlay, bool ) );
			if ( GET_VARIABLE( g_variables.m_inaccuracy_overlay, bool ) ) {
				ImGui::SameLine( );
				menu_widgets::color( "##inaccuracy overlay color", &GET_VARIABLE( g_variables.m_inaccuracy_overlay_color, c_color ), color_picker_alpha_flags );
			}

			menu_vp_hud_scope( );
		}
		menu_group_end( );

		menu_columns_next( );

		if ( menu_group_begin( "hud" ) ) {
			menu_widgets::checkbox( "hud color", &GET_VARIABLE( g_variables.m_panorama_hud_color, bool ) );

			if ( GET_VARIABLE( g_variables.m_panorama_hud_color, bool ) ) {
				ImGui::OptionPopup(
					"hud color settings",
					[ & ]( ) {
						menu_widgets::color( "color##hud color picker", &GET_VARIABLE( g_variables.m_panorama_hud_color_value, c_color ),
						                   color_picker_alpha_flags );

						menu_widgets::checkbox( "additive##hud color", &GET_VARIABLE( g_variables.m_panorama_hud_color_additive, bool ) );

						menu_widgets::checkbox( "rainbow##hud color", &GET_VARIABLE( g_variables.m_panorama_hud_color_rainbow, bool ) );
						if ( GET_VARIABLE( g_variables.m_panorama_hud_color_rainbow, bool ) )
							menu_widgets::slider_float( "rainbow speed##hud color", &GET_VARIABLE( g_variables.m_panorama_hud_color_rainbow_speed, float ),
							                    0.1f, 3.f, "%.2f" );
					},
					ImVec2( 220.f, -1.f ) );
			}

<<<<<<< HEAD


			menu_vp_hud_misc( );

=======
			menu_widgets::checkbox( "square radar", &GET_VARIABLE( g_variables.m_square_radar, bool ) );

			menu_widgets::checkbox( "keep killfeed", &GET_VARIABLE( g_variables.m_keep_killfeed, bool ) );

			menu_vp_hud_misc( );

			menu_widgets::checkbox( "custom net graph", &GET_VARIABLE( g_variables.m_net_graph, bool ) );

			if ( GET_VARIABLE( g_variables.m_net_graph, bool ) ) {
				ImGui::OptionPopup(
					"net graph settings",
					[ & ]( ) {
						ImGui::TextDisabled( "shown with net_graph 1" );
						ImGui::TextDisabled( "font: fonts > net graph" );

						static constexpr int k_net_graph_map[] = { 0, 1, 2, 7, 10 };
						auto& net_items                        = GET_VARIABLE( g_variables.m_net_graph_items, std::vector< bool > );
						std::vector< bool > net_shown;
						for ( const int index : k_net_graph_map )
							net_shown.push_back( index < static_cast< int >( net_items.size( ) ) && net_items[ index ] );
						if ( menu_widgets::multiselect( "shown##net graph", net_shown, { "fps", "frame var", "ping", "tick", "server type" },
						                        static_cast< int >( net_shown.size( ) ) ) )
							for ( int i = 0; i < IM_ARRAYSIZE( k_net_graph_map ); i++ )
								if ( k_net_graph_map[ i ] < static_cast< int >( net_items.size( ) ) )
									net_items[ k_net_graph_map[ i ] ] = net_shown[ i ];
						menu_widgets::checkbox( "lerp##net graph", &GET_VARIABLE( g_variables.m_net_graph_lerp, bool ) );

						menu_widgets::color( "text color##net graph", &GET_VARIABLE( g_variables.m_net_graph_color, c_color ), color_picker_alpha_flags );
						menu_widgets::checkbox( "warning colors##net graph", &GET_VARIABLE( g_variables.m_net_graph_warn_colors, bool ) );
						if ( GET_VARIABLE( g_variables.m_net_graph_warn_colors, bool ) ) {
							menu_widgets::color( "low / mid / high##net graph warn3", &GET_VARIABLE( g_variables.m_net_graph_warn3, c_color ),
							                   color_picker_alpha_flags );
							ImGui::SameLine( );
							menu_widgets::color( "##net graph warn2", &GET_VARIABLE( g_variables.m_net_graph_warn2, c_color ), color_picker_alpha_flags, 1 );
							ImGui::SameLine( );
							menu_widgets::color( "##net graph warn1", &GET_VARIABLE( g_variables.m_net_graph_warn1, c_color ), color_picker_alpha_flags, 2 );
						}

						menu_widgets::combo( "text style##net graph", &GET_VARIABLE( g_variables.m_net_graph_text_style, int ), "none\0shadow\0outline\0" );
						if ( GET_VARIABLE( g_variables.m_net_graph_text_style, int ) != 0 )
							menu_widgets::color( "outline color##net graph", &GET_VARIABLE( g_variables.m_net_graph_outline_color, c_color ),
							                   color_picker_alpha_flags );

						menu_widgets::checkbox( "background##net graph", &GET_VARIABLE( g_variables.m_net_graph_background, bool ) );
						if ( GET_VARIABLE( g_variables.m_net_graph_background, bool ) ) {
							ImGui::SameLine( );
							menu_widgets::color( "##net graph background color", &GET_VARIABLE( g_variables.m_net_graph_background_color, c_color ),
							                   color_picker_alpha_flags );
						}

						menu_widgets::slider_int( "x##net graph", &GET_VARIABLE( g_variables.m_net_graph_x, int ), -1, g_ctx.m_width,
						                  GET_VARIABLE( g_variables.m_net_graph_x, int ) < 0 ? "stock" : "%d px" );
						menu_widgets::slider_int( "y##net graph", &GET_VARIABLE( g_variables.m_net_graph_y, int ), -1, g_ctx.m_height,
						                  GET_VARIABLE( g_variables.m_net_graph_y, int ) < 0 ? "stock" : "%d px" );
					},
					ImVec2( 220.f, -1.f ) );
			}
		}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
		menu_group_end( );

		if ( menu_group_begin( "hud style" ) ) {
			/* scaleform-hud-cs2 1:1: colour + plate alpha follow cl_hud_color / cl_hud_radar_background_alpha, no own settings */
			menu_widgets::checkbox( "scaleform hud", &GET_VARIABLE( g_variables.m_scaleform, bool ) );

			menu_widgets::checkbox( "chud hud", &GET_VARIABLE( g_variables.m_chud_hud, bool ) );

			if ( GET_VARIABLE( g_variables.m_chud_hud, bool ) ) {
				ImGui::OptionPopup(
					"chud hud settings",
					[ & ]( ) {
						menu_widgets::color( "primary color##chud hud color", &GET_VARIABLE( g_variables.m_chud_hud_color, c_color ),
						                   color_picker_alpha_flags );

						menu_widgets::color( "secondary color##chud hud secondary color", &GET_VARIABLE( g_variables.m_chud_hud_secondary, c_color ),
						                   color_picker_alpha_flags );

						menu_widgets::slider_float( "hud scale", &GET_VARIABLE( g_variables.m_chud_hud_scale, float ), 50.f, 150.f, "%.0f%%" );

						menu_widgets::slider_float( "hud padding", &GET_VARIABLE( g_variables.m_chud_hud_padding, float ), 0.f, 120.f, "%.0f" );

						menu_widgets::checkbox( "background blur", &GET_VARIABLE( g_variables.m_chud_hud_blur, bool ) );
						if ( ImGui::IsItemHovered( ) )
							ImGui::SetTooltip( "lower background alpha to see it" );

						menu_widgets::checkbox( "watermark background", &GET_VARIABLE( g_variables.m_chud_hud_watermark_bg, bool ) );

						menu_widgets::checkbox( "spectator list", &GET_VARIABLE( g_variables.m_chud_hud_spectators, bool ) );

						if ( GET_VARIABLE( g_variables.m_chud_hud_spectators, bool ) ) {
<<<<<<< HEAD
=======
							menu_widgets::checkbox( "spectator avatars##chud",
							                 &GET_VARIABLE( g_variables.m_chud_hud_spectator_avatars, bool ) );
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

							menu_widgets::slider_int( "spectator max width##chud",
							                  &GET_VARIABLE( g_variables.m_chud_hud_spectator_max_width, int ), 60, 600, "%d px" );
						}

						menu_widgets::color( "background color##chud hud bg color", &GET_VARIABLE( g_variables.m_chud_hud_bg, c_color ),
						                   color_picker_alpha_flags );

						menu_widgets::checkbox( "dropshadow", &GET_VARIABLE( g_variables.m_chud_hud_shadow, bool ) );

						if ( GET_VARIABLE( g_variables.m_chud_hud_shadow, bool ) ) {
							menu_widgets::slider_float( "shadow blur", &GET_VARIABLE( g_variables.m_chud_hud_shadow_blur, float ), 0.f, 32.f,
							                    "%.0f" );
							menu_widgets::slider_float( "shadow offset x", &GET_VARIABLE( g_variables.m_chud_hud_shadow_x, float ), -20.f, 20.f,
							                    "%.0f" );
							menu_widgets::slider_float( "shadow offset y", &GET_VARIABLE( g_variables.m_chud_hud_shadow_y, float ), -20.f, 20.f,
							                    "%.0f" );

							menu_widgets::slider_float( "shadow spread (bars)", &GET_VARIABLE( g_variables.m_chud_hud_shadow_spread, float ), 0.f,
							                    20.f, "%.0f" );

							menu_widgets::color( "shadow color##chud hud shadow color", &GET_VARIABLE( g_variables.m_chud_hud_shadow_color, c_color ),
							                   color_picker_alpha_flags );
						}
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "minecraft hud", &GET_VARIABLE( g_variables.m_mc_hud, bool ) );

			if ( GET_VARIABLE( g_variables.m_mc_hud, bool ) ) {
				ImGui::OptionPopup(
					"minecraft hud settings",
					[ & ]( ) {
						menu_widgets::checkbox( "minecraft crosshair", &GET_VARIABLE( g_variables.m_mc_hud_crosshair, bool ) );

						int& gui_scale = GET_VARIABLE( g_variables.m_mc_hud_gui_scale, int );
						menu_widgets::slider_int( "gui scale##mc hud", &gui_scale, 0, 6, gui_scale == 0 ? "auto" : "%d" );
					},
					ImVec2( 220.f, -1.f ) );
			}

<<<<<<< HEAD
=======
			menu_widgets::checkbox( "call of duty 4 hud", &GET_VARIABLE( g_variables.m_cod4_hud, bool ) );

			if ( GET_VARIABLE( g_variables.m_cod4_hud, bool ) ) {
				ImGui::OptionPopup(
					"call of duty 4 hud settings",
					[ & ]( ) {
						if ( !ImGui::BeginTable( "##cod4 columns", 2, ImGuiTableFlags_SizingStretchSame ) )
							return;
						ImGui::TableNextColumn( );
						ImGui::Label( "hardpoint key" );
						menu_widgets::keybind( "hardpoint key##cod4", &GET_VARIABLE( g_variables.m_cod4_hud_hardpoint_key, key_bind_t ), false );

						ImGui::TableNextColumn( );
						n_cod4_hud::draw_options( );
						ImGui::EndTable( );
					},
					ImVec2( 440.f, -1.f ) );
			}

			menu_widgets::checkbox( "urban terror hud", &GET_VARIABLE( g_variables.m_urt_hud, bool ) );

			if ( GET_VARIABLE( g_variables.m_urt_hud, bool ) ) {
				ImGui::OptionPopup(
					"urban terror hud settings",
					[ & ]( ) {
						ImGui::Label( "minimap toggle key" );
						menu_widgets::keybind( "minimap toggle key##urt", &GET_VARIABLE( g_variables.m_urt_hud_map_key, key_bind_t ), false );

						n_urt_hud::draw_options( );
					},
					ImVec2( 640.f, -1.f ) );
			}

			menu_widgets::checkbox( "gta san andreas hud", &GET_VARIABLE( g_variables.m_gta_hud, bool ) );

			if ( GET_VARIABLE( g_variables.m_gta_hud, bool ) ) {
				ImGui::OptionPopup(
					"gta san andreas hud settings",
					[ & ]( ) {
						// sa radar = 180 m on foot; 39.37 u/m is true scale (almost the whole map), lower = closer
						menu_widgets::slider_float( "radar units per metre##gta", &GET_VARIABLE( g_variables.m_gta_hud_radar_units, float ), 4.f, 39.37f, "%.1f",
						                    ImGuiSliderFlags_AlwaysClamp );

						n_gta_hud::draw_options( );
					},
					ImVec2( 220.f, -1.f ) );
			}

>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
			if ( ImGui::Button( "force hud update", ImVec2( -1.f, 15.f ) ) ) {
				g_scaleform.m_should_force_reload = true;
				g_scaleform.m_should_force_update = true;
				g_chud.m_should_force_update      = true;
			}

#ifdef _DEBUG

			static int ctx_panel = 0;
			static char buffer[ 1024 * 16 ];
			ImGui::InputText( "panorama script text", buffer, IM_ARRAYSIZE( buffer ) );

			menu_widgets::combo( "context panel##panel", &ctx_panel, "CSGOHud\0CSGOMainMenu\0" );

			if ( ImGui::Button( "run panorama script", ImVec2( -1.f, 15.f ) ) )
				g_scaleform.m_uiengine->run_script( ctx_panel == 0 ? g_scaleform.m_hud_panel : g_scaleform.m_menu_panel, buffer,
				                                    ctx_panel == 0 ? "panorama/layout/hud/hud.xml" : "panorama/layout/mainmenu.xml", 8, 10,
				                                    false, false );

#endif
		}
		menu_group_end( );

		menu_columns_end( );
		break;
	}

	}
}
