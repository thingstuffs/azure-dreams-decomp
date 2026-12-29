#ifndef TOWN_DATA_H
#define TOWN_DATA_H
#include "town/devkit/flag_tables.h"
#include "town/scene/list_setup.h"
#include "town/scene/corrected_probe_samples_data.h"
#include "town/map/variant_data.h"
#include "town/scene/service.h"
#include "town/scene/position_entry.h"
#include "town/devkit/host_services.h"
#include "shared/sprite_part_command.h"
/* Data declarations for this image. */

/* common.h supplies the shared card_server_initialized word through globals.h. */
#include "common.h"
#include "engine/scene/command_words.h"
#include "shared/word_blocks.h"
#include "town/scene/collision.h"
#include "town/scene/object.h"
#include "town/devkit/runtime_callback_owner_data.h"
#include "shared/gpu_packets.h"
#include "shared/item_menu.h"
#include "shared/movie_list.h"
#include "shared/object_node.h"
#include "shared/sprite_source.h"
#include "shared/town_object.h"
#include "shared/town_state.h"
#include "shared/vector.h"
#include "m2c_compat.h"
#include "shared/dungeon_item_entries.h"

struct DisplayPair;
struct CatalogGlyphNode;
struct Func808816D8Owner;
struct S_800C830C_0;
struct TownSelectionBuffer;

/* The slots hold routines that receive the state itself. */
struct MapSecondaryCallbackState;
typedef void (*MapSecondaryCallback)(struct MapSecondaryCallbackState *);
typedef struct MapSecondaryCallbackState {
    s16 target_x;
    s16 target_y;
    s16 target_z;
    u8 pad_06[0xA];
    u16 saved_x;
    u16 saved_y;
    s16 saved_z;
    u8 pad_16[2];
    s32 transition_ticks;
    MapSecondaryCallback update_view_target;
    MapSecondaryCallback update_coordinates;
} MapSecondaryCallbackState;


/* Data declarations. */
extern ObjectNodeHeader *betting_display_object;
extern u32 building_palette_backup[];
extern u32 building_texture_backup[];
extern u32 building_texture_frame_one[];
extern u32 building_texture_frame_three[];
extern u32 building_texture_frame_two[];
extern u32 building_texture_frame_zero[];
extern struct CatalogGlyphNode *catalog_cache_head;
extern u8 catalog_detail_fallback[ 16 ];
extern void *catalog_detail_pages[ 4 ];
extern u8 catalog_glyph_blend_table[ ];
extern s16 catalog_glyph_pixels[ ];
extern u8 catalog_habitat_label[ 16 ];
extern s16 catalog_lookup_count;
extern u8 catalog_number_prefix[ 16 ];
extern u16 catalog_override_glyph[ ];
extern void *catalog_selected_digits[ 10 ];
extern u8 catalog_detail_scroll_state[ ];
extern u32 catalog_texture_buffer[ ];
extern u32 catalog_texture_pixels[ ];
extern CdReadCommand catalog_texture_request;
extern s32 *catalog_texture_resources[ ];
extern u8 catalog_unavailable_marker[ 16 ];
extern s32 devkit_cursor_state;
extern s16 devkit_flag_ids[];
extern s32 devkit_flag_test_result;
extern SpriteSourceEntry emote_sprite_entries[ ];
extern SpritePartCommand gym_sprite_source;
extern u8 item_display_chain_indices[ ];
extern u8 item_menu_slot_draw_commands[ ];
extern ObjectNodeHeader *keima_panel_object;
extern s16 keima_payout_factors[ ];
extern SpritePartCommand map_particle_first_sprite_entries[];
extern CollisionBounds *map_particle_part_bounds[];
extern SpritePartCommand map_particle_second_sprite_entries[];
extern CollisionBounds minigame_actor_bounds[];
extern u32 minigame_image_backup[ ];
extern u8 minigame_motion_frames[ ];
extern u32 minigame_palette_backup[ ];
extern struct SpritePartCommand *minigame_pickup_sprite_sources[ ];
extern SpriteSourceEntry minigame_sprite_entries[ ];
extern u8 monster_display_chain_indices[ ];
extern s8 mother_event_reset_byte;
extern TownAnimationSource cherrl_in_bed_animation_entries[];
extern TownAnimationSource person_reaction_object_entries[];
extern s8 person_slot_reset_byte;
extern s32 pickup_reward_total[ ];
extern u8 *short_countdown_direction_frames[2];
/* Up to eight four-word rectangles (min X, max X, min Y, max Y).
 * A 0x80000000 minimum X marks the end, including at word 32 when the Circuit stands
 * on its lot. */
