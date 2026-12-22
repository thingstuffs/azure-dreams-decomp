#ifndef TOWN_DATA_H
#define TOWN_DATA_H
#include "shared/sprite_part_command.h"
/* Imported data declarations for this image; maintained by tools/headers. */

/* common.h supplies the shared card_server_initialized word through globals.h. */
#include "common.h"
#include "town/scene/collision.h"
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
struct Entry;
struct Func808816D8Owner;
struct S_800C830C_0;
struct S_8065C17C_0;
struct TownSelectionBuffer;

/* The slots hold routines that receive the state itself. */
struct MapSecondaryCallbackState;
typedef void (*MapSecondaryCallback)(struct MapSecondaryCallbackState *);
typedef struct MapSecondaryCallbackState {
    s16 current_x;
    s16 current_y;
    s16 current_z;
    u8 pad_06[0xA];
    u16 saved_x;
    u16 saved_y;
    s16 saved_z;
    u8 pad_16[2];
    s32 transition_ticks;
    MapSecondaryCallback select_title;
    MapSecondaryCallback update_coordinates;
} MapSecondaryCallbackState;


/* Data declarations. */
extern ObjectNodeHeader *betting_display_object;
extern u8 building_palette_backup[ ];
extern u8 building_texture_backup[ ];
extern u8 building_texture_frame_one[ ];
extern u8 building_texture_frame_three[ ];
extern u8 building_texture_frame_two[ ];
extern u8 building_texture_frame_zero[ ];
extern struct Entry *catalog_cache_head;
extern u8 catalog_detail_fallback[ 16 ];
extern void *catalog_detail_pages[ 4 ];
extern u8 catalog_glyph_blend_table[ ];
extern s16 catalog_glyph_pixels[ ];
extern u8 catalog_habitat_label[ 16 ];
extern s16 catalog_lookup_count;
extern u8 catalog_number_prefix[ 16 ];
extern u16 catalog_override_glyph[ ];
extern void *catalog_selected_digits[ 10 ];
extern u8 catalog_selection_state[ ];
extern u32 catalog_texture_buffer[ ];
extern u32 catalog_texture_pixels[ ];
extern u8 catalog_texture_request[ ];
extern s32 *catalog_texture_resources[ ];
extern u8 catalog_unavailable_marker[ 16 ];
extern s32 devkit_cursor_state;
extern s16 devkit_flag_ids[];
extern s32 devkit_flag_test_result;
extern SpriteSourceEntry emote_sprite_entries[ ];
extern SpritePartCommand gym_sprite_source;
extern u8 item_display_chain_indices[ ];
extern u8 item_menu_slot_handler_address[ ];
extern ObjectNodeHeader *keima_panel_object;
extern s16 keima_payout_factors[ ];
extern SpritePartCommand map_particle_first_sprite_entries[];
extern void *map_particle_part_parameters[ ];
extern SpritePartCommand map_particle_second_sprite_entries[];
extern CollisionBounds minigame_actor_bounds[];
extern u8 minigame_display_callback_b[ ];
extern u32 minigame_image_backup[ ];
extern u8 minigame_motion_frames[ ];
extern u32 minigame_palette_backup[ ];
extern s32 minigame_pickup_sprite_sources[ ];
extern SpriteSourceEntry minigame_sprite_entries[ ];
extern u8 monster_display_chain_indices[ ];
extern s8 mother_event_reset_byte;
extern s32 person_menu_object_entries[ ];
extern s32 person_reaction_object_entries[ ];
extern s8 person_slot_reset_byte;
extern s32 pickup_reward_total[ ];
extern u8 *player_event_handler_entries[2];
/* Up to eight four-word rectangles (min X, max X, min Y, max Y).
 * A 0x80000000 minimum X marks the end, including at word 32 in mode 10. */
