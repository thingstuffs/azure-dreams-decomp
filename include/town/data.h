#ifndef TOWN_DATA_H
#define TOWN_DATA_H
/* Imported data declarations for this image; maintained by tools/headers. */

#include "common.h"
#include "m2c_compat.h"
#include "shared/gpu_packets.h"
#include "shared/item_menu.h"
#include "shared/movie_list.h"
#include "shared/object_node.h"
#include "shared/sprite_source.h"
#include "shared/town_state.h"
#include "shared/vector.h"

struct DisplayPair;
struct Entry;
struct Func808816D8Owner;
struct S_800C830C_0;
struct S_8065C17C_0;
struct TownRecord;

typedef void (*MapSecondaryCallback)(s32 *);
typedef struct MapSecondaryCallbackState {
    u16 current_x;
    u16 current_y;
    s16 current_z;
    u8 pad_06[0xA];
    u16 saved_x;
    u16 saved_y;
    s16 saved_z;
    u8 pad_16[6];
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
extern int card_server_initialized[ 3 ];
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
extern u8 devkit_flag_ids[ ];
extern s32 devkit_flag_test_result;
extern SpriteSourceEntry emote_sprite_entries[ ];
extern u8 gym_object_state_address[ ];
extern s32 gym_sprite_source;
extern u8 item_display_chain_indices[ ];
extern u8 item_menu_slot_handler_address[ ];
extern ObjectNodeHeader *keima_panel_object;
extern s16 keima_payout_factors[ ];
extern u8 map_particle_first_sprite_entries[ ];
extern void *map_particle_part_parameters[ ];
extern u8 map_particle_second_sprite_entries[ ];
extern u8 minigame_actor_bounds[ ];
extern u8 minigame_display_callback_b[ ];
extern u32 minigame_image_backup[ ];
extern u8 minigame_motion_frames[ ];
extern u32 minigame_palette_backup[ ];
extern s32 minigame_pickup_sprite_sources[ ];
extern u8 minigame_sprite_entries[ ];
extern u8 monster_display_chain_indices[ ];
extern s8 mother_event_reset_byte;
extern s32 person_menu_object_entries[ ];
extern s32 person_reaction_object_entries[ ];
extern s8 person_slot_reset_byte;
extern s32 pickup_reward_total[ ];
extern s32 player_event_handler_entries;
/* Up to eight four-word rectangles (min X, max X, min Y, max Y).
 * A 0x80000000 minimum X marks the end, including at word 32 in mode 10. */
extern s32 player_blocking_rects[33];
extern s32 player_motion_bounds[ 4 ];
extern u8 pool_palette_rect[ ];
extern u8 pool_palette_rect_2[ ];
extern s32 radial_sprite_entries;
extern s32 record_action_update_address;
extern s32 ring_segment_count;
extern s32 ring_segment_counts[ ];
extern s32 scene_handler_ready;
extern s32 scene_stored_handler_value;
extern u8 shop_display_presets[ ];
extern s32 *shop_indexed_flag_words[ ];
extern u8 shop_node_order[ ];
extern s16 shop_resident_flag_ids[ ];
extern ObjectNodeHeader *slot_bet_display_object;
extern s16 slot_payout_digits[ 8 ];
extern u8 snowball_actor_sprites[ ];
extern u8 tako_particle_sprite_data[ ];
extern u8 tako_target_timing_table[ ];
extern s32 timed_scene_handler_entries;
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
extern u8 town_overlay_rotation_offset[ ];
extern s32 town_player_target_adjustment;
extern s32 *town_position_entry_samples;
extern s32 *town_probe_adjustment_samples;
extern s32 town_record_capacities[ ];
extern s32 town_scene_init_callback;
extern MapSecondaryCallbackState town_secondary_callback_state;
extern s32 town_threshold_interaction_address;
extern s32 town_x_acceleration[ 4 ];
extern s32 town_x_speed_limits[ 4 ];
extern s32 town_y_acceleration[ 4 ];
extern s32 town_y_speed_limits[ 4 ];
extern u32 view_gray_command[ ];

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
struct TownRecord;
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
extern struct TownRecord *scene_record_list;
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
extern s32 town_service_fixed_position;
extern s32 town_stored_amount;
extern u8 town_wrapped_entry_order[ ];

/* Signed flag-ID tables of the 0x832800 diagnostic devkit build. */
extern s16 D_A0700F1C[];
extern s16 D_A0700F24[];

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
extern s32 library_lookup_context;
extern u8 home_default_event_response[];
extern s32 home_leading_component_values[];
extern u8 map_particle_child_update_address[];
extern s16 snowball_round_scores[];
extern s32 carpenter_cached_row_index;
extern s32 *installed_object_sets;
extern s16 repeat_entry_flag_id;
extern s16 theater_action_flag_id[5];
extern u8 D_805305B8[];
extern s16 D_80530658[];
extern s32 bar_okami_give_cape_event;
extern u8 betting_ticket_text[];
extern s32 falling_object_xy_velocity[2];
extern u8 fur_animation_lists[];
extern u8 fur_descriptor[];
extern u8 fur_script_action_handlers[];
extern u8 fur_state_handlers[];
extern u8 home_ending_event_response[];
extern s32 *mia_animation_lists[];
extern s32 mia_state_handlers[];
extern s32 mother_event_default_entries[];
extern u8 scene_command_records;
extern s32 scene_entry_rescan_requested;
extern u8 script_camera_target_slot;
extern s16 snowball_round_score_text[];
extern s32 timed_reaction_entries[];
extern u8 town_map_square_flag_override_response;
extern u16 D_800834B6;
extern u8 D_80288F60[];
extern u8 D_80288F88[];
extern u8 D_80288FF0[];
extern u8 D_80289030[];
extern u8 D_80289058[];
extern u8 D_8028DFD8[16];
extern u16 D_8040C5DE_LOAD[5];
extern u16 D_8040C5DE_STORE[5];
extern u8 D_FFFFFE94[];
extern s32 casino_slot_scene_record;
extern u8 collection_cutscene_angle_format[];
extern s32 town_map_gift_item_response;
extern s32 town_map_gift_unavailable_response;

#endif