extern s32 player_blocking_rects[33];
/* player_motion_bounds, player_blocking_rects and edge_dist use the same edge order. */
enum PlayerRectEdge {
    PLAYER_RECT_MIN_X = 0, /* Edge toward lower X */
    PLAYER_RECT_MAX_X = 1, /* Edge toward higher X */
    PLAYER_RECT_MIN_Y = 2, /* Edge toward lower Y */
    PLAYER_RECT_MAX_Y = 3, /* Edge toward higher Y */
    PLAYER_RECT_WORDS = 4, /* Advance by all four edges to reach the next rectangle or the end marker */
};

extern s32 player_motion_bounds[ PLAYER_RECT_WORDS ];
extern RECT pool_palette_rect;
extern RECT pool_palette_rect_2;
extern s32 radial_sprite_entries;
extern s32 ring_segment_count;
extern s32 ring_segment_counts[ ];
extern s32 scene_handler_ready;
extern s32 scene_stored_handler_value;
extern u8 shop_node_order[ ];
extern s16 shop_resident_flag_ids[ ];
extern ObjectNodeHeader *slot_bet_display_object;
extern s16 slot_payout_digits[ 8 ];
extern u8 snowball_actor_sprites[ ];
extern SpritePartCommand tako_particle_sprite_data[];
extern u8 *attack_direction_frames[];
extern struct ActorRecord town_actor_scratch;
/* Two rows of three sprite sources used by the Yorozu prop animation. */
struct SpriteSourceEntry;
extern struct SpriteSourceEntry *yorozu_staged_prop_sprite_sources[][3];
extern CdReadCommand *town_map_entry_list[ ];
extern u8 town_map_event_kind;
extern u8 *town_map_place_texts[];
extern u8 town_minigame_directional_frames[ ];
extern struct SpriteSourceEntry *town_object_defaults[3];
extern struct CollisionBounds town_object_collision_bounds;
extern u16 town_overlay_depth_bias;
extern s32 town_player_target_adjustment;
extern struct TownProbeSample *town_position_entry_samples;
extern s32 *town_probe_adjustment_samples;
typedef void (*TownSceneInitCallback)(void);
extern TownSceneInitCallback town_scene_init_callback;
extern MapSecondaryCallbackState town_secondary_callback_state;
extern s32 town_x_acceleration[ 4 ];
extern s32 town_x_speed_limits[ 4 ];
extern s32 town_y_acceleration[ 4 ];
extern s32 town_y_speed_limits[ 4 ];
extern u32 view_gray_command[ ];

/* Functions and data declared for other files. */
extern struct ObjectNodeHeader *betting_round_handle[ 3 ];
extern ScenePositionEntry keima_entries[];
extern s16 keima_flag_conditions[];
extern s32 scene_charge;
extern s32 scene_choice_values[ ];
extern s32 carpenter_selected_building_price;
extern struct SceneObjectSet *restaurant_active_sets;
extern s32 scene_current_entry_value;
extern s16 scene_dependency_ids[ 3 ];
extern s16 scene_event_test_id;
extern s16 scene_gate_script_flag;
extern u8 scene_mode_response_data[ ];
extern s32 scene_object_flags;
extern s16 scene_pair_required_flags[];
extern s32 scene_price;
struct TownSpawnEntry;
extern struct TownSpawnEntry *scene_record_list;
extern struct ObjectNodeHeader *weapon_shop_grid_handle;
extern struct ObjectNodeHeader *sell_shop_grid_handle;
extern s32 scene_response_enabled;
extern s32 carpenter_selected_lot;
extern u8 scene_shared_text_buffer[ ];
extern s16 scene_threshold_counter;
extern u8 old_wheel_pickup_bounds[24];
extern u8 old_coin_animation_frames[ ];
extern s32 script_rescan_request;
extern u8 old_tako_idle_sprite_entries[ ];
extern struct ObjectNodeHeader *slot_machine_bet_effect[ ];
extern u8 slot_machine_symbol_strips[ ] [ 12 ];
extern u8 town_counted_record_ids[ ];
extern u8 town_enabled_entry_order[ ];
extern u8 town_entry_check_zero[ ];
extern s16 town_event_counter;
extern u8 town_event_value_list[ ];
extern u8 old_slots_three_phase_strip_backup[ ];
extern u8 *town_indexed_event_values[ ];
extern ObjectPosition town_player_fixed_position;
extern s32 town_repeat_value_selected;
extern s16 town_response_key_indices[ ];
extern s32 town_secondary_price;
extern s32 town_selected_valid_entry[ ];
extern ObjectPosition town_service_fixed_position;
extern s32 town_stored_amount;
extern u8 town_wrapped_entry_order[ ];

