#include "menu_internal.h"
#include "particle_shapes.h"

#include <cfloat>

void n_menu::impl_t::tab_movement( )
{
	switch ( this->m_subtab ) {
	case 0: {
		menu_columns_begin( );

		const auto leg_surf_knobs = [ & ]( const char* id, float& fov, int& ticks ) {
			ImGui::PushID( id );
			menu_widgets::checkbox( "use duck pose", &GET_VARIABLE( g_variables.m_mv_leg_surf_duck_pose, bool ) );
			menu_widgets::checkbox( "acceleration", &GET_VARIABLE( g_variables.m_mv_leg_surf_accel, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_leg_surf_accel, bool ) )
				menu_widgets::checkbox( "legit acceleration", &GET_VARIABLE( g_variables.m_mv_leg_surf_accel_legit, bool ) );
			menu_widgets::slider_float( "assist max fov", &fov, 0.f, 90.f, fov <= 0.f ? "off" : "%.0f deg", ImGuiSliderFlags_AlwaysClamp );
			menu_widgets::slider_int( "assist max ticks", &ticks, 0, 64, ticks <= 0 ? "off" : "%d", ImGuiSliderFlags_AlwaysClamp );
			ImGui::PopID( );
		};

		if ( menu_group_begin( "movement" ) ) {
			menu_widgets::checkbox( "bunny hop", &GET_VARIABLE( g_variables.m_mv_bhop, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_bhop, bool ) ) {
				ImGui::OptionPopup(
					"bunny hop settings",
					[ & ]( ) {
						menu_widgets::checkbox( "legit bhop##mvbhoplegit", &GET_VARIABLE( g_variables.m_mv_bhop_legit, bool ) );
						menu_widgets::checkbox( "duck slow landings##mvbhoplandduck", &GET_VARIABLE( g_variables.m_mv_bhop_landing_duck, bool ) );
<<<<<<< HEAD
					}, ImVec2( 220.f, -1.f )
			)
=======
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

			menu_widgets::checkbox( "delay hop", &GET_VARIABLE( g_variables.m_mv_delay_hop, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_delay_hop, bool ) ) {
				ImGui::OptionPopup(
					"delay hop settings",
					[ & ]( ) {
						ImGui::Label( "delay hop keybind" );
						menu_widgets::keybind( "delay hop key", &GET_VARIABLE( g_variables.m_mv_delay_hop_key, key_bind_t ) );
						menu_widgets::slider_int( "ticks to wait##mvdhticks", &GET_VARIABLE( g_variables.m_mv_delay_hop_ticks, int ), 1, 8, "%d", ImGuiSliderFlags_AlwaysClamp );
<<<<<<< HEAD
					}, ImVec2( 220.f, -1.f )
			)
=======
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

			menu_widgets::checkbox( "edge jump", &GET_VARIABLE( g_variables.m_mv_edge_jump, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_edge_jump, bool ) ) {
				ImGui::OptionPopup(
					"edge jump settings",
					[ & ]( ) {
						ImGui::Label( "edge jump keybind" );
						menu_widgets::keybind( "edge jump key", &GET_VARIABLE( g_variables.m_mv_edge_jump_key, key_bind_t ) );
						menu_widgets::checkbox( "on ladders##mvejladder", &GET_VARIABLE( g_variables.m_mv_edge_jump_ladder, bool ) );
<<<<<<< HEAD
					}, ImVec2( 220.f, -1.f )
			)
=======
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

			menu_widgets::checkbox( "long jump", &GET_VARIABLE( g_variables.m_mv_long_jump, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_long_jump, bool ) ) {
				ImGui::OptionPopup(
					"long jump settings",
					[ & ]( ) {
						ImGui::Label( "long jump keybind" );
						menu_widgets::keybind( "long jump key", &GET_VARIABLE( g_variables.m_mv_long_jump_key, key_bind_t ) );
						menu_widgets::checkbox( "edge jump##mvljej", &GET_VARIABLE( g_variables.m_mv_long_jump_edge_jump, bool ) );
						if ( GET_VARIABLE( g_variables.m_mv_long_jump_edge_jump, bool ) )
							menu_widgets::checkbox( "on ladders##mvljejladder", &GET_VARIABLE( g_variables.m_mv_long_jump_edge_jump_ladder, bool ) );
<<<<<<< HEAD
					}, ImVec2( 220.f, -1.f )
			)
=======
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

			menu_widgets::checkbox( "mini jump", &GET_VARIABLE( g_variables.m_mv_mini_jump, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_mini_jump, bool ) ) {
				ImGui::OptionPopup(
					"mini jump settings",
					[ & ]( ) {
						ImGui::Label( "mini jump keybind" );
						menu_widgets::keybind( "mini jump key", &GET_VARIABLE( g_variables.m_mv_mini_jump_key, key_bind_t ) );
						menu_widgets::checkbox( "edge jump##mvmjej", &GET_VARIABLE( g_variables.m_mv_mini_jump_edge_jump, bool ) );
						menu_widgets::checkbox( "hold crouch##mvmjduck", &GET_VARIABLE( g_variables.m_mv_mini_jump_hold_duck, bool ) );
<<<<<<< HEAD
					}, ImVec2( 220.f, -1.f )
			)
=======
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

			menu_widgets::checkbox( "jump bug", &GET_VARIABLE( g_variables.m_mv_jump_bug, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_jump_bug, bool ) ) {
				ImGui::OptionPopup(
					"jump bug settings",
					[ & ]( ) {
						ImGui::Label( "jump bug keybind" );
						menu_widgets::keybind( "jump bug key", &GET_VARIABLE( g_variables.m_mv_jump_bug_key, key_bind_t ) );
						menu_widgets::checkbox( "standing##mvjbstand", &GET_VARIABLE( g_variables.m_mv_jump_bug_standing, bool ) );
						menu_widgets::checkbox( "crouching##mvjbcrouch", &GET_VARIABLE( g_variables.m_mv_jump_bug_crouching, bool ) );
<<<<<<< HEAD
					}, ImVec2( 220.f, -1.f )
			)
=======
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

			menu_widgets::checkbox( "crouch bug", &GET_VARIABLE( g_variables.m_mv_crouch_bug, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_crouch_bug, bool ) ) {
				ImGui::OptionPopup(
					"crouch bug settings",
					[ & ]( ) {
						ImGui::Label( "crouch bug keybind" );
						menu_widgets::keybind( "crouch bug key", &GET_VARIABLE( g_variables.m_mv_crouch_bug_key, key_bind_t ) );
						menu_widgets::checkbox( "standing##mvcbstand", &GET_VARIABLE( g_variables.m_mv_crouch_bug_standing, bool ) );
						menu_widgets::checkbox( "crouching##mvcbcrouch", &GET_VARIABLE( g_variables.m_mv_crouch_bug_crouching, bool ) );
<<<<<<< HEAD
					}, ImVec2( 220.f, -1.f )
			)




			/* air strafe: always on, always advanced, fully directional */
			ImGui::Label( "air strafe keybind" );
			menu_widgets::keybind( "air strafe key", &GET_VARIABLE( g_variables.m_mv_air_strafe_key, key_bind_t ) );
			menu_widgets::checkbox( "sub tick strafer##mvasquant", &GET_VARIABLE( g_variables.m_mv_strafe_quantized, bool ) );
=======
					},
					ImVec2( 220.f, -1.f ) );
			}


			menu_widgets::checkbox( "auto duck", &GET_VARIABLE( g_variables.m_mv_auto_duck, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_auto_duck, bool ) ) {
				ImGui::OptionPopup(
					"auto duck settings",
					[ & ]( ) {
						ImGui::Label( "auto duck keybind" );
						menu_widgets::keybind( "auto duck key", &GET_VARIABLE( g_variables.m_mv_auto_duck_key, key_bind_t ) );
						menu_widgets::slider_int( "ticks##mvautoduck", &GET_VARIABLE( g_variables.m_mv_auto_duck_ticks, int ), 1, 32, "%d", ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "air strafe", &GET_VARIABLE( g_variables.m_mv_air_strafe, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_air_strafe, bool ) ) {
				ImGui::OptionPopup(
					"air strafe settings",
					[ & ]( ) {
						ImGui::Label( "air strafe keybind" );
						menu_widgets::keybind( "air strafe key", &GET_VARIABLE( g_variables.m_mv_air_strafe_key, key_bind_t ) );
						menu_widgets::checkbox( "sub tick strafer##mvasquant", &GET_VARIABLE( g_variables.m_mv_strafe_quantized, bool ) );
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492


			menu_widgets::checkbox( "no ladder regrab", &GET_VARIABLE( g_variables.m_mv_no_ladder_regrab, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_no_ladder_regrab, bool ) ) {
				ImGui::OptionPopup(
					"no ladder regrab settings",
<<<<<<< HEAD
					[ & ]( ) { menu_widgets::checkbox( "ignore held keys##mvnlrheld", &GET_VARIABLE( g_variables.m_mv_no_ladder_regrab_ignore_held, bool ) ); 
					}, ImVec2( 220.f, -1.f )
			)
=======
					[ & ]( ) { menu_widgets::checkbox( "ignore held keys##mvnlrheld", &GET_VARIABLE( g_variables.m_mv_no_ladder_regrab_ignore_held, bool ) ); },
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492



			menu_widgets::checkbox( "instant descent", &GET_VARIABLE( g_variables.m_mv_instant_descent, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_instant_descent, bool ) ) {
				ImGui::OptionPopup(
					"instant descent settings",
					[ & ]( ) {
						ImGui::Label( "instant descent keybind" );
						menu_widgets::keybind( "instant descent key", &GET_VARIABLE( g_variables.m_mv_instant_descent_key, key_bind_t ) );
<<<<<<< HEAD
					}, ImVec2( 220.f, -1.f )
			)
=======
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

			menu_widgets::checkbox( "auto fireman", &GET_VARIABLE( g_variables.m_mv_fireman, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_fireman, bool ) ) {
				ImGui::OptionPopup(
					"auto fireman settings",
					[ & ]( ) {
						ImGui::Label( "fireman keybind" );
						menu_widgets::keybind( "fireman key", &GET_VARIABLE( g_variables.m_mv_fireman_key, key_bind_t ) );
						menu_widgets::checkbox( "move to ladder##mvfrapproach", &GET_VARIABLE( g_variables.m_mv_fireman_approach, bool ) );
						menu_widgets::checkbox( "sides only##mvfrsides", &GET_VARIABLE( g_variables.m_mv_fireman_sides_only, bool ) );
						if ( GET_VARIABLE( g_variables.m_mv_fireman_sides_only, bool ) ) {
							ImGui::Label( "side keybind" );
							menu_widgets::keybind( "fireman side key", &GET_VARIABLE( g_variables.m_mv_fireman_side_key, key_bind_t ) );
						}
						menu_widgets::checkbox( "diagnostics##mvfrdiag", &GET_VARIABLE( g_variables.m_mv_fireman_diagnostics, bool ) );
<<<<<<< HEAD
					}, ImVec2( 220.f, -1.f )
			)
=======
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

			menu_widgets::checkbox( "edge bug", &GET_VARIABLE( g_variables.m_mv_edge_bug, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_edge_bug, bool ) ) {
				ImGui::OptionPopup(
					"edge bug settings",
					[ & ]( ) {
						ImGui::Label( "edgebug keybind" );
						menu_widgets::keybind( "edge bug key", &GET_VARIABLE( g_variables.m_mv_edge_bug_key, key_bind_t ) );
						/* standing -> standing ebs only, holding duck -> ducked ebs only */
						if ( menu_widgets::checkbox( "current stance only##ebcurstance", &GET_VARIABLE( g_variables.m_mv_edge_bug_cur_stance, bool ) ) &&
						     GET_VARIABLE( g_variables.m_mv_edge_bug_cur_stance, bool ) )
							GET_VARIABLE( g_variables.m_mv_edge_bug_dont_unduck, bool ) = false;
						/* standing -> both, holding duck -> ducked ebs only, never released */
						if ( menu_widgets::checkbox( "dont unduck##ebdontunduck", &GET_VARIABLE( g_variables.m_mv_edge_bug_dont_unduck, bool ) ) &&
						     GET_VARIABLE( g_variables.m_mv_edge_bug_dont_unduck, bool ) )
							GET_VARIABLE( g_variables.m_mv_edge_bug_cur_stance, bool ) = false;
						const float eb_predict_cap = 4.f;
						menu_widgets::slider_float( "edge bug predict time", &GET_VARIABLE( g_variables.m_mv_edge_bug_predict_time, float ), 0.02f, eb_predict_cap, "%.2f s" );
						/* none picked = both */
						if ( !GET_VARIABLE( g_variables.m_mv_edge_bug_cur_stance, bool ) && !GET_VARIABLE( g_variables.m_mv_edge_bug_dont_unduck, bool ) )
<<<<<<< HEAD
							menu_widgets::multiselect( "stance##ebtypes", GET_VARIABLE( g_variables.m_mv_edge_bug_types, std::vector< bool > ), { "ducked", "standing" ,
=======
							menu_widgets::multiselect( "stance##ebtypes", GET_VARIABLE( g_variables.m_mv_edge_bug_types, std::vector< bool > ), { "ducked", "standing" },
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
							                   GET_VARIABLE( g_variables.m_mv_edge_bug_types, std::vector< bool > ).size( ) );

						menu_widgets::checkbox( "autostrafe to edge", &GET_VARIABLE( g_variables.m_mv_edge_bug_autostrafe_to_edge, bool ) );
						if ( GET_VARIABLE( g_variables.m_mv_edge_bug_autostrafe_to_edge, bool ) ) {
							/* cone on the PATH, not the push: max bend off the starting course; lips outside it are never picked. 180 = unclamped */
							menu_widgets::slider_float( "max path bend##ebstrafemax", &GET_VARIABLE( g_variables.m_mv_edge_bug_autostrafe_max_angle, float ), 0.f, 180.f,
							                    "%.0f deg" );
							/* bisect a sideways push between a run that lands on the lip and one that misses it */
							menu_widgets::checkbox( "lip refine##ebrefine", &GET_VARIABLE( g_variables.m_mv_edge_bug_lip_refine, bool ) );
							if ( GET_VARIABLE( g_variables.m_mv_edge_bug_lip_refine, bool ) )
<<<<<<< HEAD
								menu_widgets::slider_int( "refine steps##ebrefsteps", &GET_VARIABLE( g_variables.m_mv_edge_bug_refine_steps, int ), 1, 64 );
						/* path bend and ebanat shapes: always enabled */
						}
						/* duck timing and full window: always enabled */
						/* capped wall-clock allowance: 1x ~= 1.25 ms, max ~= 1.9 ms at 64 tick */
						menu_widgets::slider_float( "search effort##ebeffort", &GET_VARIABLE( g_variables.m_mv_edge_bug_search_effort, float ), 0.25f, 3.0f, "%.2fx" );
						/* search from takeoff, not only once falling: more cmds searched per jump, eb may own the keys from the jump on */
						menu_widgets::checkbox( "delta strafe EB##ebdelta", &GET_VARIABLE( g_variables.m_mv_edge_bug_delta_strafe, bool ) );
						if ( GET_VARIABLE( g_variables.m_mv_edge_bug_delta_strafe, bool ) )
			menu_widgets::slider_float( "follow speed##ebdelta", &GET_VARIABLE( g_variables.m_mv_edge_bug_delta_speed, float ), 30.f, 1440.f, "%.0f deg/s" );
			}
=======
								menu_widgets::slider_int( "refine steps##ebrefsteps", &GET_VARIABLE( g_variables.m_mv_edge_bug_refine_steps, int ), 1, 12 );
							menu_widgets::checkbox( "path bend##ebbend", &GET_VARIABLE( g_variables.m_mv_edge_bug_path_bend, bool ) );
							menu_widgets::checkbox( "ebanat shapes##ebshapes", &GET_VARIABLE( g_variables.m_mv_edge_bug_ebanat_shapes, bool ) );
						}
						menu_widgets::checkbox( "duck timing##ebducktiming", &GET_VARIABLE( g_variables.m_mv_edge_bug_duck_timing, bool ) );
						if ( GET_VARIABLE( g_variables.m_mv_edge_bug_duck_timing, bool ) )
							menu_widgets::checkbox( "full window##ebfullwin", &GET_VARIABLE( g_variables.m_mv_edge_bug_full_window, bool ) );
						/* capped wall-clock allowance: 1x ~= 1.25 ms, max ~= 1.9 ms at 64 tick */
						menu_widgets::slider_float( "search effort##ebeffort", &GET_VARIABLE( g_variables.m_mv_edge_bug_search_effort, float ), 0.25f, 1.5f, "%.2fx" );
						/* search from takeoff, not only once falling: more cmds searched per jump, eb may own the keys from the jump on */
						menu_widgets::checkbox( "search while rising##ebrising", &GET_VARIABLE( g_variables.m_mv_edge_bug_search_rising, bool ) );
						menu_widgets::checkbox( "delta strafe EB##ebdelta", &GET_VARIABLE( g_variables.m_mv_edge_bug_delta_strafe, bool ) );
						if ( GET_VARIABLE( g_variables.m_mv_edge_bug_delta_strafe, bool ) )
							menu_widgets::slider_float( "follow speed##ebdelta", &GET_VARIABLE( g_variables.m_mv_edge_bug_delta_speed, float ), 30.f, 1440.f, "%.0f deg/s" );

						menu_widgets::checkbox( "mouse steer##ebsteer",  &GET_VARIABLE( g_variables.m_mv_edge_bug_mouse_steer, bool ) );
						if ( GET_VARIABLE( g_variables.m_mv_edge_bug_mouse_steer, bool ) ) {
							menu_widgets::slider_int( "paths##ebpaths", &GET_VARIABLE( g_variables.m_mv_edge_bug_paths, int ), 1, 8 );
							menu_widgets::checkbox( "prevent changing stance##ebkeepst", &GET_VARIABLE( g_variables.m_mv_edge_bug_steer_keep_stance, bool ) );
						}

						menu_widgets::checkbox( "lock mouse on find", &GET_VARIABLE( g_variables.m_mv_edge_bug_mouse_lock, bool ) );
						if ( GET_VARIABLE( g_variables.m_mv_edge_bug_mouse_lock, bool ) ) {
							menu_widgets::combo( "lock type##eblocktype", &GET_VARIABLE( g_variables.m_mv_edge_bug_mouse_lock_type, int ), "smooth\0full\0" );
							menu_widgets::slider_float( "lock strength##eblockstr", &GET_VARIABLE( g_variables.m_mv_edge_bug_mouse_lock_strength, float ), 0.f, 100.f,
							                    "%.0f%%" );
						}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

						menu_widgets::combo( "detection sound##ebsound", &GET_VARIABLE( g_variables.m_mv_edge_bug_sound, int ),
						              "none\0arena switch\0button\0money\0beep\0custom\0" );
						if ( GET_VARIABLE( g_variables.m_mv_edge_bug_sound, int ) == 5 )
							sound_file_combo( "sound file##ebsndpath", GET_VARIABLE( g_variables.m_mv_edge_bug_sound_file, std::string ) );
						if ( GET_VARIABLE( g_variables.m_mv_edge_bug_sound, int ) > 0 )
							menu_widgets::slider_float( "sound volume##ebsndvol", &GET_VARIABLE( g_variables.m_mv_edge_bug_sound_volume, float ), 0.f, 2.f, "%.2f" );

<<<<<<< HEAD
						menu_widgets::combo( "detection mode##ebdetectmode", &GET_VARIABLE( g_variables.m_mv_edge_bug_detection_mode, int ), "normal\0enhanced\0ebanat\0hybrid\0" );
					}, ImVec2( 220.f, -1.f )
			)
=======
						menu_widgets::combo( "detection mode##ebdetectmode", &GET_VARIABLE( g_variables.m_mv_edge_bug_detection_mode, int ), "normal\0enhanced\0ebanat\0" );
						menu_widgets::checkbox( "allow dirty detections##mvebdirty", &GET_VARIABLE( g_variables.m_mv_edge_bug_dirty_detections, bool ) );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "edgebug visualize", &GET_VARIABLE( g_variables.m_mv_edge_bug_visualize, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_edge_bug_visualize, bool ) ) {
				ImGui::OptionPopup(
					"edgebug visualize settings",
					[ & ]( ) {
						menu_widgets::color( "outline color##ebvizcolor", &GET_VARIABLE( g_variables.m_mv_edge_bug_visualize_color, c_color ), color_picker_alpha_flags );
						menu_widgets::slider_float( "visualize thickness##ebvizthick", &GET_VARIABLE( g_variables.m_mv_edge_bug_visualize_thickness, float ), 0.5f, 10.f,
						                    "%.1f" );
						menu_widgets::combo( "pad shape##ebvizshape", &GET_VARIABLE( g_variables.m_mv_edge_bug_visualize_shape, int ), "square\0circle\0" );
						menu_widgets::combo( "pad fill##ebvizfill", &GET_VARIABLE( g_variables.m_mv_edge_bug_visualize_fill, int ), "outline\0filled\0filled + outline\0" );
						if ( GET_VARIABLE( g_variables.m_mv_edge_bug_visualize_fill, int ) != 0 ) {
							menu_widgets::color( "pad color##ebvizpadcolor", &GET_VARIABLE( g_variables.m_mv_edge_bug_visualize_pad_color, c_color ),
							                   color_picker_alpha_flags );
							menu_widgets::slider_float( "fill opacity##ebvizfilla", &GET_VARIABLE( g_variables.m_mv_edge_bug_visualize_fill_alpha, float ), 0.05f, 1.f,
							                    "%.2f" );
						}
						menu_widgets::slider_float( "pad size##ebvizsize", &GET_VARIABLE( g_variables.m_mv_edge_bug_visualize_size, float ), 4.f, 64.f, "%.0f" );
						menu_widgets::checkbox( "project onto geometry", &GET_VARIABLE( g_variables.m_mv_edge_bug_visualize_projected, bool ) );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "edge bug flash", &GET_VARIABLE( g_variables.m_mv_edge_bug_flash, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_edge_bug_flash, bool ) ) {
				ImGui::OptionPopup(
					"edge bug flash settings",
					[ & ]( ) {
						menu_widgets::color( "flash color##mvebflash", &GET_VARIABLE( g_variables.m_mv_edge_bug_flash_color, c_color ),
						                   color_picker_alpha_flags );
						menu_widgets::slider_int( "flash duration##mvebflashdur", &GET_VARIABLE( g_variables.m_mv_edge_bug_flash_duration, int ), 50, 1500,
						                  "%d ms", ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

			/* edge skip: walk off / bug on a lip, strafe back + air duck onto it. own key, never while holding duck */
			menu_widgets::checkbox( "edge skip", &GET_VARIABLE( g_variables.m_mv_edge_skip, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_edge_skip, bool ) ) {
				ImGui::OptionPopup(
					"edge skip settings",
					[ & ]( ) {
						ImGui::Label( "edge skip keybind" );
						menu_widgets::keybind( "edge skip key", &GET_VARIABLE( g_variables.m_mv_edge_skip_key, key_bind_t ) );
						menu_widgets::checkbox( "use edgebug settings##esuseeb", &GET_VARIABLE( g_variables.m_mv_edge_skip_use_eb, bool ) );
						if ( GET_VARIABLE( g_variables.m_mv_edge_skip_use_eb, bool ) )
							return;
						menu_widgets::slider_float( "predict time##esptime", &GET_VARIABLE( g_variables.m_mv_edge_skip_predict_time, float ), 0.02f, 2.f, "%.2f s" );
						menu_widgets::slider_float( "max path bend##esbend", &GET_VARIABLE( g_variables.m_mv_edge_skip_max_angle, float ), 0.f, 180.f, "%.0f deg" );
						menu_widgets::slider_int( "search amount##essearch", &GET_VARIABLE( g_variables.m_mv_edge_skip_search_amount, int ), 1, 4 );

						menu_widgets::checkbox( "lock mouse on find##eslock", &GET_VARIABLE( g_variables.m_mv_edge_skip_mouse_lock, bool ) );
						if ( GET_VARIABLE( g_variables.m_mv_edge_skip_mouse_lock, bool ) ) {
							menu_widgets::combo( "lock type##eslocktype", &GET_VARIABLE( g_variables.m_mv_edge_skip_mouse_lock_type, int ), "smooth\0full\0" );
							menu_widgets::slider_float( "lock strength##eslockstr", &GET_VARIABLE( g_variables.m_mv_edge_skip_mouse_lock_strength, float ), 0.f,
							                    100.f, "%.0f%%" );
						}

						menu_widgets::combo( "detection sound##essound", &GET_VARIABLE( g_variables.m_mv_edge_skip_sound, int ),
						              "none\0arena switch\0button\0money\0beep\0custom\0" );
						if ( GET_VARIABLE( g_variables.m_mv_edge_skip_sound, int ) == 5 )
							sound_file_combo( "sound file##essndpath", GET_VARIABLE( g_variables.m_mv_edge_skip_sound_file, std::string ) );
						if ( GET_VARIABLE( g_variables.m_mv_edge_skip_sound, int ) > 0 )
							menu_widgets::slider_float( "sound volume##essndvol", &GET_VARIABLE( g_variables.m_mv_edge_skip_sound_volume, float ), 0.f, 2.f, "%.2f" );

						menu_widgets::checkbox( "visualize##esviz", &GET_VARIABLE( g_variables.m_mv_edge_skip_visualize, bool ) );
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

			menu_widgets::checkbox( "pixel surf", &GET_VARIABLE( g_variables.m_mv_pixel_surf, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_pixel_surf, bool ) ) {
				ImGui::OptionPopup(
					"pixel surf settings",
					[ & ]( ) {
						ImGui::Label( "pixel surf keybind" );
						menu_widgets::keybind( "pixel surf key", &GET_VARIABLE( g_variables.m_mv_pixel_surf_key, key_bind_t ) );
<<<<<<< HEAD
							leg_surf_knobs( "mvpsleg", GET_VARIABLE( g_variables.m_mv_leg_surf_assist_fov, float ), GET_VARIABLE( g_variables.m_mv_leg_surf_assist_ticks, int ) );
=======
						menu_widgets::checkbox( "advanced search##psadvanced", &GET_VARIABLE( g_variables.m_mv_pixel_surf_advanced, bool ) );
						if ( ImGui::IsItemHovered( ) )
							ImGui::SetTooltip( "Pixel Surf rides the tiny ledge contact where the player hull catches between a wall and its top edge. Advanced search tests more nearby ledges and candidate air-acceleration directions with the game's movement on a trial player, then reapplies the chosen move. It can use more CPU while the Pixel Surf key is held." );
						leg_surf_knobs( "mvpsleg", GET_VARIABLE( g_variables.m_mv_leg_surf_assist_fov, float ), GET_VARIABLE( g_variables.m_mv_leg_surf_assist_ticks, int ) );
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
						menu_widgets::combo( "detection sound##pssound", &GET_VARIABLE( g_variables.m_mv_pixel_surf_sound, int ),
						              "none\0arena switch\0button\0money\0beep\0custom\0" );
						if ( GET_VARIABLE( g_variables.m_mv_pixel_surf_sound, int ) == 5 )
							sound_file_combo( "sound file##pssndpath", GET_VARIABLE( g_variables.m_mv_pixel_surf_sound_file, std::string ) );
						if ( GET_VARIABLE( g_variables.m_mv_pixel_surf_sound, int ) > 0 )
							menu_widgets::slider_float( "sound volume##pssndvol", &GET_VARIABLE( g_variables.m_mv_pixel_surf_sound_volume, float ), 0.f, 2.f, "%.2f" );
<<<<<<< HEAD
						leg_surf_knobs( "ps_tb", GET_VARIABLE( g_variables.m_mv_texture_bug_assist_fov, float ), GET_VARIABLE( g_variables.m_mv_texture_bug_assist_ticks, int ) );
					}, ImVec2( 220.f, -1.f )
			)
=======
						menu_widgets::checkbox( "texturebug assist##ps_tb", &GET_VARIABLE( g_variables.m_mv_texture_bug, bool ) );
						if ( GET_VARIABLE( g_variables.m_mv_texture_bug, bool ) ) {
							leg_surf_knobs( "ps_tb", GET_VARIABLE( g_variables.m_mv_texture_bug_assist_fov, float ), GET_VARIABLE( g_variables.m_mv_texture_bug_assist_ticks, int ) );
						menu_widgets::combo( "texturebug sound##ps_tbsound", &GET_VARIABLE( g_variables.m_mv_texture_bug_sound, int ),
							              "none\0arena switch\0button\0money\0beep\0custom\0" );
							if ( GET_VARIABLE( g_variables.m_mv_texture_bug_sound, int ) == 5 )
								sound_file_combo( "sound file##ps_tbsndpath", GET_VARIABLE( g_variables.m_mv_texture_bug_sound_file, std::string ) );
							if ( GET_VARIABLE( g_variables.m_mv_texture_bug_sound, int ) > 0 )
								menu_widgets::slider_float( "texturebug volume##ps_tbsndvol", &GET_VARIABLE( g_variables.m_mv_texture_bug_sound_volume, float ), 0.f, 2.f, "%.2f" );
						}
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492


			menu_widgets::checkbox( "head surf", &GET_VARIABLE( g_variables.m_mv_head_surf, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_head_surf, bool ) ) {
				ImGui::OptionPopup(
					"head surf settings",
					[ & ]( ) {
						ImGui::Label( "head surf keybind" );
						menu_widgets::keybind( "head surf key", &GET_VARIABLE( g_variables.m_mv_head_surf_key, key_bind_t ) );
<<<<<<< HEAD
						menu_widgets::checkbox( "reverse##mvhsreverse", &GET_VARIABLE( g_variables.m_mv_head_surf_reverse, bool ) );
						menu_widgets::checkbox( "show surfs##mvhssurfs", &GET_VARIABLE( g_variables.m_mv_head_surf_show_surfs, bool ) );
=======
						menu_widgets::checkbox( "reverse & brake##mvhsbrake", &GET_VARIABLE( g_variables.m_mv_head_surf_reverse_brake, bool ) );
						menu_widgets::checkbox( "use duck pose##mvhsduck", &GET_VARIABLE( g_variables.m_mv_head_surf_duck_pose, bool ) );
						menu_widgets::checkbox( "advanced head surf##mvhsadv", &GET_VARIABLE( g_variables.m_mv_head_surf_advanced, bool ) );
						if ( GET_VARIABLE( g_variables.m_mv_head_surf_advanced, bool ) )
							menu_widgets::slider_float( "cpu allowance##mvhsadvms", &GET_VARIABLE( g_variables.m_mv_head_surf_advanced_ms, float ), 1.f, 50.f, "%.1f ms" );
						menu_widgets::checkbox( "visualise##mvhsviz", &GET_VARIABLE( g_variables.m_mv_head_surf_visualise, bool ) );
						menu_widgets::checkbox( "lines##mvhslines", &GET_VARIABLE( g_variables.m_mv_head_surf_lines, bool ) );
						menu_widgets::checkbox( "simple visuals##mvhssimple", &GET_VARIABLE( g_variables.m_mv_head_surf_simple, bool ) );
						if ( GET_VARIABLE( g_variables.m_mv_head_surf_lines, bool ) )
							menu_widgets::slider_int( "render distance##mvhsdist", &GET_VARIABLE( g_variables.m_mv_head_surf_distance, int ), 100, 2000, "%d u",
							                  ImGuiSliderFlags_AlwaysClamp );
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
						menu_widgets::combo( "detection sound##hssound", &GET_VARIABLE( g_variables.m_mv_head_surf_sound, int ),
						              "none\0arena switch\0button\0money\0beep\0custom\0" );
						if ( GET_VARIABLE( g_variables.m_mv_head_surf_sound, int ) == 5 )
							sound_file_combo( "sound file##hssndpath", GET_VARIABLE( g_variables.m_mv_head_surf_sound_file, std::string ) );
						if ( GET_VARIABLE( g_variables.m_mv_head_surf_sound, int ) > 0 )
							menu_widgets::slider_float( "sound volume##hssndvol", &GET_VARIABLE( g_variables.m_mv_head_surf_sound_volume, float ), 0.f, 2.f, "%.2f" );
<<<<<<< HEAD
					}, ImVec2( 220.f, -1.f )
			)
=======
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

			menu_widgets::checkbox( "rise bug", &GET_VARIABLE( g_variables.m_mv_rise_bug, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_rise_bug, bool ) ) {
				ImGui::OptionPopup(
					"rise bug settings",
					[ & ]( ) {
						ImGui::Label( "rise bug keybind" );
						menu_widgets::keybind( "rise bug key", &GET_VARIABLE( g_variables.m_mv_rise_bug_key, key_bind_t ) );
<<<<<<< HEAD
						menu_widgets::checkbox( "show surfs##mvrbshow", &GET_VARIABLE( g_variables.m_mv_rise_bug_show_surfs, bool ) );
					}, ImVec2( 220.f, -1.f )
			)

			menu_widgets::checkbox( "leg bounce", &GET_VARIABLE( g_variables.m_mv_leg_bounce, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_leg_bounce, bool ) ) {
				ImGui::OptionPopup(
					"leg bounce settings",
					[ & ]( ) {
						ImGui::Label( "leg bounce keybind" );
						menu_widgets::keybind( "leg bounce key", &GET_VARIABLE( g_variables.m_mv_leg_bounce_key, key_bind_t ) );
=======
						menu_widgets::checkbox( "visualise##mvrbviz", &GET_VARIABLE( g_variables.m_mv_rise_bug_visualise, bool ) );
						menu_widgets::checkbox( "simple visuals##mvrbsimple", &GET_VARIABLE( g_variables.m_mv_rise_bug_simple, bool ) );
						auto& min_length = GET_VARIABLE( g_variables.m_mv_rise_bug_min_length, int );
						menu_widgets::slider_int( "minimum length##mvrbmin", &min_length, 0, 500, min_length <= 0 ? "any" : "%d u", ImGuiSliderFlags_AlwaysClamp );
						if ( GET_VARIABLE( g_variables.m_mv_rise_bug_visualise, bool ) )
							menu_widgets::slider_int( "render distance##mvrbdist", &GET_VARIABLE( g_variables.m_mv_rise_bug_distance, int ), 100, 2000, "%d u",
							                  ImGuiSliderFlags_AlwaysClamp );
					},
					ImVec2( 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "bounce", &GET_VARIABLE( g_variables.m_mv_bounce, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_bounce, bool ) ) {
				ImGui::OptionPopup(
					"bounce settings",
					[ & ]( ) {
						ImGui::Label( "bounce keybind" );
						menu_widgets::keybind( "bounce key", &GET_VARIABLE( g_variables.m_mv_bounce_key, key_bind_t ) );
						menu_widgets::checkbox( "leg bounce##mvbnleg", &GET_VARIABLE( g_variables.m_mv_bounce_leg, bool ) );
						menu_widgets::checkbox( "head bounce##mvbnhead", &GET_VARIABLE( g_variables.m_mv_bounce_head, bool ) );
						menu_widgets::checkbox( "use duck pose##mvbnduck", &GET_VARIABLE( g_variables.m_mv_bounce_duck_pose, bool ) );
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
						auto& fov = GET_VARIABLE( g_variables.m_mv_bounce_assist_fov, float );
						menu_widgets::slider_float( "assist max fov##mvbnfov", &fov, 0.f, 90.f, fov <= 0.f ? "off" : "%.0f deg", ImGuiSliderFlags_AlwaysClamp );
						auto& ticks = GET_VARIABLE( g_variables.m_mv_bounce_assist_ticks, int );
						menu_widgets::slider_int( "assist max ticks##mvbnticks", &ticks, 0, 64, ticks <= 0 ? "off" : "%d", ImGuiSliderFlags_AlwaysClamp );
<<<<<<< HEAD
					}, ImVec2( 220.f, -1.f )
			)

			menu_widgets::checkbox( "head bounce", &GET_VARIABLE( g_variables.m_mv_head_bounce, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_head_bounce, bool ) ) {
				ImGui::OptionPopup(
					"head bounce settings",
					[ & ]( ) {
						ImGui::Label( "head bounce keybind" );
						menu_widgets::keybind( "head bounce key", &GET_VARIABLE( g_variables.m_mv_head_bounce_key, key_bind_t ) );
					}, ImVec2( 220.f, -1.f )
			)
=======
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

		}
		menu_group_end( );

		menu_columns_next( );

		if ( menu_group_begin( "other" ) ) {
			menu_widgets::checkbox( "high ping buffer", &GET_VARIABLE( g_variables.m_mv_net_buffer, bool ) );


			menu_widgets::checkbox( "snap tap", &GET_VARIABLE( g_variables.m_mv_snap_tap, bool ) );

			menu_widgets::checkbox( "blockbot", &GET_VARIABLE( g_variables.m_mv_blockbot, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_blockbot, bool ) ) {
				ImGui::OptionPopup(
					"blockbot settings",
					[ & ]( ) {
						ImGui::Label( "blockbot keybind" );
						menu_widgets::keybind( "blockbot key", &GET_VARIABLE( g_variables.m_mv_blockbot_key, key_bind_t ) );
<<<<<<< HEAD
					}, ImVec2( 220.f, -1.f )
			)
=======
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

			menu_widgets::checkbox( "quick stop", &GET_VARIABLE( g_variables.m_mv_quick_stop, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_quick_stop, bool ) ) {
				ImGui::OptionPopup(
					"quick stop settings",
<<<<<<< HEAD
					[ & ]( ) { menu_widgets::checkbox( "on land##mvqsland", &GET_VARIABLE( g_variables.m_mv_quick_stop_on_land, bool ) ); 
					}, ImVec2( 220.f, -1.f )
			)
=======
					[ & ]( ) { menu_widgets::checkbox( "on land##mvqsland", &GET_VARIABLE( g_variables.m_mv_quick_stop_on_land, bool ) ); },
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

			menu_widgets::checkbox( "edge stop", &GET_VARIABLE( g_variables.m_mv_edge_stop, bool ) );
			if ( GET_VARIABLE( g_variables.m_mv_edge_stop, bool ) ) {
				ImGui::OptionPopup(
					"edge stop settings",
					[ & ]( ) {
						ImGui::Label( "edge stop keybind" );
						menu_widgets::keybind( "edge stop key", &GET_VARIABLE( g_variables.m_mv_edge_stop_key, key_bind_t ) );
<<<<<<< HEAD
					}, ImVec2( 220.f, -1.f )
			)
=======
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492



			menu_widgets::checkbox( "jumpstats", &GET_VARIABLE( g_variables.m_jump_stats, bool ) );
			if ( GET_VARIABLE( g_variables.m_jump_stats, bool ) ) {
				ImGui::OptionPopup(
					"jumpstats settings",
					[ & ]( ) {
						menu_widgets::checkbox( "show fails##jumpstats", &GET_VARIABLE( g_variables.m_jump_stats_show_fails, bool ) );
<<<<<<< HEAD
					}, ImVec2( 220.f, -1.f )
			)
=======
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

		}
		menu_group_end( );

		menu_columns_end( );
		break;
	}
	case 1: {
		menu_columns_begin( );

		if ( menu_group_begin( "indicators" ) ) {
			menu_widgets::checkbox( "velocity indicator", &GET_VARIABLE( g_variables.m_velocity_indicator, bool ) );
			if ( GET_VARIABLE( g_variables.m_velocity_indicator, bool ) ) {
				ImGui::OptionPopup(
					"velocity indicator settings",
					[ & ]( ) {
						menu_widgets::combo( "style##velocity indicator style", &GET_VARIABLE( g_variables.m_velocity_indicator_style, int ),
						              k_indicator_style_names );

						if ( const int st = GET_VARIABLE( g_variables.m_velocity_indicator_style, int ); st == indicator_style_smooth || st == indicator_style_kamibebra ) {
							menu_widgets::combo( "comes from##velocity indicator", &GET_VARIABLE( g_variables.m_velocity_indicator_smooth_origin, int ),
							              k_smooth_origin_names );
							/* kamibebra auto = fades in place, no direction */
							if ( const int o = GET_VARIABLE( g_variables.m_velocity_indicator_smooth_origin, int );
							     o != smooth_origin_center && ( st == indicator_style_smooth || o != smooth_origin_auto ) ) {
								menu_widgets::checkbox( "drive by##velocity indicator", &GET_VARIABLE( g_variables.m_velocity_indicator_smooth_drive_by, bool ) );
								/* random = pre speed rolls its own angle in +-max each show */
								menu_widgets::checkbox( "random angle##velocity indicator", &GET_VARIABLE( g_variables.m_velocity_indicator_smooth_random_angle, bool ) );
								if ( GET_VARIABLE( g_variables.m_velocity_indicator_smooth_random_angle, bool ) )
									menu_widgets::slider_float( "max angle##velocity indicator", &GET_VARIABLE( g_variables.m_velocity_indicator_smooth_angle, float ), 0.f,
									                    90.f, "%.0f deg", ImGuiSliderFlags_AlwaysClamp );
								else
									menu_widgets::slider_float( "angle##velocity indicator", &GET_VARIABLE( g_variables.m_velocity_indicator_smooth_angle, float ), -90.f,
									                    90.f, "%.0f deg", ImGuiSliderFlags_AlwaysClamp );
							}
						}

						if ( GET_VARIABLE( g_variables.m_velocity_indicator_style, int ) == indicator_style_kamidere )
							menu_widgets::color( "kami shadow color##velocity indicator", &GET_VARIABLE( g_variables.m_indicator_kami_shadow_color, c_color ),
							                   color_picker_alpha_flags );

						if ( GET_VARIABLE( g_variables.m_velocity_indicator_custom_color, bool ) ) {
							menu_widgets::color( "velocity colors##velocity indicator color 1",
						                       &GET_VARIABLE( g_variables.m_velocity_indicator_color1, c_color ), color_picker_alpha_flags );

							ImGui::SameLine( );
							menu_widgets::color( "##velocity indicator color 2", &GET_VARIABLE( g_variables.m_velocity_indicator_color2, c_color ),
						                       color_picker_alpha_flags, 1 );
						} else {
							menu_widgets::color( "velocity colors##velocity indicator color 3",
						                       &GET_VARIABLE( g_variables.m_velocity_indicator_color3, c_color ), color_picker_alpha_flags );

							ImGui::SameLine( );
							menu_widgets::color( "##velocity indicator color 4", &GET_VARIABLE( g_variables.m_velocity_indicator_color4, c_color ),
						                       color_picker_alpha_flags, 1 );

							ImGui::SameLine( );
							menu_widgets::color( "##velocity indicator color 5", &GET_VARIABLE( g_variables.m_velocity_indicator_color5, c_color ),
						                       color_picker_alpha_flags, 2 );
						}

						menu_widgets::checkbox( "show pre speed##velocity indicator",
					                     &GET_VARIABLE( g_variables.m_velocity_indicator_show_pre_speed, bool ) );
						if ( GET_VARIABLE( g_variables.m_velocity_indicator_show_pre_speed, bool ) ) {
							menu_widgets::combo( "pre speed position##velocity indicator", &GET_VARIABLE( g_variables.m_velocity_indicator_pre_layout, int ),
							              k_pre_layout_names );
							menu_widgets::slider_float( "pre speed scale##velocity indicator", &GET_VARIABLE( g_variables.m_velocity_indicator_pre_scale, float ), 0.25f,
							                    2.f, "%.2fx" );
							if ( GET_VARIABLE( g_variables.m_velocity_indicator_pre_layout, int ) == pre_layout_right )
								menu_widgets::combo( "pre speed align##velocity indicator", &GET_VARIABLE( g_variables.m_velocity_indicator_pre_align, int ),
								              k_pre_align_names );
						}

						menu_widgets::checkbox( "fade alpha##velocity indicator", &GET_VARIABLE( g_variables.m_velocity_indicator_fade_alpha, bool ) );

						menu_widgets::checkbox( "custom color##velocity indicator",
					                     &GET_VARIABLE( g_variables.m_velocity_indicator_custom_color, bool ) );

						menu_widgets::checkbox( "shadow##velocity indicator", &GET_VARIABLE( g_variables.m_velocity_indicator_shadow, bool ) );
						if ( GET_VARIABLE( g_variables.m_velocity_indicator_shadow, bool ) ) {
							menu_widgets::slider_float( "shadow blur##velocity indicator", &GET_VARIABLE( g_variables.m_velocity_indicator_shadow_blur, float ), 0.f,
							                    20.f, "%.1f" );
							if ( GET_VARIABLE( g_variables.m_velocity_indicator_style, int ) != indicator_style_kamidere )
								menu_widgets::color( "shadow color##velocity indicator", &GET_VARIABLE( g_variables.m_velocity_indicator_shadow_color, c_color ),
								                   color_picker_alpha_flags );
							menu_widgets::slider_int( "shadow x##velocity indicator", &GET_VARIABLE( g_variables.m_velocity_indicator_shadow_x, int ), -10, 10, "%d px" );
							menu_widgets::slider_int( "shadow y##velocity indicator", &GET_VARIABLE( g_variables.m_velocity_indicator_shadow_y, int ), -10, 10, "%d px" );
						}

						menu_widgets::checkbox( "outline##velocity indicator", &GET_VARIABLE( g_variables.m_velocity_indicator_outline, bool ) );
						if ( GET_VARIABLE( g_variables.m_velocity_indicator_outline, bool ) ) {
							menu_widgets::color( "outline color##velocity indicator", &GET_VARIABLE( g_variables.m_velocity_indicator_outline_color, c_color ),
							                   color_picker_alpha_flags );
							menu_widgets::slider_int( "outline thickness##velocity indicator", &GET_VARIABLE( g_variables.m_velocity_indicator_outline_px, int ), 1, 5,
							                  "%d px" );
						}

						menu_widgets::slider_float( "scale##velocity indicator", &GET_VARIABLE( g_variables.m_velocity_indicator_scale, float ), k_indicator_scale_min, 3.f, "%.2fx" );

						menu_widgets::slider_int( "position##velocity indicator", &GET_VARIABLE( g_variables.m_velocity_indicator_padding, int ), 30,
					                      g_ctx.m_height );
<<<<<<< HEAD
					}, ImVec2( 220.f, -1.f )
			)
=======
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

			menu_widgets::checkbox( "stamina indicator", &GET_VARIABLE( g_variables.m_stamina_indicator, bool ) );
			if ( GET_VARIABLE( g_variables.m_stamina_indicator, bool ) ) {
				ImGui::OptionPopup(
					"stamina indicator settings",
					[ & ]( ) {
						menu_widgets::combo( "style##stamina indicator style", &GET_VARIABLE( g_variables.m_stamina_indicator_style, int ),
						              k_indicator_style_names );

						if ( const int st = GET_VARIABLE( g_variables.m_stamina_indicator_style, int ); st == indicator_style_smooth || st == indicator_style_kamibebra ) {
							menu_widgets::combo( "comes from##stamina indicator", &GET_VARIABLE( g_variables.m_stamina_indicator_smooth_origin, int ),
							              k_smooth_origin_names );
							if ( const int o = GET_VARIABLE( g_variables.m_stamina_indicator_smooth_origin, int );
							     o != smooth_origin_center && ( st == indicator_style_smooth || o != smooth_origin_auto ) ) {
								menu_widgets::checkbox( "drive by##stamina indicator", &GET_VARIABLE( g_variables.m_stamina_indicator_smooth_drive_by, bool ) );
								menu_widgets::slider_float( "angle##stamina indicator", &GET_VARIABLE( g_variables.m_stamina_indicator_smooth_angle, float ), -90.f, 90.f,
								                    "%.0f deg", ImGuiSliderFlags_AlwaysClamp );
							}
						}

						if ( GET_VARIABLE( g_variables.m_stamina_indicator_style, int ) == indicator_style_kamidere )
							menu_widgets::color( "kami shadow color##stamina indicator", &GET_VARIABLE( g_variables.m_indicator_kami_shadow_color, c_color ),
							                   color_picker_alpha_flags );

						menu_widgets::color( "stamina colors##stamina indicator color 1",
					                       &GET_VARIABLE( g_variables.m_stamina_indicator_color1, c_color ), color_picker_alpha_flags );

						ImGui::SameLine( );
						menu_widgets::color( "##stamina indicator color 2", &GET_VARIABLE( g_variables.m_stamina_indicator_color2, c_color ),
					                       color_picker_alpha_flags, 1 );

						menu_widgets::checkbox( "show pre speed##stamina indicator",
					                     &GET_VARIABLE( g_variables.m_stamina_indicator_show_pre_speed, bool ) );
						if ( GET_VARIABLE( g_variables.m_stamina_indicator_show_pre_speed, bool ) ) {
							menu_widgets::combo( "pre speed position##stamina indicator", &GET_VARIABLE( g_variables.m_stamina_indicator_pre_layout, int ),
							              k_pre_layout_names );
							menu_widgets::slider_float( "pre speed scale##stamina indicator", &GET_VARIABLE( g_variables.m_stamina_indicator_pre_scale, float ), 0.25f,
							                    2.f, "%.2fx" );
							if ( GET_VARIABLE( g_variables.m_stamina_indicator_pre_layout, int ) == pre_layout_right )
								menu_widgets::combo( "pre speed align##stamina indicator", &GET_VARIABLE( g_variables.m_stamina_indicator_pre_align, int ),
								              k_pre_align_names );
						}

						menu_widgets::checkbox( "fade alpha##stamina indicator", &GET_VARIABLE( g_variables.m_stamina_indicator_fade_alpha, bool ) );

						menu_widgets::checkbox( "shadow##stamina indicator", &GET_VARIABLE( g_variables.m_stamina_indicator_shadow, bool ) );
						if ( GET_VARIABLE( g_variables.m_stamina_indicator_shadow, bool ) ) {
							menu_widgets::slider_float( "shadow blur##stamina indicator", &GET_VARIABLE( g_variables.m_stamina_indicator_shadow_blur, float ), 0.f,
							                    20.f, "%.1f" );
							if ( GET_VARIABLE( g_variables.m_stamina_indicator_style, int ) != indicator_style_kamidere )
								menu_widgets::color( "shadow color##stamina indicator", &GET_VARIABLE( g_variables.m_stamina_indicator_shadow_color, c_color ),
								                   color_picker_alpha_flags );
							menu_widgets::slider_int( "shadow x##stamina indicator", &GET_VARIABLE( g_variables.m_stamina_indicator_shadow_x, int ), -10, 10, "%d px" );
							menu_widgets::slider_int( "shadow y##stamina indicator", &GET_VARIABLE( g_variables.m_stamina_indicator_shadow_y, int ), -10, 10, "%d px" );
						}

						menu_widgets::checkbox( "outline##stamina indicator", &GET_VARIABLE( g_variables.m_stamina_indicator_outline, bool ) );
						if ( GET_VARIABLE( g_variables.m_stamina_indicator_outline, bool ) ) {
							menu_widgets::color( "outline color##stamina indicator", &GET_VARIABLE( g_variables.m_stamina_indicator_outline_color, c_color ),
							                   color_picker_alpha_flags );
							menu_widgets::slider_int( "outline thickness##stamina indicator", &GET_VARIABLE( g_variables.m_stamina_indicator_outline_px, int ), 1, 5,
							                  "%d px" );
						}

						menu_widgets::slider_float( "scale##stamina indicator", &GET_VARIABLE( g_variables.m_stamina_indicator_scale, float ), k_indicator_scale_min, 3.f, "%.2fx" );

						menu_widgets::slider_int( "position##stamina indicator", &GET_VARIABLE( g_variables.m_stamina_indicator_padding, int ), 30,
					                      g_ctx.m_height );
<<<<<<< HEAD
					}, ImVec2( 220.f, -1.f )
			)
=======
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

			menu_widgets::checkbox( "velocity graph", &GET_VARIABLE( g_variables.m_velocity_graph, bool ) );
			if ( GET_VARIABLE( g_variables.m_velocity_graph, bool ) ) {
				ImGui::OptionPopup(
					"velocity graph settings",
					[ & ]( ) {
						menu_widgets::color( "line color##velocity graph", &GET_VARIABLE( g_variables.m_velocity_graph_color, c_color ), color_picker_alpha_flags );
						menu_widgets::slider_float( "thickness##velocity graph", &GET_VARIABLE( g_variables.m_velocity_graph_thickness, float ), 0.5f, 6.f, "%.1f" );
						menu_widgets::slider_int( "smoothing##velocity graph", &GET_VARIABLE( g_variables.m_velocity_graph_smooth, int ), 0, 32,
						                  GET_VARIABLE( g_variables.m_velocity_graph_smooth, int ) <= 0 ? "off" : "%d ticks" );

						menu_widgets::checkbox( "gain colors##velocity graph", &GET_VARIABLE( g_variables.m_velocity_graph_gain_colors, bool ) );
						if ( GET_VARIABLE( g_variables.m_velocity_graph_gain_colors, bool ) ) {
							menu_widgets::color( "gain / loss##velocity graph gain", &GET_VARIABLE( g_variables.m_velocity_graph_color_gain, c_color ),
							                   color_picker_alpha_flags );
							ImGui::SameLine( );
							menu_widgets::color( "##velocity graph loss", &GET_VARIABLE( g_variables.m_velocity_graph_color_loss, c_color ), color_picker_alpha_flags,
							                   1 );
						}

						menu_widgets::checkbox( "fill##velocity graph", &GET_VARIABLE( g_variables.m_velocity_graph_fill, bool ) );
						if ( GET_VARIABLE( g_variables.m_velocity_graph_fill, bool ) ) {
							menu_widgets::color( "fill color##velocity graph", &GET_VARIABLE( g_variables.m_velocity_graph_fill_color, c_color ),
							                   color_picker_alpha_flags );
							menu_widgets::checkbox( "height gradient##velocity graph", &GET_VARIABLE( g_variables.m_velocity_graph_fill_height, bool ) );
						}

						menu_widgets::checkbox( "fade sides##velocity graph", &GET_VARIABLE( g_variables.m_velocity_graph_fade_sides, bool ) );
						if ( GET_VARIABLE( g_variables.m_velocity_graph_fade_sides, bool ) )
							menu_widgets::slider_float( "fade width##velocity graph", &GET_VARIABLE( g_variables.m_velocity_graph_fade, float ), 0.01f, 0.5f, "%.2f" );

						menu_widgets::checkbox( "jump speeds##velocity graph", &GET_VARIABLE( g_variables.m_velocity_graph_jump_speeds, bool ) );
						if ( GET_VARIABLE( g_variables.m_velocity_graph_jump_speeds, bool ) ) {
							menu_widgets::color( "text color##velocity graph", &GET_VARIABLE( g_variables.m_velocity_graph_text_color, c_color ),
							                   color_picker_alpha_flags );
							menu_widgets::checkbox( "text shadow##velocity graph", &GET_VARIABLE( g_variables.m_velocity_graph_text_shadow, bool ) );
							menu_widgets::slider_float( "text scale##velocity graph", &GET_VARIABLE( g_variables.m_velocity_graph_text_scale, float ), k_indicator_scale_min,
							                    3.f, "%.2fx" );
						}

						menu_widgets::slider_int( "length##velocity graph", &GET_VARIABLE( g_variables.m_velocity_graph_length, int ), 16, 1024 );
						menu_widgets::slider_float( "max speed##velocity graph", &GET_VARIABLE( g_variables.m_velocity_graph_max, float ), 0.f, 1000.f,
						                    GET_VARIABLE( g_variables.m_velocity_graph_max, float ) <= 0.f ? "auto" : "%.0f" );
						menu_widgets::slider_int( "width##velocity graph", &GET_VARIABLE( g_variables.m_velocity_graph_width, int ), 50, g_ctx.m_width );
						menu_widgets::slider_int( "height##velocity graph", &GET_VARIABLE( g_variables.m_velocity_graph_height, int ), 10, 400 );
						menu_widgets::slider_int( "offset x##velocity graph", &GET_VARIABLE( g_variables.m_velocity_graph_offset_x, int ), -g_ctx.m_width / 2,
						                  g_ctx.m_width / 2 );
						menu_widgets::slider_int( "position##velocity graph", &GET_VARIABLE( g_variables.m_velocity_graph_position, int ), 0, g_ctx.m_height );
<<<<<<< HEAD
					}, ImVec2( 220.f, -1.f )
			)
=======
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

			menu_widgets::checkbox( "jump units indicator", &GET_VARIABLE( g_variables.m_units_indicator, bool ) );
			if ( GET_VARIABLE( g_variables.m_units_indicator, bool ) ) {
				ImGui::OptionPopup(
					"jump units settings",
					[ & ]( ) {
						menu_widgets::combo( "style##units indicator style", &GET_VARIABLE( g_variables.m_units_indicator_style, int ), k_indicator_style_names );

						if ( const int st = GET_VARIABLE( g_variables.m_units_indicator_style, int ); st == indicator_style_smooth || st == indicator_style_kamibebra ) {
							menu_widgets::combo( "comes from##units indicator", &GET_VARIABLE( g_variables.m_units_indicator_smooth_origin, int ), k_smooth_origin_names );
							if ( const int o = GET_VARIABLE( g_variables.m_units_indicator_smooth_origin, int );
							     o != smooth_origin_center && ( st == indicator_style_smooth || o != smooth_origin_auto ) ) {
								menu_widgets::checkbox( "drive by##units indicator", &GET_VARIABLE( g_variables.m_units_indicator_smooth_drive_by, bool ) );
								menu_widgets::checkbox( "random angle##units indicator", &GET_VARIABLE( g_variables.m_units_indicator_smooth_random_angle, bool ) );
								if ( GET_VARIABLE( g_variables.m_units_indicator_smooth_random_angle, bool ) )
									menu_widgets::slider_float( "max angle##units indicator", &GET_VARIABLE( g_variables.m_units_indicator_smooth_angle, float ), 0.f, 90.f,
									                    "%.0f deg", ImGuiSliderFlags_AlwaysClamp );
								else
									menu_widgets::slider_float( "angle##units indicator", &GET_VARIABLE( g_variables.m_units_indicator_smooth_angle, float ), -90.f, 90.f,
									                    "%.0f deg", ImGuiSliderFlags_AlwaysClamp );
							}
						}

						if ( GET_VARIABLE( g_variables.m_units_indicator_style, int ) == indicator_style_kamidere )
							menu_widgets::color( "kami shadow color##units indicator", &GET_VARIABLE( g_variables.m_indicator_kami_shadow_color, c_color ),
							                   color_picker_alpha_flags );

						menu_widgets::checkbox( "include vertical##units indicator", &GET_VARIABLE( g_variables.m_units_indicator_vertical, bool ) );
						menu_widgets::color( "color##units indicator", &GET_VARIABLE( g_variables.m_units_indicator_color, c_color ), color_picker_alpha_flags );
						menu_widgets::checkbox( "shadow##units indicator", &GET_VARIABLE( g_variables.m_units_indicator_shadow, bool ) );
						if ( GET_VARIABLE( g_variables.m_units_indicator_shadow, bool ) ) {
							menu_widgets::slider_float( "shadow blur##units indicator", &GET_VARIABLE( g_variables.m_units_indicator_shadow_blur, float ), 0.f, 20.f, "%.1f" );
							if ( GET_VARIABLE( g_variables.m_units_indicator_style, int ) != indicator_style_kamidere )
								menu_widgets::color( "shadow color##units indicator", &GET_VARIABLE( g_variables.m_units_indicator_shadow_color, c_color ),
								                   color_picker_alpha_flags );
							menu_widgets::slider_int( "shadow x##units indicator", &GET_VARIABLE( g_variables.m_units_indicator_shadow_x, int ), -10, 10, "%d px" );
							menu_widgets::slider_int( "shadow y##units indicator", &GET_VARIABLE( g_variables.m_units_indicator_shadow_y, int ), -10, 10, "%d px" );
						}

						menu_widgets::checkbox( "outline##units indicator", &GET_VARIABLE( g_variables.m_units_indicator_outline, bool ) );
						if ( GET_VARIABLE( g_variables.m_units_indicator_outline, bool ) ) {
							menu_widgets::color( "outline color##units indicator", &GET_VARIABLE( g_variables.m_units_indicator_outline_color, c_color ),
							                   color_picker_alpha_flags );
							menu_widgets::slider_int( "outline thickness##units indicator", &GET_VARIABLE( g_variables.m_units_indicator_outline_px, int ), 1, 5, "%d px" );
						}
						menu_widgets::slider_float( "stay time##units indicator", &GET_VARIABLE( g_variables.m_units_indicator_stay, float ), 0.5f, 10.f, "%.1f s" );
						menu_widgets::slider_float( "scale##units indicator", &GET_VARIABLE( g_variables.m_units_indicator_scale, float ), k_indicator_scale_min, 3.f, "%.2fx" );
						menu_widgets::slider_int( "position##units indicator", &GET_VARIABLE( g_variables.m_units_indicator_padding, int ), 0, g_ctx.m_height );
<<<<<<< HEAD
					}, ImVec2( 220.f, -1.f )
			)
=======
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

			menu_widgets::checkbox( "shot stamina indicator", &GET_VARIABLE( g_variables.m_shot_stamina_indicator, bool ) );
			if ( GET_VARIABLE( g_variables.m_shot_stamina_indicator, bool ) ) {
				ImGui::OptionPopup(
					"shot stamina settings",
					[ & ]( ) {
						menu_widgets::combo( "style##shot stamina style", &GET_VARIABLE( g_variables.m_shot_stamina_indicator_style, int ), k_indicator_style_names );

						if ( GET_VARIABLE( g_variables.m_shot_stamina_indicator_style, int ) == indicator_style_smooth ) {
							menu_widgets::combo( "comes from##shot stamina", &GET_VARIABLE( g_variables.m_shot_stamina_indicator_smooth_origin, int ), k_smooth_origin_names );
							if ( GET_VARIABLE( g_variables.m_shot_stamina_indicator_smooth_origin, int ) != smooth_origin_center ) {
								menu_widgets::checkbox( "drive by##shot stamina", &GET_VARIABLE( g_variables.m_shot_stamina_indicator_smooth_drive_by, bool ) );
								menu_widgets::slider_float( "angle##shot stamina", &GET_VARIABLE( g_variables.m_shot_stamina_indicator_smooth_angle, float ), -90.f, 90.f, "%.0f deg",
								                    ImGuiSliderFlags_AlwaysClamp );
							}
						}

						if ( GET_VARIABLE( g_variables.m_shot_stamina_indicator_style, int ) == indicator_style_kamidere )
							menu_widgets::color( "kami shadow color##shot stamina", &GET_VARIABLE( g_variables.m_indicator_kami_shadow_color, c_color ),
							                   color_picker_alpha_flags );

						menu_widgets::combo( "gradient##shot stamina", &GET_VARIABLE( g_variables.m_shot_stamina_indicator_gradient, int ), k_shot_stamina_gradient_names );
						const bool grad = GET_VARIABLE( g_variables.m_shot_stamina_indicator_gradient, int ) != 0;
						menu_widgets::color( grad ? "start color##shot stamina" : "color##shot stamina", &GET_VARIABLE( g_variables.m_shot_stamina_indicator_color, c_color ),
						                   color_picker_alpha_flags );
						if ( grad )
							menu_widgets::color( "end color##shot stamina", &GET_VARIABLE( g_variables.m_shot_stamina_indicator_color2, c_color ), color_picker_alpha_flags );
						menu_widgets::color( "background##shot stamina", &GET_VARIABLE( g_variables.m_shot_stamina_indicator_bg_color, c_color ), color_picker_alpha_flags );
						menu_widgets::checkbox( "shadow##shot stamina", &GET_VARIABLE( g_variables.m_shot_stamina_indicator_shadow, bool ) );
						if ( GET_VARIABLE( g_variables.m_shot_stamina_indicator_shadow, bool ) ) {
							menu_widgets::slider_float( "shadow blur##shot stamina", &GET_VARIABLE( g_variables.m_shot_stamina_indicator_shadow_blur, float ), 0.f, 20.f, "%.1f" );
							if ( GET_VARIABLE( g_variables.m_shot_stamina_indicator_style, int ) != indicator_style_kamidere )
								menu_widgets::color( "shadow color##shot stamina", &GET_VARIABLE( g_variables.m_shot_stamina_indicator_shadow_color, c_color ),
								                   color_picker_alpha_flags );
							menu_widgets::slider_int( "shadow x##shot stamina", &GET_VARIABLE( g_variables.m_shot_stamina_indicator_shadow_x, int ), -10, 10, "%d px" );
							menu_widgets::slider_int( "shadow y##shot stamina", &GET_VARIABLE( g_variables.m_shot_stamina_indicator_shadow_y, int ), -10, 10, "%d px" );
						}

						menu_widgets::checkbox( "outline##shot stamina", &GET_VARIABLE( g_variables.m_shot_stamina_indicator_outline, bool ) );
						if ( GET_VARIABLE( g_variables.m_shot_stamina_indicator_outline, bool ) ) {
							menu_widgets::color( "outline color##shot stamina", &GET_VARIABLE( g_variables.m_shot_stamina_indicator_outline_color, c_color ),
							                   color_picker_alpha_flags );
							menu_widgets::slider_int( "outline thickness##shot stamina", &GET_VARIABLE( g_variables.m_shot_stamina_indicator_outline_px, int ), 1, 5, "%d px" );
						}
						menu_widgets::slider_int( "width##shot stamina", &GET_VARIABLE( g_variables.m_shot_stamina_indicator_width, int ), 10, 600, "%d px" );
						menu_widgets::slider_int( "height##shot stamina", &GET_VARIABLE( g_variables.m_shot_stamina_indicator_height, int ), 1, 40, "%d px" );
						menu_widgets::slider_int( "rounding##shot stamina", &GET_VARIABLE( g_variables.m_shot_stamina_indicator_rounding, int ), 0, 20,
						                  GET_VARIABLE( g_variables.m_shot_stamina_indicator_rounding, int ) == 0 ? "auto" : "%d px" );
						menu_widgets::slider_int( "position##shot stamina", &GET_VARIABLE( g_variables.m_shot_stamina_indicator_padding, int ), 0, g_ctx.m_height );
<<<<<<< HEAD
					}, ImVec2( 220.f, -1.f )
			)
=======
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492

			menu_widgets::checkbox( "keybind indicators", &GET_VARIABLE( g_variables.m_key_indicators_enable, bool ) );
			if ( GET_VARIABLE( g_variables.m_key_indicators_enable, bool ) ) {
				const bool label_column = GET_VARIABLE( g_variables.m_key_indicators_custom_labels, bool );
				ImGui::OptionPopup(
					"keybind indicator settings",
					[ & ]( ) {
						/* Establish both stretch columns and the first row before drawing; the popup has auto-sized content. */
						if ( label_column ) {
							if ( !ImGui::BeginTable( "##keybind indicator columns", 2, ImGuiTableFlags_SizingStretchSame ) )
								return;
							ImGui::TableSetupColumn( "settings", ImGuiTableColumnFlags_WidthStretch, 1.15f );
							ImGui::TableSetupColumn( "labels", ImGuiTableColumnFlags_WidthStretch, 0.85f );
							ImGui::TableNextRow( );
							ImGui::TableSetColumnIndex( 0 );
						}

						menu_widgets::combo( "style##keybind indicator style", &GET_VARIABLE( g_variables.m_key_indicators_style, int ),
						              k_indicator_style_names );

						if ( const int st = GET_VARIABLE( g_variables.m_key_indicators_style, int ); st == indicator_style_smooth || st == indicator_style_kamibebra ) {
							menu_widgets::combo( "comes from##keybind indicators", &GET_VARIABLE( g_variables.m_key_indicators_smooth_origin, int ),
							              k_smooth_origin_names );
							if ( GET_VARIABLE( g_variables.m_key_indicators_smooth_origin, int ) != smooth_origin_center ) {
								menu_widgets::checkbox( "drive by##keybind indicators", &GET_VARIABLE( g_variables.m_key_indicators_smooth_drive_by, bool ) );
								/* random = each tag rolls its own angle in +-max on turn on */
								menu_widgets::checkbox( "random angle##keybind indicators", &GET_VARIABLE( g_variables.m_key_indicators_smooth_random_angle, bool ) );
								if ( GET_VARIABLE( g_variables.m_key_indicators_smooth_random_angle, bool ) )
									menu_widgets::slider_float( "max angle##keybind indicators", &GET_VARIABLE( g_variables.m_key_indicators_smooth_angle, float ), 0.f,
									                    90.f, "%.0f deg", ImGuiSliderFlags_AlwaysClamp );
								else
									menu_widgets::slider_float( "angle##keybind indicators", &GET_VARIABLE( g_variables.m_key_indicators_smooth_angle, float ), -90.f,
									                    90.f, "%.0f deg", ImGuiSliderFlags_AlwaysClamp );
							}
						}

						if ( GET_VARIABLE( g_variables.m_key_indicators_style, int ) == indicator_style_static )
							menu_widgets::slider_float( "fade in##keybind indicators", &GET_VARIABLE( g_variables.m_key_indicators_static_fade, float ), 0.f, 1.f,
							                    "%.2f s" );

						if ( GET_VARIABLE( g_variables.m_key_indicators_style, int ) == indicator_style_kamidere )
							menu_widgets::color( "kami shadow color##keybind indicator", &GET_VARIABLE( g_variables.m_indicator_kami_shadow_color, c_color ),
							                   color_picker_alpha_flags );

						const bool kamibebra_keys = GET_VARIABLE( g_variables.m_key_indicators_style, int ) == indicator_style_kamibebra;
						if ( kamibebra_keys )
							menu_widgets::color( "detect accent##keybind indicator", &GET_VARIABLE( g_variables.m_indicator_kamibebra_accent, c_color ),
							                   color_picker_alpha_flags );

						menu_widgets::color( "keybind colors##keybind color", &GET_VARIABLE( g_variables.m_key_color, c_color ),
					                       color_picker_alpha_flags );

						ImGui::SameLine( );
						menu_widgets::color( "##keybind success color", &GET_VARIABLE( g_variables.m_key_color_success, c_color ),
					                       color_picker_alpha_flags, 1 );

						menu_widgets::color( "in prediction color##keybind predict color", &GET_VARIABLE( g_variables.m_key_color_predict, c_color ),
						                   color_picker_alpha_flags );

						menu_widgets::checkbox( "horizontal layout", &GET_VARIABLE( g_variables.m_key_indicators_horizontal, bool ) );

						menu_widgets::slider_int( "spacing##keybind indicators", &GET_VARIABLE( g_variables.m_key_indicators_spacing, int ), -10, 40, "%d px" );

						menu_widgets::checkbox( "shadow##keybind indicators", &GET_VARIABLE( g_variables.m_key_indicators_shadow, bool ) );
						if ( GET_VARIABLE( g_variables.m_key_indicators_shadow, bool ) ) {
							menu_widgets::slider_float( "shadow blur##keybind indicators", &GET_VARIABLE( g_variables.m_key_indicators_shadow_blur, float ), 0.f, 20.f,
							                    "%.1f" );

							if ( GET_VARIABLE( g_variables.m_key_indicators_style, int ) != indicator_style_kamidere )
								menu_widgets::color( "shadow color##keybind indicators", &GET_VARIABLE( g_variables.m_key_indicators_shadow_color, c_color ),
								                   color_picker_alpha_flags );

							menu_widgets::checkbox( "detect on shadow", &GET_VARIABLE( g_variables.m_key_indicators_shadow_detect, bool ) );
							menu_widgets::slider_int( "shadow x##keybind indicators", &GET_VARIABLE( g_variables.m_key_indicators_shadow_x, int ), -10, 10, "%d px" );
							menu_widgets::slider_int( "shadow y##keybind indicators", &GET_VARIABLE( g_variables.m_key_indicators_shadow_y, int ), -10, 10, "%d px" );
						}

						menu_widgets::checkbox( "outline##keybind indicators", &GET_VARIABLE( g_variables.m_key_indicators_outline, bool ) );
						if ( GET_VARIABLE( g_variables.m_key_indicators_outline, bool ) ) {
							menu_widgets::color( "outline color##keybind indicators", &GET_VARIABLE( g_variables.m_key_indicators_outline_color, c_color ),
							                   color_picker_alpha_flags );
							menu_widgets::slider_int( "outline thickness##keybind indicators", &GET_VARIABLE( g_variables.m_key_indicators_outline_px, int ), 1, 5,
							                  "%d px" );
						}

						menu_widgets::slider_float( "scale##keybind indicators", &GET_VARIABLE( g_variables.m_key_indicators_scale, float ), k_indicator_scale_min, 3.f, "%.2fx" );

						menu_widgets::checkbox( "detection particles", &GET_VARIABLE( g_variables.m_key_indicators_particles, bool ) );
						if ( GET_VARIABLE( g_variables.m_key_indicators_particles, bool ) ) {
							menu_widgets::combo( "shape##key particles", &GET_VARIABLE( g_variables.m_key_indicators_particle_shape, int ), n_particle_shape::k_names );
							menu_widgets::checkbox( "random colors##key particles", &GET_VARIABLE( g_variables.m_key_indicators_particle_random, bool ) );
							if ( !GET_VARIABLE( g_variables.m_key_indicators_particle_random, bool ) )
								menu_widgets::color( "particle color##key particles", &GET_VARIABLE( g_variables.m_key_indicators_particle_color, c_color ),
								                   color_picker_alpha_flags );
							menu_widgets::slider_int( "amount##key particles", &GET_VARIABLE( g_variables.m_key_indicators_particle_amount, int ), 1, 60 );
							menu_widgets::slider_float( "size##key particles", &GET_VARIABLE( g_variables.m_key_indicators_particle_size, float ), 1.f, 12.f, "%.1f" );
							menu_widgets::slider_float( "speed##key particles", &GET_VARIABLE( g_variables.m_key_indicators_particle_speed, float ), 10.f, 600.f, "%.0f" );
							menu_widgets::slider_float( "gravity##key particles", &GET_VARIABLE( g_variables.m_key_indicators_particle_gravity, float ), -300.f, 800.f,
							                    "%.0f" );
							menu_widgets::slider_float( "life##key particles", &GET_VARIABLE( g_variables.m_key_indicators_particle_life, float ), 0.2f, 3.f, "%.1f s" );
							menu_widgets::slider_float( "cooldown##key particles", &GET_VARIABLE( g_variables.m_key_indicators_particle_cooldown, float ), 0.f, 2.f,
							                    "%.2f s" );
						}

						menu_widgets::checkbox( "detection glow", &GET_VARIABLE( g_variables.m_key_indicators_glow, bool ) );
						if ( GET_VARIABLE( g_variables.m_key_indicators_glow, bool ) ) {
							menu_widgets::color( "glow color##key glow", &GET_VARIABLE( g_variables.m_key_indicators_glow_color, c_color ), color_picker_alpha_flags );
							menu_widgets::slider_float( "blur##key glow", &GET_VARIABLE( g_variables.m_key_indicators_glow_blur, float ), 2.f, 30.f, "%.1f" );
							menu_widgets::slider_int( "strength##key glow", &GET_VARIABLE( g_variables.m_key_indicators_glow_strength, int ), 1, 4 );
							menu_widgets::slider_float( "life##key glow", &GET_VARIABLE( g_variables.m_key_indicators_glow_life, float ), 0.1f, 3.f, "%.1f s" );
						}

						menu_widgets::slider_int( "position##sub indicators", &GET_VARIABLE( g_variables.m_key_indicators_position, int ), 30,
					                      g_ctx.m_height );

						/* only lamps of live features; config indices stay e_keybind_indicators */
						static const std::vector< const char* > key_names = { "edgebug", "edge skip", "pixelsurf", "edgejump", "longjump", "minijump", "jumpbug",
<<<<<<< HEAD
						                                                      "texturebug", "headsurf", "leg bounce", "head bounce", "air strafe", "fireman" };
						static const std::vector< int > key_map = { key_eb, key_es, key_ps, key_ej, key_lj, key_mj, key_jb, key_tb, key_hs, key_leg_bounce, key_head_bounce, key_as, key_st, key_fr };
=======
						                                                      "texturebug", "headsurf", "bounce", "airstuck", "air strafe", "fireman" };
						static const std::vector< int > key_map = { key_eb, key_es, key_ps, key_ej, key_lj, key_mj, key_jb, key_tb, key_hs, key_bounce, key_as, key_st, key_fr };
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
						auto& key_items = GET_VARIABLE( g_variables.m_key_indicators, std::vector< bool > );
						std::vector< bool > key_shown;
						for ( const int index : key_map )
							key_shown.push_back( index < static_cast< int >( key_items.size( ) ) && key_items[ index ] );
						if ( menu_widgets::multiselect( "displayed keybinds", key_shown, key_names, static_cast< int >( key_shown.size( ) ) ) )
							for ( std::size_t i = 0; i < key_map.size( ); i++ )
								if ( key_map[ i ] < static_cast< int >( key_items.size( ) ) )
									key_items[ key_map[ i ] ] = key_shown[ i ];

						/* per-bind label override; empty = stock label (hint). buffer 16 = 15 chars keeps the
						   string in MSVC's SSO buffer, so paint_traverse copying mid-edit never hits freed heap */
						menu_widgets::checkbox( "custom labels", &GET_VARIABLE( g_variables.m_key_indicators_custom_labels, bool ) );
						if ( label_column && GET_VARIABLE( g_variables.m_key_indicators_custom_labels, bool ) ) {
							ImGui::TableSetColumnIndex( 1 );

							auto&       labels                    = GET_VARIABLE( g_variables.m_key_indicators_labels, std::vector< std::string > );
							static char buffers[ label_max ][ 16 ] = { };
							if ( labels.size( ) < label_max )
								labels.resize( label_max );

							for ( int i = 0; i < label_max; i++ ) {
								if ( i != label_eb && i != label_es && i != label_ps && i != label_ej && i != label_lj && i != label_mj && i != label_jb && i != label_tb &&
<<<<<<< HEAD
								     i != label_hs && i != label_leg_bounce && i != label_head_bounce && i != label_air && i != label_as && i != label_fr )
=======
								     i != label_hs && i != label_bounce && i != label_air && i != label_as && i != label_fr )
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
									continue;
								ImGui::PushID( i );
								ImGui::TextUnformatted( k_keybind_labels[ i ][ 0 ] );
								ImGui::SetNextItemWidth( -FLT_MIN );
								text_buffer_sync( "##label", labels[ i ], buffers[ i ], sizeof( buffers[ i ] ), k_keybind_labels[ i ][ 1 ] );
								ImGui::PopID( );
							}
						}

						if ( label_column )
							ImGui::EndTable( );
<<<<<<< HEAD
					,
=======
					},
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
					ImVec2( label_column ? 440.f : 220.f, -1.f ) );
			}

			menu_widgets::checkbox( "keystroke indicators", &GET_VARIABLE( g_variables.m_key_press_indicator, bool ) );
			if ( GET_VARIABLE( g_variables.m_key_press_indicator, bool ) ) {
				ImGui::OptionPopup(
					"keystroke indicator settings",
					[ & ]( ) {
						menu_widgets::combo( "layout##key press", &GET_VARIABLE( g_variables.m_key_press_layout, int ),
						              "clarity (a w d / c s j)\0keyboard (c w j / a s d)\0" );

						menu_widgets::combo( "released##key press", &GET_VARIABLE( g_variables.m_key_press_released, int ), "underscore\0dim letter\0hidden\0" );

						menu_widgets::color( "key colors##key press color", &GET_VARIABLE( g_variables.m_key_press_color, c_color ), color_picker_alpha_flags );

						ImGui::SameLine( );
						menu_widgets::color( "##key press released color", &GET_VARIABLE( g_variables.m_key_press_color_released, c_color ),
						                   color_picker_alpha_flags, 1 );

						menu_widgets::checkbox( "duck / jump##key press", &GET_VARIABLE( g_variables.m_key_press_duck_jump, bool ) );
						menu_widgets::checkbox( "mouse direction##key press", &GET_VARIABLE( g_variables.m_key_press_mouse, bool ) );

						menu_widgets::checkbox( "shadow##key press", &GET_VARIABLE( g_variables.m_key_press_shadow, bool ) );
						if ( GET_VARIABLE( g_variables.m_key_press_shadow, bool ) ) {
							menu_widgets::slider_float( "shadow blur##key press", &GET_VARIABLE( g_variables.m_key_press_shadow_blur, float ), 0.f, 20.f, "%.1f" );
							menu_widgets::slider_int( "shadow x##key press", &GET_VARIABLE( g_variables.m_key_press_shadow_x, int ), -10, 10, "%d px" );
							menu_widgets::slider_int( "shadow y##key press", &GET_VARIABLE( g_variables.m_key_press_shadow_y, int ), -10, 10, "%d px" );
						}

						menu_widgets::checkbox( "outline##key press", &GET_VARIABLE( g_variables.m_key_press_outline, bool ) );
						if ( GET_VARIABLE( g_variables.m_key_press_outline, bool ) ) {
							menu_widgets::color( "outline color##key press", &GET_VARIABLE( g_variables.m_key_press_outline_color, c_color ), color_picker_alpha_flags );
							menu_widgets::slider_int( "outline thickness##key press", &GET_VARIABLE( g_variables.m_key_press_outline_px, int ), 1, 5, "%d px" );
						}

						menu_widgets::slider_float( "fade##key press", &GET_VARIABLE( g_variables.m_key_press_fade, float ), 0.f, 0.3f, "%.2f s" );

						menu_widgets::slider_int( "key gap##key press", &GET_VARIABLE( g_variables.m_key_press_gap_x, int ), 0, 60 );
						menu_widgets::slider_int( "row gap##key press", &GET_VARIABLE( g_variables.m_key_press_gap_y, int ), -10, 60 );

						menu_widgets::slider_float( "scale##key press", &GET_VARIABLE( g_variables.m_key_press_scale, float ), k_indicator_scale_min, 3.f, "%.2fx" );

						menu_widgets::slider_int( "position##key press", &GET_VARIABLE( g_variables.m_key_press_position, int ), 30,
						                  static_cast< int >( g_ctx.m_height ) );
						menu_widgets::slider_int( "x offset##key press", &GET_VARIABLE( g_variables.m_key_press_offset_x, int ),
						                  -static_cast< int >( g_ctx.m_width / 2.f ), static_cast< int >( g_ctx.m_width / 2.f ) );
<<<<<<< HEAD
					}, ImVec2( 220.f, -1.f )
			)
=======
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
		}
		menu_group_end( );

		menu_columns_next( );

		if ( menu_group_begin( "detections" ) ) {
			/* chat detections: label list order must match e_detection_types */
			menu_widgets::checkbox( "detections", &GET_VARIABLE( g_variables.m_detections, bool ) );
			if ( GET_VARIABLE( g_variables.m_detections, bool ) ) {
				ImGui::OptionPopup(
					"detection settings",
					[ & ]( ) {
						menu_widgets::multiselect( "detections", GET_VARIABLE( g_variables.m_detection_types, std::vector< bool > ),
<<<<<<< HEAD
					                       { "edgebug", "texturebug", "pixelsurf", "edgesurf", "headsurf", "risebug", "bounce" ,
					                       GET_VARIABLE( g_variables.m_detection_types, std::vector< bool > ).size( ) );
						menu_widgets::checkbox( "stack edgebugs##detstack", &GET_VARIABLE( g_variables.m_detection_stack_eb, bool ) );

		menu_widgets::checkbox( "edgebug visualize", &GET_VARIABLE( g_variables.m_mv_edge_bug_visualize, bool ) );
		if ( GET_VARIABLE( g_variables.m_mv_edge_bug_visualize, bool ) ) {
			menu_widgets::color( "outline color##ebvizcolor", &GET_VARIABLE( g_variables.m_mv_edge_bug_visualize_color, c_color ), color_picker_alpha_flags );
			menu_widgets::slider_float( "visualize thickness##ebvizthick", &GET_VARIABLE( g_variables.m_mv_edge_bug_visualize_thickness, float ), 0.5f, 10.f, "%.1f" );
			menu_widgets::combo( "pad shape##ebvizshape", &GET_VARIABLE( g_variables.m_mv_edge_bug_visualize_shape, int ), "square\0circle\0" );
			menu_widgets::combo( "pad fill##ebvizfill", &GET_VARIABLE( g_variables.m_mv_edge_bug_visualize_fill, int ), "outline\0filled\0filled + outline\0" );
			if ( GET_VARIABLE( g_variables.m_mv_edge_bug_visualize_fill, int ) != 0 ) {
				menu_widgets::color( "pad color##ebvizpadcolor", &GET_VARIABLE( g_variables.m_mv_edge_bug_visualize_pad_color, c_color ), color_picker_alpha_flags );
				menu_widgets::slider_float( "fill opacity##ebvizfilla", &GET_VARIABLE( g_variables.m_mv_edge_bug_visualize_fill_alpha, float ), 0.05f, 1.f, "%.2f" );
			}
			menu_widgets::slider_float( "pad size##ebvizsize", &GET_VARIABLE( g_variables.m_mv_edge_bug_visualize_size, float ), 4.f, 64.f, "%.0f" );
			menu_widgets::checkbox( "project onto geometry", &GET_VARIABLE( g_variables.m_mv_edge_bug_visualize_projected, bool ) );
		}

=======
					                       { "edgebug", "texturebug", "airstuck", "pixelsurf", "edgesurf", "headsurf", "risebug", "bounce" },
					                       GET_VARIABLE( g_variables.m_detection_types, std::vector< bool > ).size( ) );
						menu_widgets::checkbox( "stack edgebugs##detstack", &GET_VARIABLE( g_variables.m_detection_stack_eb, bool ) );

>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
						auto&       label_var = GET_VARIABLE( g_variables.m_detection_label, std::string );
						static char label_buffer[ 64 ] = { };
						text_buffer_sync( "chat label##detlabel", label_var, label_buffer, sizeof( label_buffer ) );

						static char separator_buffer[ 32 ] = { };
						text_buffer_sync( "separator##detsep", GET_VARIABLE( g_variables.m_detection_separator, std::string ), separator_buffer,
						                  sizeof( separator_buffer ), " | " );
						menu_widgets::color( "separator color##detsepcol", &GET_VARIABLE( g_variables.m_detection_separator_color, c_color ),
						                   color_picker_no_alpha_flags );
						menu_widgets::color( "trick label color##detlabelcol", &GET_VARIABLE( g_variables.m_detection_label_color, c_color ),
						                   color_picker_no_alpha_flags );

						menu_widgets::combo( "prefix##detprefixmode", &GET_VARIABLE( g_variables.m_detection_prefix_mode, int ), "off\0static\0random\0" );
						const int prefix_mode = GET_VARIABLE( g_variables.m_detection_prefix_mode, int );
						if ( prefix_mode != 0 )
							menu_widgets::color( "prefix color##detprefixcol", &GET_VARIABLE( g_variables.m_detection_prefix_color, c_color ),
							                   color_picker_no_alpha_flags );
						if ( prefix_mode == 1 ) {
							static char prefix_buffer[ 64 ] = { };
							text_buffer_sync( "prefix text##detprefix", GET_VARIABLE( g_variables.m_detection_prefix, std::string ), prefix_buffer,
							                  sizeof( prefix_buffer ), "nice" );
						} else if ( prefix_mode == 2 )
							name_entry_list( "##detprefixes", g_variables.m_detection_prefixes, g_variables.m_detection_prefixes_count, "+ add prefix" );
<<<<<<< HEAD
					}, ImVec2( 220.f, -1.f )
			)
=======
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
		}
		menu_group_end( );

		menu_columns_end( );
		break;
	}
	case 2: {
		auto& mr = g_movement_recorder;

		static bool first_list = true;
		if ( first_list ) {
			mr.refresh_clips( );
			first_list = false;
		}

		menu_columns_begin( );

		if ( menu_group_begin( "recorder" ) ) {
			menu_widgets::checkbox( "movement recorder", &GET_VARIABLE( g_variables.m_movement_rec, bool ) );
			menu_widgets::checkbox( "show route lines", &GET_VARIABLE( g_variables.m_movement_rec_show_line, bool ) );
			menu_widgets::checkbox( "route lines near start", &GET_VARIABLE( g_variables.m_movement_rec_preview_line, bool ) );
			menu_widgets::checkbox( "show recorder timer", &GET_VARIABLE( g_variables.m_movement_rec_render, bool ) );
			if ( GET_VARIABLE( g_variables.m_movement_rec_render, bool ) ) {
				ImGui::OptionPopup(
					"recorder timer settings",
					[ & ]( ) {
						menu_widgets::combo( "position##recorder timer", &GET_VARIABLE( g_variables.m_movement_rec_position, int ),
						              "top left\0bottom left\0bottom right\0" );
<<<<<<< HEAD
					}, ImVec2( 220.f, -1.f )
			)
=======
					},
					ImVec2( 220.f, -1.f ) );
			}
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
			menu_widgets::checkbox( "clipper", &GET_VARIABLE( g_variables.m_movement_rec_clipper, bool ) );
			if ( GET_VARIABLE( g_variables.m_movement_rec_clipper, bool ) ) {
				menu_widgets::checkbox( "show clipper box", &GET_VARIABLE( g_variables.m_movement_rec_clipper_box, bool ) );
				menu_widgets::slider_float( "clip stop delay##recorder", &GET_VARIABLE( g_variables.m_movement_rec_clip_stop_delay, float ), 0.f, 2.f,
				                    GET_VARIABLE( g_variables.m_movement_rec_clip_stop_delay, float ) > 0.005f ? "%.2f s" : "instant" );
				menu_widgets::slider_float( "max clip length##recorder", &GET_VARIABLE( g_variables.m_movement_rec_clip_max, float ), 5.f, 300.f, "%.0f s" );
			}
			menu_widgets::checkbox( "follow playback viewangles", &GET_VARIABLE( g_variables.m_movement_rec_lockva, bool ) );
			if ( ImGui::IsItemHovered( ) )
				ImGui::SetTooltip( "Off = silent playback; the camera is left alone." );
			menu_widgets::combo( "playback yaw", &GET_VARIABLE( g_variables.m_movement_rec_yaw, int ), "original\0left\0right\0backwards\0spinning\0" );
			if ( GET_VARIABLE( g_variables.m_movement_rec_yaw, int ) != 0 && GET_VARIABLE( g_variables.m_movement_rec_lockva, bool ) ) {
				auto& yaw_bind = GET_VARIABLE( g_variables.m_movement_rec_keyfakeview, key_bind_t );
				yaw_bind.m_key_style = 1;
				menu_widgets::keybind( "playback yaw hold key##recorder", &yaw_bind, false );
				yaw_bind.m_key_style = 1;
				menu_widgets::slider_float( "yaw turn speed##recorder", &GET_VARIABLE( g_variables.m_movement_rec_yaw_turn_speed, float ), 30.f, 1440.f,
				                    "%.0f deg/s" );
			} else if ( GET_VARIABLE( g_variables.m_movement_rec_yaw, int ) != 0 ) {
				ImGui::TextDisabled( "Silent mode: camera yaw is unchanged." );
			}
			if ( GET_VARIABLE( g_variables.m_movement_rec_yaw, int ) == 4 && GET_VARIABLE( g_variables.m_movement_rec_lockva, bool ) )
				menu_widgets::slider_float( "spin speed##recorder", &GET_VARIABLE( g_variables.m_movement_rec_spin_speed, float ), -1800.f, 1800.f, "%.0f deg/s" );
			menu_widgets::slider_float( "smooth start##recorder", &GET_VARIABLE( g_variables.m_movement_rec_smooth_start, float ), 0.f, 3.f,
			                    GET_VARIABLE( g_variables.m_movement_rec_smooth_start, float ) > 0.01f ? "%.2f s" : "off" );
			menu_widgets::slider_float( "smooth end##recorder", &GET_VARIABLE( g_variables.m_movement_rec_smooth_end, float ), 0.f, 3.f,
			                    GET_VARIABLE( g_variables.m_movement_rec_smooth_end, float ) > 0.01f ? "%.2f s" : "off" );
			menu_widgets::checkbox( "lock while aiming to position", &GET_VARIABLE( g_variables.m_movement_rec_lockgoingtostart, bool ) );
			menu_widgets::checkbox( "stop playback on movement", &GET_VARIABLE( g_variables.m_movement_rec_stop_on_move, bool ) );
			menu_widgets::checkbox( "record after interrupt", &GET_VARIABLE( g_variables.m_movement_rec_take_over_rec, bool ) );
			menu_widgets::checkbox( "force same weapons", &GET_VARIABLE( g_variables.m_movement_rec_force_weapon, bool ) );

			/* press actions: a style ( always on / toggle ) would fire them on every menu close */
			ImGui::Label( "start recording" );
			menu_widgets::keybind( "recorder start rec key", &GET_VARIABLE( g_variables.m_movement_rec_keystartrecord, key_bind_t ), false );
			ImGui::Label( "stop recording" );
			menu_widgets::keybind( "recorder stop rec key", &GET_VARIABLE( g_variables.m_movement_rec_keystoprecord, key_bind_t ), false );
			ImGui::Label( "save route" );
			menu_widgets::keybind( "recorder save key", &GET_VARIABLE( g_variables.m_movement_rec_keysaveroute, key_bind_t ), false );
			ImGui::Label( "start playback" );
			menu_widgets::keybind( "recorder start play key", &GET_VARIABLE( g_variables.m_movement_rec_keystartplay, key_bind_t ), false );
			ImGui::Label( "stop playback" );
			menu_widgets::keybind( "recorder stop play key", &GET_VARIABLE( g_variables.m_movement_rec_keystopplay, key_bind_t ), false );
			ImGui::Label( "clear route" );
			menu_widgets::keybind( "recorder clear key", &GET_VARIABLE( g_variables.m_movement_rec_keyclearrecord, key_bind_t ), false );
			if ( GET_VARIABLE( g_variables.m_movement_rec_clipper, bool ) ) {
				ImGui::Label( "save clip" );
				menu_widgets::keybind( "recorder clip key", &GET_VARIABLE( g_variables.m_movement_rec_keyclip, key_bind_t ), false );
			}
		}
		menu_group_end( );

		if ( menu_group_begin( "actions" ) ) {
			using namespace n_movement_recorder;

			static constexpr std::pair< const char*, e_action > k_actions[ ] = {
<<<<<<< HEAD
				{ "start recording", action_start_rec }, { "stop recording", action_stop_rec }, { "save route", action_save ,
				{ "start playback", action_start_play }, { "stop playback", action_stop_play }, { "clear route", action_clear ,
				{ "save clip", action_clip ,
=======
				{ "start recording", action_start_rec }, { "stop recording", action_stop_rec }, { "save route", action_save },
				{ "start playback", action_start_play }, { "stop playback", action_stop_play }, { "clear route", action_clear },
				{ "save clip", action_clip },
>>>>>>> b9482b2f3438a61f2707f8747817a44f03697492
			};

			ImGui::BeginDisabled( !GET_VARIABLE( g_variables.m_movement_rec, bool ) );
			for ( const auto& [ label, action ] : k_actions ) {
				if ( action == action_clip && !GET_VARIABLE( g_variables.m_movement_rec_clipper, bool ) )
					continue;
				if ( ImGui::Button( std::format( "{}##recorder action", label ).c_str( ), ImVec2( -1.f, 15.f ) ) )
					mr.request( action );
			}
			ImGui::EndDisabled( );
		}
		menu_group_end( );

		menu_columns_next( );

		if ( menu_group_begin( "routes" ) ) {
			std::scoped_lock lock( mr.m_clips_mutex );

			if ( mr.m_current_map.empty( ) )
				ImGui::TextDisabled( "join a map to see its routes" );
			else
				ImGui::TextDisabled( "%s   %d routes   server %d tick", mr.m_current_map.c_str( ), static_cast< int >( mr.m_clips.size( ) ),
				                     mr.server_tickrate( ) );

			if ( ImGui::BeginListBox( "##recorder routes", ImVec2( -1.f, 220.f ) ) ) {
				for ( std::size_t i = 0; i < mr.m_clips.size( ); ++i ) {
					const auto& clip      = mr.m_clips[ i ];
					const float seconds   = static_cast< float >( clip.frames.size( ) ) / static_cast< float >( std::max( clip.tickrate, 1 ) );
					const std::string row = std::format( "{}   {} ticks  {:.1f} s##route {}", clip.label( ), clip.frames.size( ), seconds, i );
					if ( ImGui::Selectable( row.c_str( ), mr.m_selected_clip == static_cast< int >( i ), ImGuiSelectableFlags_AllowDoubleClick ) ) {
						mr.m_selected_clip = static_cast< int >( i );
						if ( ImGui::IsMouseDoubleClicked( ImGuiMouseButton_Left ) )
							mr.open_clip_editor( i );
					}
				}
				ImGui::EndListBox( );
			}

			const bool has_selection = mr.m_selected_clip >= 0 && mr.m_selected_clip < static_cast< int >( mr.m_clips.size( ) );

			ImGui::BeginDisabled( !has_selection );
			if ( ImGui::Button( "edit route", ImVec2( -1.f, 15.f ) ) && has_selection )
				mr.open_clip_editor( static_cast< std::size_t >( mr.m_selected_clip ) );
			if ( ImGui::Button( "delete route", ImVec2( -1.f, 15.f ) ) && has_selection )
				mr.delete_clip( static_cast< std::size_t >( mr.m_selected_clip ) );
			ImGui::EndDisabled( );

			if ( ImGui::Button( "refresh routes", ImVec2( -1.f, 15.f ) ) )
				mr.refresh_clips( );
		}
		menu_group_end( );

		if ( GET_VARIABLE( g_variables.m_movement_rec_clipper, bool ) ) {
			if ( menu_group_begin( "clip buffer" ) ) {
				std::scoped_lock lock( mr.m_clips_mutex );

				ImGui::TextDisabled( mr.m_clip_active ? "clipping...   move, stop = clip" : "move from standing, stop = clip" );

				if ( ImGui::BeginListBox( "##recorder clip buffer", ImVec2( -1.f, 110.f ) ) ) {
					const float tick = static_cast< float >( std::max( mr.server_tickrate( ), 1 ) );
					for ( std::size_t i = 0; i < mr.m_clip_history.size( ); ++i ) {
						const auto& c         = mr.m_clip_history[ i ];
						const std::string row = std::format( "#{}   {:.1f} s   {} ticks{}{}##clip {}", i + 1, static_cast< float >( c.frames.size( ) ) / tick,
						                                     c.frames.size( ), c.rolled ? "   cut" : "", c.saved_as.empty( ) ? "" : "   saved", i );
						if ( ImGui::Selectable( row.c_str( ), mr.m_clip_selected == static_cast< int >( i ), ImGuiSelectableFlags_AllowDoubleClick ) ) {
							mr.m_clip_selected = static_cast< int >( i );
							if ( ImGui::IsMouseDoubleClicked( ImGuiMouseButton_Left ) )
								mr.save_buffered( i );
						}
					}
					ImGui::EndListBox( );
				}

				/* newest = same path as the key: a session in progress gets cut and saved */
				const bool picked = mr.m_clip_selected >= 0 && mr.m_clip_selected < static_cast< int >( mr.m_clip_history.size( ) );
				ImGui::BeginDisabled( mr.m_clip_history.empty( ) && !mr.m_clip_active );
				if ( ImGui::Button( picked ? "save picked clip" : "save newest clip", ImVec2( -1.f, 15.f ) ) ) {
					if ( picked )
						mr.save_buffered( static_cast< std::size_t >( mr.m_clip_selected ) );
					else
						mr.request( n_movement_recorder::action_clip );
				}
				if ( ImGui::Button( "clear clip buffer", ImVec2( -1.f, 15.f ) ) )
					mr.clear_clip_history( );
				ImGui::EndDisabled( );
			}
			menu_group_end( );
		}

		menu_columns_end( );
		break;
	}
	}
}