extern s32 player_blocking_rects[33];
extern s32 player_motion_bounds[ 4 ];
extern u8 pool_palette_rect[ ];
extern u8 pool_palette_rect_2[ ];
extern s32 radial_sprite_entries;
extern s32 ring_segment_count;
extern s32 ring_segment_counts[ ];
extern s32 scene_handler_ready;
extern s32 scene_stored_handler_value;
extern s32 *shop_indexed_flag_words[ ];
extern u8 shop_node_order[ ];
extern s16 shop_resident_flag_ids[ ];
extern ObjectNodeHeader *slot_bet_display_object;
extern s16 slot_payout_digits[ 8 ];
extern u8 snowball_actor_sprites[ ];
extern SpritePartCommand tako_particle_sprite_data[];
extern u8 *timed_scene_handler_entries[];
extern struct ActorRecord town_actor_scratch;
extern u16 town_facing_angles[ ];
/* Two rows of three sprite sources used by the Yorozu prop animation. */
struct SpriteSourceEntry;
extern struct SpriteSourceEntry *town_item_layout_coordinates[][3];
extern void *town_map_entry_list[ ];
extern u8 town_map_event_kind;
extern u8 town_map_optional_entry[ ];
extern s32 town_map_resource_ids[ ];
extern u8 town_minigame_directional_frames[ ];
extern struct SpriteSourceEntry *town_object_defaults[3];
extern struct CollisionBounds town_object_resource_table;
extern u16 town_overlay_rotation_offset;
extern s32 town_player_target_adjustment;
extern s32 *town_position_entry_samples;
extern s32 *town_probe_adjustment_samples;
extern s32 town_record_capacities[ ];
typedef void (*TownSceneInitCallback)(void);
extern TownSceneInitCallback town_scene_init_callback;
extern MapSecondaryCallbackState town_secondary_callback_state;
extern s32 town_x_acceleration[ 4 ];
extern s32 town_x_speed_limits[ 4 ];
extern s32 town_y_acceleration[ 4 ];
extern s32 town_y_speed_limits[ 4 ];
extern u32 view_gray_command[ ];

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
extern s32 betting_round_handle[ 3 ];
extern u8 betting_sprite_animation[ ];
extern u8 keima_entries[ ];
extern u8 keima_flag_conditions[ ];
extern s32 scene_charge;
extern s32 scene_choice_values[ ];
extern s32 scene_command_result;
extern void *scene_current_cell_pointer;
extern s32 scene_current_entry_value;
extern s16 scene_dependency_ids[ 3 ];
extern s16 scene_event_test_id;
extern s16 scene_gate_script_flag;
extern u8 scene_mode_response_data[ ];
extern s32 scene_object_flags;
extern u8 scene_pair_dispatch_context[ ];
extern s32 scene_price;
struct TownSpawnEntry;
extern struct TownSpawnEntry *scene_record_list;
extern s32 scene_registered_data_handle;
extern s32 scene_registered_entry_handle;
extern s32 scene_response_enabled;
extern s32 scene_saved_player_value;
extern s32 scene_second_component_values[ ];
extern u8 scene_shared_text_buffer[ ];
extern s16 scene_threshold_counter;
extern u8 score_bounce_update_address[ ];
extern u8 score_sprite_handler_address[ ];
extern s32 script_rescan_request;
extern u8 shop_panel_sprite_entries[ ];
extern void *slot_machine_bet_effect[ ];
extern u8 slot_machine_symbol_strips[ ] [ 12 ];
extern u8 town_counted_record_ids[ ];
extern u8 town_enabled_entry_order[ ];
extern u8 town_entry_check_zero[ ];
extern s16 town_event_counter;
extern u8 town_event_value_list[ ];
extern u8 town_hud_image_data[ ];
extern u8 town_hud_object_template[ ];
extern s32 town_indexed_event_values[ ];
extern IntVector3 town_player_fixed_position;
extern s32 town_repeat_value_selected;
extern s16 town_response_key_indices[ ];
extern s32 town_secondary_price;
extern s32 town_selected_valid_entry[ ];
extern IntVector3 town_service_fixed_position;
extern s32 town_stored_amount;
extern u8 town_wrapped_entry_order[ ];

/* Signed flag-ID tables of the 0x832800 diagnostic devkit build. */
extern s16 devkit_propagation_source_flag_ids[];
extern s16 devkit_propagation_target_flag_ids[];

extern s32 scene_request_context;


/* Imported data with no C definition (decision 74), formerly one-symbol headers. */
/* Town map sprite source table; its allocation extent is not established. */
extern SpriteSourceEntry map_animation_sprite_entries[];
/* Shared town scene service arguments at 0x800183D8; extent is not established. */
extern s32 scene_service_arguments[];

/* Devkit image data with no C definition (decision 74), formerly one-symbol headers. */
typedef struct SceneEntry SceneEntry;

/* Callback table in the link-at-0 town scene-test image. */
typedef struct TownOverlayTraceMethods {
    u8 pad_00[0x60];
    void (*invoke)(s32 code);
    void (*print)(char *format, char *name, s32 value);
    u8 pad_68[4];
    void (*flush)(s32 mode);
    void (*set_mode)(s32);
} TownOverlayTraceMethods;

extern TownOverlayTraceMethods *overlay_trace_methods;