/* Script flags that update_entry_flags_and_get_response checks, ended by zero: when all are set, it sets the entry flag of the scene
 * object set. */

extern s16 hospital_position_required_flags[];


/* Imported data that no C file defines. */
/* Town map sprite source table; its allocation extent is not established. */
extern SpriteSourceEntry map_animation_sprite_entries[];
/* The lots that can take the chosen building: CheckBuildBuildingLandNo fills the list and town_map_set shows it. Its extent
 * is not established. */
extern u8 scene_service_arguments[];

/* Development-kit image data that no C file defines. */
typedef struct SceneEntry SceneEntry;

/* Service table of the link-at-0 town scene-test image. */
extern DevkitServiceTable *overlay_trace_methods;

extern DevkitCachedServiceTable *devkit_runtime_methods;

extern DevkitCachedServiceTable *devkit_trace_methods;

/* Per row: the flag that marks it done and the list of flags it needs. Each program has its own. */
extern DevkitStepFlag row_flag_and_list_links[];

/* Disc-backed text allocations. */
extern const u8 dev_asset_path[28];
extern const u8 dev_asset_path_in_image[32];

extern u8 scene_choice_text[];
/* The motion_id of one person's slot in object_index_slots. The routines that clear it stand in the program several
 * times, once for each of several persons, and every copy clears the slot of its own person (here person 11). */
extern s8 reacting_person_motion_id;
extern TownStateHandler common_object_state_handlers[];
extern u8 home_default_event_response[];
extern s16 snowball_round_scores[];
extern s32 carpenter_cached_row_index;
struct FlagPairObjectSet;
struct InputRecord;
extern struct FlagPairObjectSet *installed_object_sets;
extern s16 repeat_entry_flag_id;
extern s16 theater_action_flag_id[5];
extern u8 old_slots_two_phase_strip_backup[];
extern s16 collection_round_item_counts[];
extern u8 bar_okami_give_cape_event[];
extern TownAnimationSource *fur_animation_lists[];
extern PersonDescriptor fur_descriptor[];
extern TownIndexedHandler fur_script_action_handlers[];
extern TownStateHandler fur_state_handlers[];
extern u8 home_ending_event_response[];
extern TownAnimationSource *mia_animation_lists[];
extern TownStateHandler mia_state_handlers[];
extern TownAnimationSource mother_event_default_entries[];
extern DungeonItemEntry scene_command_records[];
extern s32 scene_entry_rescan_requested;

/* Object slot named by a script message; select_object_setup_path resets the heading of the town object in this slot,
 * clear_action_globals clears it. */
extern u8 script_camera_target_slot;
extern TownAnimationSource timed_reaction_entries[];
extern u8 town_map_square_flag_override_response[];
extern u16 card_slot_screen_effect_flags_load_alias[5];
extern u16 card_slot_screen_effect_flags_store_alias[5];
extern SceneObjectSet casino_slot_object_sets[];
extern const char collection_cutscene_angle_format[];

extern s32 level_line_indent[2];
extern ItemMenuPart catalog_display_parts[98];
extern CollisionBounds slot_machine_trigger_bounds[];
extern SpriteSourceEntry bouncing_pickup_frames[6];
extern ScenePositionEntry casino_override_response_entries[];
extern MovieListNode play_movie_and_reload_town_files_callback;
extern s16 scene_indexed_position_triples[];

extern u8 scene_mode_event_data[];
extern s32 pulsing_item_sync_timer_flag[];
extern SpritePartCommand dimmed_sprite_source[];
/* Where the 25 draft scenes lie on the disc. Only the flag test call hands them on. */
extern CdReadCommand draft_scene_records[25];
extern s32 town_movement_speed;
extern s16 town_scene_effect_flips[];
extern u8 attack_defense_labels[8];
extern char hp_label_text[8];
extern char level_line_break_text[8];
extern char stat_pair_separator[8];
extern char stat_text_newline[];
extern u8 devkit_redraw_assert_filename[16];
extern ItemMenuPartPosition catalog_display_part_positions[98];
extern ItemMenuDisplayPosition catalog_display_part_vectors[98];
extern MovieListNode reserve_town_characters_6_and_3_callback;
extern ScenePositionEntry library_entry_count_response_entries[];
extern u8 nico_house_sero_repeat_response[];
extern ScenePositionEntry nico_house_gated_cycle_response_entries[2];
extern u32 scene_money_adjustment;

extern SceneObjectSet *history_entry_object_sets[];
extern struct SceneObjectSet *pending_event_active_sets;
extern u8 pending_event_default_script[]; /* what the scene says when no event is pending */
extern s32 scene_choice_rescan_requested[];
extern u8 scene_entry_buffer_word[];
extern u8 scene_entry_e_buffer[];
extern s32 scene_entry_r_rescan_requested;
extern SceneObjectSet *scene_event_script_active_sets;
extern SceneObjectSet scene_event_script_set_data[];
extern u8 scene_mode_one_record[];
extern u8 scene_request_default_data[];
extern struct InputRecord scene_service_map_change_input;
extern struct InputRecord shared_town_door_map_change_input;
extern SceneObjectSet *shop_selected_active_sets;
extern ScenePositionEntry casino_build_response_entries[];
extern TownSpawnEntry scene_event_terminal_spawn_entries[];
extern TownSpawnEntry town_map_square_gate_spawn_entries[];
extern TownSpawnEntry town_map_square_record_spawn_entries[];
extern s16 weapon_shop_required_entry_flags[];
extern struct TownSelectionBuffer rev_b_object_selection_buffer;
extern TownSpawnEntry shop_slot_fallback_spawn_entries[];
extern char history_trace_format[];
extern char history_vertex_index_label[];
extern char history_vertex_y_label[];
extern s32 devkit_callback_lookup_result;
extern s32 devkit_value;
extern s32 devkit_entry_dispatch_values[];
extern DevkitStepFlag devkit_gated_step_flags[];
extern s32 devkit_grid_cell_flags[];
extern DevSlot devkit_group_slot_ready_table[][2];
/* Two entries per row: bit 0 of flags requests the step flag, the other word is the value of the entry.
 * Each program has its own. */