typedef struct DevkitRuntimeMethods {
    u8 pad_00[0x64];
    void (*invoke)(s32, SceneEntry *, s32);
    void (*print)(void *, void *, s32);
    u8 pad_6C[8];
    void (*set_mode)(s32);
} DevkitRuntimeMethods;

extern DevkitRuntimeMethods *devkit_runtime_methods;

typedef struct DevkitTraceMethods {
    u8 pad_00[0x68];
    void (*print)(void *, void *, s32);
    u8 pad_6C[8];
    void (*set_mode)(s32);
} DevkitTraceMethods;

extern DevkitTraceMethods *devkit_trace_methods;

typedef struct DevkitShopFlagLink {
    u16 first;
    u16 next;
} DevkitShopFlagLink;

extern DevkitShopFlagLink devkit_shop_flag_links[];

/* A pair of flag indices: the source flag's state is copied into the target flag. */
typedef struct DevkitFlagPair {
    u16 source;
    u16 target;
} DevkitFlagPair;

/* Disc-backed text allocations. */
extern const u8 dev_asset_path[28];
extern const u8 dev_asset_path_in_image[32];

extern char scene_choice_text[];
extern s8 D_800826B8;
extern s32 common_object_state_handlers[];
extern u8 home_default_event_response[];
extern s32 home_leading_component_values[];
extern u8 map_particle_child_update_address[];
extern s16 snowball_round_scores[];
extern s32 carpenter_cached_row_index;
struct TownObjectSet;
extern struct TownObjectSet *installed_object_sets;
extern s16 repeat_entry_flag_id;
extern s16 theater_action_flag_id[5];
extern u8 town_hud_two_phase_strip_backup[];
extern s16 collection_round_item_counts[];
extern u8 bar_okami_give_cape_event[];
extern u8 betting_ticket_text[];
extern u8 fur_animation_lists[];
extern u8 fur_descriptor[];
extern u8 fur_script_action_handlers[];
extern u8 fur_state_handlers[];
extern u8 home_ending_event_response[];
extern s32 *mia_animation_lists[];
extern s32 mia_state_handlers[];
extern s32 mother_event_default_entries[];
extern DungeonItemEntry scene_command_records[];
extern s32 scene_entry_rescan_requested;
extern u8 script_camera_target_slot;
extern s16 snowball_round_score_text[];
extern s32 timed_reaction_entries[];
extern u8 town_map_square_flag_override_response;
extern u16 card_slot_screen_effect_flags_load_alias[5];
extern u16 card_slot_screen_effect_flags_store_alias[5];
extern u8 D_FFFFFE94[];
extern s32 casino_slot_scene_record;
extern u8 collection_cutscene_angle_format[];

extern s32 level_line_indent[2];
extern ItemMenuPart catalog_display_parts[98];
extern CollisionBounds slot_machine_trigger_bounds[];
extern SpriteSourceEntry bouncing_pickup_frames[6];
extern u32 score_minigame_tint_color;
extern s32 casino_override_response_entries;
extern MovieListNode town_transition_music_hold_node;
extern s16 scene_indexed_position_triples[];

extern u8 scene_mode_event_data[];
extern s32 pulsing_item_sync_timer_flag[];
extern SpritePartCommand dimmed_sprite_source[];
extern s32 town_movement_speed;
extern s16 town_scene_effect_flips[];
extern u8 attack_defense_labels[8];
extern u8 hp_label_text[8];
extern u8 level_line_break_text[8];
extern u8 stat_pair_separator[8];
extern char stat_text_newline[];
extern u8 devkit_report_scene_number_label[];
extern u8 devkit_redraw_assert_filename[16];
extern ItemMenuPartPosition catalog_display_part_positions[98];
extern ItemMenuDisplayPosition catalog_display_part_vectors[98];
extern MovieListNode town_movie_music_hold_node;
extern s32 library_entry_count_response_entries;
extern u8 nico_house_sero_repeat_response[];
extern u8 nico_house_gated_cycle_response_entries[16];
extern u32 scene_money_adjustment;

extern DungeonItemEntry carpenter_buy_price_item;
extern s32 history_entry_set_values[];
extern M2C_UNK pending_event_active_sets[3];
extern s32 scene_choice_rescan_requested[];
extern s32 scene_entry_buffer_word;
extern M2C_UNK scene_entry_e_buffer;
extern s32 scene_entry_r_rescan_requested;
extern void *scene_event_script_active_sets;
extern s32 scene_event_script_set_data;
extern M2C_UNK scene_mode_one_record;
extern M2C_UNK scene_request_default_data;
extern M2C_UNK scene_service_map_change_input;
extern M2C_UNK shared_town_service_record;
extern s32 *shop_selected_active_sets[];
extern u32 town_map_kind_5_default_resource[2];
extern s32 *town_slot_10_animation_tables[];
extern PersonDescriptor town_slot_10_descriptor;
extern TownIndexedHandler town_slot_10_indexed_handlers[];
extern s32 town_slot_10_state_handlers[];
extern u8 casino_build_response_entries[];
extern u8 scene_event_terminal_spawn_entries[];
extern u8 town_map_square_gate_spawn_entries[];
extern u8 town_map_square_record_spawn_entries[];
extern s32 weapon_shop_required_entry_flags;
extern struct TownSelectionBuffer rev_b_object_selection_buffer;
extern s32 shop_slot_fallback_spawn_entries;
extern s8 history_trace_format[];
extern s32 history_vertex_index_label[];
extern s8 history_vertex_y_label[];
extern WordBytes devkit_callback_lookup_key;
extern s32 devkit_callback_lookup_result;
extern s32 devkit_entry_dispatch_values[];
extern DevEntry devkit_gated_entry_codes[];
extern s32 devkit_grid_cell_flags[];
extern DevSlot devkit_group_slot_ready_table[][2];
extern s16 devkit_page_source_flags[];
extern s32 devkit_selected_shop_row_alias_0[];
extern s32 devkit_selected_shop_row_alias_1[];
extern s32 devkit_selected_shop_row_alias_2[];
extern s32 devkit_selected_shop_row_alias_3[];
extern s32 devkit_shop_row_fallback_data[];
extern s32 devkit_shop_selection_alias_0[];
extern s32 devkit_shop_selection_alias_1[];
extern u16 devkit_stage_clear_flag_0[5];
extern u16 devkit_stage_clear_flag_1[5];
extern u16 devkit_stage_clear_flag_2[5];
extern u16 devkit_stage_ready_flags[];
extern s32 birth_active_position_step_data;
extern s32 birth_floor_event_default_script[3];
extern s32 birth_initial_step_data[3];
extern s32 birth_rain_step_data;
extern s32 birth_service_224_argument;
extern void *camera_preset_active_object_sets[];
extern s8 event_cycle_initial_object_sets[];
extern char *keima2_active_object_sets;
extern char keima2_initial_object_sets[];
extern s32 monster_shop_required_entry_flags;
extern s32 monster_shop_special_override_response_entries;
extern u8 selected_scene_entry_flag_table[];
extern u8 selected_scene_entry_position_table[];
extern u8 default_prop_interaction_script[];
extern u8 default_prop_scene_bounds[];
extern s32 mia_linked_descriptor_entries[];
extern u8 minigame_player_direction_frames[];
extern u8 monster_status_name_separator_text[];
extern s32 person_object_spawn_entries[];
extern s32 person_random_wait_entries[];
extern s32 person_response_init_entries[];
extern u8 player_overlay_sprite_frame_state[];
extern s8 player_slope_z_sync_flag;
extern s8 player_x_sync_flag;
extern s8 player_y_sync_flag;
extern struct TownFourWords required_building_slot_values;
extern s16 timed_actor_action_z_offsets[];
extern u8 *town_follow_up_action_direction_frames[];
extern void *town_map_entry_pairs_by_kind[][2];
extern void *transform_object_state_callbacks[];
extern s32 mia_initial_descriptor_entries[];
extern s32 person_advance_state_entries[];
extern s32 person_apex_transition_entries[];
extern s32 person_clear_shared_flag_entries[];
extern s32 person_clear_table_flag_entries[];
extern s32 person_indexed_callback_entries[];
extern s32 person_jump_ascent_entries;
extern s32 person_jump_descent_entries;
extern s32 person_jump_start_entries[];
extern s32 person_replaced_setup_descriptor_entries[];
extern s32 person_state_table_init_entries[];
extern u8 person_table_init_animation_tables[];
extern PersonDescriptor person_table_init_descriptor;
extern s32 person_table_init_entries[];
extern TownIndexedHandler person_table_init_indexed_handlers[];
extern u8 person_table_init_state_handlers[];
extern s32 person_two_value_adjust_entries[];
extern u32 casino_palette_row_backup[]; /* saved casino palette row */
extern s32 collection_score_label_pointer;
extern u32 minigame_palette_backup_second_half_alias[];
extern struct MoleColumnTexts mogura_counter_value_texts;
extern u8 mogura_surfaced_collision_data[];
extern u8 mole_game_finish_label[];

#endif