extern DevSlot row_column_step_entries[][2];
extern s16 devkit_page_source_flags[];
extern s32 devkit_selected_shop_row_alias_0[];
extern s32 devkit_selected_shop_row_alias_1[];
extern s32 devkit_selected_shop_row_alias_2[];
extern s32 devkit_selected_shop_row_alias_3[];
extern s32 devkit_shop_row_fallback_data[];
extern s32 devkit_shop_selection_alias_0[];
extern s32 devkit_shop_selection_alias_1[];
extern SceneObjectSet birth_active_position_object_sets[];
extern u8 birth_floor_event_default_script[12];
extern u8 birth_default_player_name[];
extern struct SceneObjectSet birth_floor_object_sets[];
extern SceneObjectSet birth_initial_object_sets[];
extern SceneObjectSet birth_rain_object_sets[];
extern ObjectPosition birth_camera_target;
extern SceneObjectSet *camera_preset_active_object_sets;
extern struct SceneObjectSet camera_preset_object_sets[];
extern SceneObjectSet *sbs09_active_sets;
extern struct SceneObjectSet sbs09_object_sets[];
extern struct SceneObjectSet sbs12_object_set_data[];
extern SceneObjectSet event_cycle_initial_object_sets[];
extern SceneObjectSet *keima2_active_object_sets;
extern SceneObjectSet keima2_initial_object_sets[];
extern s16 monster_shop_required_entry_flags[];
extern ScenePositionEntry monster_shop_special_override_response_entries[];
extern s16 selected_scene_entry_flag_table[];
extern ScenePositionEntry selected_scene_entry_position_table[];
extern u8 default_prop_interaction_script[];
extern CollisionBounds default_prop_scene_bounds[];
extern TownAnimationSource mia_linked_descriptor_entries[];
extern u8 minigame_player_direction_frames[];
extern u8 monster_status_name_separator_text[];
extern TownAnimationSource person_object_spawn_entries[];
extern TownAnimationSource person_random_wait_entries[];
extern TownAnimationSource person_response_init_entries[];
extern struct SpriteFrameState player_overlay_sprite_frame_state;
extern s8 player_slope_z_sync_flag;
extern s8 player_x_sync_flag;
extern s8 player_y_sync_flag;
extern s16 attack_leap_z_offsets[];
extern u8 *town_follow_up_action_direction_frames[];
extern CdReadCommand *town_map_entry_pairs_by_kind[][2];
extern void *transform_object_state_callbacks[];
extern TownAnimationSource mia_initial_descriptor_entries[];
extern TownAnimationSource person_advance_state_entries[];
extern TownAnimationSource person_apex_transition_entries[];
extern TownAnimationSource person_clear_shared_flag_entries[];
extern TownAnimationSource person_clear_table_flag_entries[];
extern TownAnimationSource person_indexed_callback_entries[];
extern TownAnimationSource person_jump_ascent_entries[];
extern TownAnimationSource person_jump_descent_entries[];
extern TownAnimationSource person_jump_start_entries[];
extern TownAnimationSource mia_sparkling_glasses_animation_entries[];
extern TownAnimationSource person_state_table_init_entries[];
extern TownAnimationSource *cherrl_chappie_animation_tables[];
extern PersonDescriptor cherrl_chappie_descriptor;
extern TownAnimationSource cherrl_chappie_animation_entries[];
extern TownIndexedHandler cherrl_chappie_indexed_handlers[];
extern TownStateHandler cherrl_chappie_state_handlers[];
extern TownAnimationSource person_two_value_adjust_entries[];
extern u32 casino_palette_row_backup[]; /* saved casino palette row */
extern char *collection_score_label_pointer;
extern u32 minigame_palette_backup_second_half_alias[];
extern struct MoleColumnTexts mogura_counter_value_texts;
extern u8 mole_game_finish_label[];

extern SpritePartCommand user_data_object_sprite_source[];
extern DevkitStepFlag devkit_uncached_step_flags[];
extern DevkitFlagPair devkit_stage_flag_pairs[];
/* Source and target flag of each copy; unused pairs are zero. Each program has its own. */
extern DevkitFlagPair propagation_flag_pairs[];
extern s32 devkit_redraw_argument;
extern CdReadCommand town_map_kind_15_default_resource;
extern CdReadCommand town_map_kind_15_variant_11_resource;
extern CdReadCommand town_map_kind_15_variant_12_resource;
extern CdReadCommand town_map_kind_15_variant_13_resource;
extern CdReadCommand town_map_kind_16_default_resource;
extern CdReadCommand town_map_kind_16_variant_11_resource;
extern CdReadCommand town_map_kind_16_variant_12_resource;
extern CdReadCommand town_map_kind_16_variant_13_resource;
extern CdReadCommand town_map_kind_5_variant_11_resource;
extern CdReadCommand town_map_kind_5_variant_12_resource;
extern CdReadCommand town_map_kind_5_variant_13_resource;
extern s32 scene_entry_ab_rescan_requested;
extern s32 scene_entry_ac_rescan_requested;
extern s32 scene_entry_b_rescan_requested;
extern s32 scene_entry_b_value;
extern s32 scene_entry_c_rescan_requested;
extern s32 scene_entry_c_value;
extern s32 scene_entry_d_rescan_requested;
extern s32 scene_entry_e_rescan_requested;
extern s32 scene_entry_e_value;
extern s32 scene_entry_f_rescan_requested;
extern s32 scene_entry_f_value;
extern u8 scene_entry_g_buffer[];
extern s32 scene_entry_g_rescan_requested[];
extern s32 scene_entry_g_value;
extern u8 scene_entry_h_buffer[];
extern u8 scene_entry_i_buffer[];
extern s32 scene_entry_i_rescan_requested;
extern s32 scene_entry_i_value;
extern u8 scene_entry_j_buffer[];
extern s32 scene_entry_j_rescan_requested;
extern s32 scene_entry_j_value;
extern u8 scene_entry_k_buffer[];
extern s32 scene_entry_k_rescan_requested;
extern s32 scene_entry_k_value;
extern u8 scene_entry_l_buffer[];
extern s32 scene_entry_l_rescan_requested;
extern u8 scene_entry_m_buffer[];
extern s32 scene_entry_m_rescan_requested;
extern u8 scene_entry_n_buffer[];
extern s32 scene_entry_n_rescan_requested;
extern u8 scene_entry_o_buffer[];
extern s32 scene_entry_o_rescan_requested;
extern s32 scene_entry_p_rescan_requested;
extern s32 scene_entry_q_rescan_requested;
extern s32 scene_entry_t_rescan_requested;
extern s32 scene_entry_v_rescan_requested;
extern s32 scene_entry_w_rescan_requested;
extern s32 scene_entry_x_rescan_requested;
extern s32 scene_entry_y_rescan_requested;
extern s32 scene_entry_z_rescan_requested;
extern s32 script_entry_rescan_requested;
extern s32 camera_preset_rescan_requested;
extern SceneObjectSet *casino_slot_active_sets;
extern u8 home_mode_four_response[];
extern s32 jacof_house_rescan_requested;
extern SceneObjectSet *race_track_active_sets;
extern SceneObjectSet race_track_object_set_data[];
extern s32 sell_shop_selected_index;
extern u8 restaurant_kind_six_response[9];
extern RECT scene_image_rect_0;
extern RECT scene_image_rect_1;
extern s32 scene_item_buy_price;
extern s32 scene_toggle_rescan_requested;
extern s32 shop_scene_selected_index;
extern TownSpawnEntry town_map_default_spawn_entries[];
extern s32 uncle_house_entry_value;
extern SceneObjectSet monster_hut_entry_37_object_sets[];
extern SceneObjectSet monster_hut_entry_38_object_sets[];
extern SceneObjectSet monster_hut_entry_39_object_sets[];
extern SceneObjectSet monster_hut_entry_40_object_sets[];
extern SceneObjectSet *hospital_active_sets;
extern SceneObjectSet *carpenter_active_sets;
extern s32 scene_handler_a_value;
extern s32 scene_handler_d_value;
extern s32 scene_handler_f_value;
extern SceneObjectSet *scene_price_active_sets;
extern SceneObjectSet scene_price_object_set_data[];
extern s32 scene_rescan_c_requested;
extern s32 scene_rescan_e_requested;
extern SceneObjectSet *weapon_shop_active_sets;
extern u8 bar_address_input_first_fallback[];
extern u8 bar_pad08_message[];
extern u8 bar_pad14_clear_message[];
extern u8 bar_state_flags_selector_19_message[];
extern u8 gym_selection_16_override_response[];
extern u8 home_selected_entry_1_response[];
extern u8 home_selected_entry_2_response[];
extern u8 home_selected_entry_3_response[];
extern u8 home_selected_entry_6_response[];
extern u8 monster_hut_default_message[];
extern u8 monster_shop_count_zero_52_response[];
extern u8 monster_shop_count_zero_53_response[];
extern SceneObjectSet *history_active_sets;
extern SceneObjectSet *home_bath_active_sets;
extern SceneObjectSet home_bath_object_set_data[];
extern s32 home_bath_rescan_requested;
extern TownSpawnEntry home_bath_terminal_spawn_entries[];
extern SceneObjectSet *home_rank_object_sets[]; /* three, one for each rank of the house */
extern SceneObjectSet *home_event_rank_object_sets[]; /* the same */
extern s32 sbs48_rescan_requested;
extern struct ObjectNodeHeader *scene_command_shop_handle;
extern s32 scene_entry_h_rescan_requested;
extern s32 restaurant_dish_remarks[];
extern ScenePositionEntry theater_entry_value_response_entries[];
extern s32 theater_saved_choice_index;
extern struct SceneObjectSet *theater_saved_choice_row;
extern s8 town_map_bar_closed;
extern u16 town_map_default_blit_cells[];
extern RECT town_map_default_blit_rect;
extern s8 town_map_door_closed;
extern TownSpawnEntry town_map_free_slots_spawn_entries[];
extern ScenePositionEntry town_map_initial_dispatch_response_entries[];
extern TownSpawnEntry town_map_nico_ghosh_spawn_entries[];
extern s32 town_map_rescan_requested;
extern TownSpawnEntry town_map_sero_end_spawn_entries[];
extern TownSpawnEntry town_map_square_flag_spawn_entries[];
extern ScenePositionEntry town_map_started_dispatch_response_entries[];
extern ScenePositionEntry grandpa_house_kind_override_response_entries[];
extern WordBlock12 home_callback_values;
extern TownSpawnEntry home_selected_entry_spawn_entries[];
extern ScenePositionEntry nico_house_selector_override_entries[2];
extern struct SceneObjectSet *sbs12_active_sets;
extern struct FlagPairObjectSet *scene_capture_installed_sets;
extern struct FlagPairObjectSet scene_capture_object_set_data[];
extern s32 scene_entry_u_rescan_requested;
extern u8 scene_shared_buffer_aa[];
extern u8 scene_shared_buffer_ab[];
extern ObjectPosition theater_camera_target;
extern SceneObjectSet *vivian_outing_active_sets;
extern s32 vivian_outing_rescan_requested;
extern u8 *attack_third_phase_direction_frames[2];
extern u8 *attack_second_phase_direction_frames[2];
extern TownProbeSample town_x_probe_offsets[2];
extern TownProbeSample town_y_probe_offsets[2];
extern SceneObjectSet *cherrl_house_active_sets;
extern SceneObjectSet cherrl_house_object_set_data[];
extern const RECT item_menu_panel_rectangle;
extern SceneObjectSet shop_selected_object_set_data[];
extern s32 weapon_shop_selected_index;
extern u8 scene_fallback_default_script[];
extern SceneObjectSet scene_fallback_object_set_data[];
extern const u8 casino_empty_interaction_script[]; /* ends at once: the casino models say nothing */
extern void *group_response_text_slot[];
extern u8 scene_event_reset_resource[];
extern s32 town_familiar_clut_flags;

/* The spinning effect uses one mesh and one orbiting sprite per part index. */
enum MapParticleSize {
    MAP_PARTICLE_PART_COUNT = 4, /* Cycle through the mesh parts and create the matching ring of sprites */
};

/* The picture upload rectangle measures texture height in VRAM rows. */
enum CatalogPictureSize {
    CATALOG_TEXTURE_HEIGHT = 0x80, /* Upload this many rows of decompressed picture data */
};

/* The catalog texture resource contains a palette followed by compressed image data. */
enum CatalogTextureLayout {
    CATALOG_TEXTURE_SECTOR_INDEX = 1, /* Read the starting sector from the selected resource record */
    CATALOG_TEXTURE_SECTORS = 8, /* Read one catalog picture and its palette from disc */
    CATALOG_PALETTE_WORDS = 0x80, /* Skip the palette in 32-bit words to reach the compressed picture */
    CATALOG_PALETTE_COLORS = 0x100, /* Upload the full row of 16-bit palette colors */
};

/* The first word of each player_blocking_rects entry can mark the end of the list. */
enum PlayerRectSentinel {
    PLAYER_RECTS_END = 0x80000000, /* Stop the scan when the minimum X word holds this end marker */
};

#endif
