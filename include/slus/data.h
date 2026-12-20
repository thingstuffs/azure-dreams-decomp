#ifndef SLUS_DATA_H
#define SLUS_DATA_H
struct ResourceTransitionBody;
/* Imported data declarations for this image; maintained by tools/headers. */

#include "common.h"
#include "sdk/libgpu_types.h"
#include "shared/sprite_part_command.h"
#include "sdk/libgte_matrix.h"
#include "m2c_compat.h"
#include "shared/game_work.h"
#include "shared/resident_resources.h"
#include "shared/movie_list.h"
#include "shared/sprite_frame_state.h"
#include "shared/sound_state.h"
#include "engine/audio/spu/sound_range_records.h"
#include "slus/window_choice_data.h"
#include "engine/window/params.h"

struct InputRecord;
struct WindowModel;
struct RECT;

/* Data declarations. */
/* Packed default color shared by the resident primitive builders. */
extern SpriteColor shared_primitive_color;
/* Resident slots registered by register_sprite_slot and drained by flush_sprite_resource_slots. */
extern SpriteFrameState *sprite_resource_pointer_slots[4];
extern MovieListNode town_movie_callback_list;
extern MovieListNode town_transition_callback_list;
extern char scene_string_fallback[];
extern MATRIX sprite_projection_matrix;
extern int D_800212DC[ 8 ];
extern s16 map_change_reset_state[ 5 ];
extern s8 status_code_query_effect_ids[ ];
extern u8 mapped_object_status_codes[ ];
extern MATRIX effect_view_matrix; /* view matrix the effect and linked-sprite renderers compose with; t[2] takes the projection distance or the scaled sprite depth */
extern char *item_name_text_table[ 4 ];
extern unsigned char menu_backdrop_link_indices[ 16 ];
extern unsigned char selection_menu_link_indices[ 16 ];
extern s32 audio_sequence_reset_state[ 4 ];
extern int *spu_delay_register_pointer[ 4 ];
extern u8 D_800809C4[ ];
extern int global_cd_command_six_payload;
extern char secondary_optional_resource_descriptor[ 16 ];
extern int primary_optional_resource_descriptor[ 4 ];
extern u8 map_change_optional_resource_descriptor;
extern s32 D_800814A0_abs;
extern s32 D_800814A0_load[ 3 ];
extern s32 D_800814A0_loop;
extern u32 D_800814A0_scalar;
extern s32 D_800814A0_store;
extern s32 D_800814A0_tail;
extern u16 frame_counter_halfword_alias[ ];
/* Copied as one nine-byte lookup set by is_message_byte_in_lookup_set. */
typedef struct MessageAdvanceBytes {
    s8 bytes[9];
} MessageAdvanceBytes;
extern MessageAdvanceBytes message_advance_lookup_bytes;

extern u8 audio_init_hook_data[ ];
extern s32 sound_mode_four_pending_state[ 3 ];
extern int sequence_tempo_step[ 4 ];
extern u32 creature_default_name_pointers[ 3 ];
extern void (*script_indexed_callbacks[])(void); /* script opcode 0x26 calls entry n with no argument and drops its result */
extern u8 shared_fade_initial_sprite_commands[ 12 ];
extern s32 (**script_group_callback_tables[])(u32); /* per service group: a table of message service handlers */
extern u8 town_map_resource_stream[ ];
extern u8 upper_frame_packet_limit[ 12 ];
extern u8 lower_frame_packet_limit[ 12 ];
/* WINDOW_NODE_STORAGE: 0x124-byte static storage of one runtime node (the four are 0x124 apart from 0x800820A8);
 * initialize_runtime_node_storage clears 0x49 words, links the leading ObjectNodeHeader and carves the position
 * and sprite records from the tail.  Declared as an unsized array so no .extern size reaches the assembly. */
extern ObjectNodeHeader attached_window_node_storage[]; /* WINDOW_NODE_STORAGE */
extern struct WindowModel attached_window_object_storage[];
extern s16 audio_active_sequence_sub_id[ 8 ];
extern s16 audio_current_bank_slot[ 8 ];
extern s32 audio_event_data_counts[ 16 ];
extern u8 audio_force_center_pan[ 16 ];
extern int audio_pending_channel_flags_alias[ 3 ];
extern u8 audio_sequence_entry_marker[ 12 ];
extern s8 audio_sequence_header_tag[ ];
extern s32 audio_sequence_stream_limit[ 4 ];
extern s32 audio_sequence_task_phase[ 3 ];
extern s32 audio_sequence_timing_word[ 4 ];
extern s8 audio_sequence_track_tag[ ];
extern int audio_slot_service_word[ 3 ];
extern u8 audio_staging_storage[ ];
extern s32 audio_timer_event_handle[ 4 ];
extern short audio_voice_drain_suppressed[ 5 ];
extern s32 bitmap_fallback[ ];
extern u8 callback_node_storage[ ];
extern int card_server_initialized[ 3 ];
extern u8 cd_command_status_flags[ 1 ];
extern u8 cd_location_second_byte_alias[ 2 ];
extern u8 cd_location_third_byte_alias[ 1 ];
extern u8 cd_read_status_bytes[ 8 ];
extern unsigned char cd_sector_position_result[ 8 ];
extern u32 cd_stream_end_sector[ 3 ];
extern void *cursor_blink_variant_values[ ];
extern u8 cursor_sprite_source[ ];
extern SpritePartCommand cursor_texture_descriptor_0[];
extern SpritePartCommand cursor_texture_descriptor_1[];
extern SpritePartCommand cursor_texture_descriptor_2[];
extern SpritePartCommand cursor_texture_descriptor_3[];
extern SpritePartCommand cursor_texture_descriptor_4[];
extern SpritePartCommand cursor_texture_descriptor_5[];
extern SpritePartCommand cursor_texture_template_0[];
extern SpritePartCommand cursor_texture_template_1[];
extern SpritePartCommand cursor_texture_template_2[];
extern SpritePartCommand cursor_texture_template_3[];
extern SpritePartCommand cursor_texture_template_4[];
extern SpritePartCommand cursor_texture_template_5[];
extern s16 cursor_variant_values[];
extern struct WindowModel default_window_model_storage;
extern ObjectNodeHeader default_window_node_storage[]; /* WINDOW_NODE_STORAGE */
extern char direct_load_resource_descriptor;
extern s32 dispatch_entry_resource_values[ ];
extern u8 entity_class_lookup[ 9 ];
extern s32 entity_cubic_table_constant[ 3 ];
extern u8 flagged_effect_source_0[ 12 ];
extern u8 flagged_effect_source_1[ 12 ];
extern u32 frame_packet_limit_pointers[ 3 ];
extern GameView game_view_state_alias;
extern s32 glyph_code_values[ ];
extern s32 glyph_vram_column_steps[ ];
extern s32 glyph_vram_row_steps[ ];
extern u8 gpu_scratch_ring_buffer[ ];
extern s32 gpu_scratch_ring_size;
extern u8 gradient_palette_weights[ ];
extern u8 gradient_rectangle_center_color[ 16 ];
extern u8 gradient_rectangle_edge_color[ 16 ];
extern struct RECT graphics_clear_rectangle_0;
extern struct RECT graphics_clear_rectangle_1;
extern struct InputRecord *home_rank_primary_map_table[];
extern struct InputRecord *home_rank_secondary_map_table[];
extern struct InputRecord *home_rank_tertiary_map_table[];
extern void *indexed_resource_packages[ ];
#include "slus/indexed_sprite_bundle_data.h"
extern s32 item_display_icon_words[ 256 ];
extern char *item_name_suffix_texts[ ];
extern char *item_text_checked_fallback_pair[ 4 ];
extern char *item_text_default_fallback_pair[ 4 ];
extern s32 item_value_multipliers[ ];
extern s32 loaded_sprite_bundle_attributes;
extern s32 lower_background_flag[ 3 ];
extern s16 map_change_pending[ 5 ];
extern u8 menu_leaf_template_0[ 12 ];
extern u8 menu_leaf_template_1[ 12 ];
extern u8 menu_leaf_template_2[ 12 ];
extern u8 menu_leaf_template_3[ 12 ];
extern u8 menu_leaf_template_4[ 12 ];
extern u8 menu_leaf_template_5[ 12 ];
extern u8 menu_leaf_variant_template_0[ 12 ];
extern u8 menu_leaf_variant_template_1[ 12 ];
extern u8 menu_object_pointer_order[ ];
extern u8 menu_state_callback_flags[ ];
extern char message_appended_suffix[ ];
extern u8 message_mode_default_bytes[ ];
extern u8 message_mode_row_scale[ ];
extern char message_mode_work_buffer[ 2 ];
extern s32 message_primary_output_control_word;
extern s32 message_row_heights[ ];
extern u8 message_window_audio_sync_data[ ];
extern s32 movie_frame_control;
extern s32 movie_start_sector;
extern void *node_registration_ids[ ];
extern s32 object_header_a_default_word_04[ 4 ];
extern s32 object_header_a_default_word_08[ 4 ];
extern u32 object_header_a_default_word_0c[ 4 ];
extern s32 object_header_b_default_word_04[ ];
extern s32 object_header_b_default_word_08[ ];
extern s32 object_header_b_default_word_0c[ ];
/* These are three adjacent imported words. Only the leading word at
 * each symbol is used. Padding keeps the original 12-byte declarations
 * above the compiler's small-data threshold. */
typedef struct BackdropGlowWord {
    s32 value;
    u8 pad_04[8];
} BackdropGlowWord;

extern BackdropGlowWord object_header_c_default_word_04;
extern BackdropGlowWord object_header_c_default_word_08;
extern BackdropGlowWord object_header_c_default_word_0c;
extern u8 object_render_rotation_angles[ ];
extern u8 orbit_motion_sprite_source[ 12 ];
extern SpriteColor panel_gradient_primitive_template[1];
extern RECT panel_primary_primitive_template[1];
extern s16 pending_sound_selection_entries[ ] [ 16 ];
extern s32 primary_mode_resource_table;
extern u8 primary_packet_limit_indices[ 16 ];
extern u16 primary_voice_volume_scale_alias[ 8 ];
#include "engine/text.h"
#include "slus/command_slots_81554.h"
extern u8 record_sort_key_weights[ 256 ];
extern ResidentBitmapEntry resident_bitmap_key_map[ ];
extern s32 resident_bitmap_special_value[ ];
extern s32 speaker_name_table[ ];
extern u16 resident_byte_lookup_keys[ ];
extern u8 resident_byte_lookup_values[ ];
extern RECT resource_directory_upload_rectangles[];
extern s8 resource_sentinel_keys[ ];
extern s32 resource_sentinel_values[ ];
extern u32 runtime_mode_two_values[ 3 ];
extern u8 runtime_object_pool[ ];
extern u8 runtime_pool_service_script[ ];
extern u8 runtime_saved_state_byte_06;
extern u8 runtime_state_restore_requested;
extern u16 runtime_transition_flags_alias[ 5 ];
extern u8 scene_common_texture_resource_0[ 8 ];
extern u8 scene_common_texture_resource_1[ 8 ];
extern u8 scene_common_texture_resource_2[ 8 ];
extern u8 scene_common_texture_resource_3[ 8 ];
extern u8 scene_paired_texture_resource[ ];
extern s32 scene_resource_group_counts[ ];
extern SpritePartCommand scene_sprite_draw_list[];
extern s16 scene_sprite_x_history[ 64 ];
extern s16 scene_sprite_y_history[ 64 ];
extern u8 scene_variant_texture_resource_0[ 8 ];
extern u8 scene_variant_texture_resource_1[ 8 ];
extern u8 scene_variant_texture_resource_2[ 8 ];
extern u8 scene_variant_texture_resource_3[ 8 ];
extern u8 scene_variant_texture_resource_4[ 8 ];
extern u8 scene_variant_texture_resource_5[ 8 ];
extern u8 scene_variant_texture_resource_6[ 8 ];
extern u8 scene_variant_texture_resource_7[ 8 ];
extern u8 scene_variant_texture_resource_8[ 8 ];
extern s32 script_command_resource_indices[ 32 ];
extern struct WindowModel scrolling_window_display_storage[];
extern ObjectNodeHeader scrolling_window_node_storage[]; /* WINDOW_NODE_STORAGE */
extern struct InputRecord *second_house_rank_map_table[];
extern s32 secondary_mode_resource_table;
extern u8 secondary_packet_limit_indices[ 256 ];
extern u8 selection_menu_animation_keys[ ];
extern u8 selection_menu_shade_keys[ ];
extern s32 sequence_header_word[ 4 ];
extern s32 sequence_payload_slot_18[ ];
extern s32 sequence_payload_slot_20[ ];
extern s32 sequence_payload_slot_24[ ];
extern u8 session_reset_default_block[ 10 ];
extern u8 session_reset_default_pair[ 10 ];
/* Table of CD read descriptors; the first entry is the movie overlay. */
extern u32 resource_read_descriptors[2];
extern s8 movie_overlay_loaded;
extern s32 sixteen_sprite_sequence_source[ 4 ];
extern s32 sound_ram_reserved_sizes[ 9 ];
extern s32 sound_stream_primary_marker_address[ 4 ];
extern s32 sound_stream_secondary_marker_address[ 4 ];
extern s16 sprite_depth_amplitude_table[ ];
extern MATRIX sprite_fixed_transform_matrix;
extern s32 sprite_image_read_descriptor[2];
extern s32 sprite_metadata_read_descriptor[2];
extern s32 sprite_scaled_depth_word[ ];
extern u8 sprite_transform_copy_flags[ ];
extern S_800799BC spu_allocation_record_storage[];
extern u16 timed_entity_motion_delta_alias[ ];
extern u16 town_facing_angles[ ];
extern M2C_UNK town_initial_object_resource_0;
extern M2C_UNK town_initial_object_resource_1;
extern M2C_UNK town_initial_object_resource_2;
extern MovieListNode town_movie_descriptor_0;
extern MovieListNode town_movie_descriptor_1;
extern MovieListNode town_movie_descriptor_2;
extern MovieListNode town_movie_descriptor_3;
extern MovieListNode town_movie_descriptor_4;
extern MovieListNode town_movie_descriptor_5;
extern u32 town_movie_primary_resource[2];
extern MovieListNode town_movie_resource_descriptor;
extern u32 town_movie_secondary_resource[2];
extern s32 town_record_capacities[ ];
extern s16 town_saved_sequence_command;
extern s16 town_saved_stream_index;
extern u32 town_scene_resource;
extern M2C_UNK town_scene_setup_resource;
extern u8 town_transition_map_descriptor[ 12 ];
extern u8 transition_data_resource;
extern unsigned char transition_texture_resource[ 12 ];
extern ObjectNodeHeader triggered_cursor_node_storage[]; /* WINDOW_NODE_STORAGE */
extern struct WindowModel triggered_cursor_record_storage[];
extern s32 user_name_window_value[ ];
extern s16 voice_packed_tone[ ];
extern s16 voice_tremolo_left_volume_alias[ 8 ];
extern s32 vram_row_upload_cache[ 128 ];
extern u8 window_overlay_default_render_data[ ];
extern u16 window_overlay_field_12_values[ ];
extern u16 window_overlay_field_2e_values[ ];
extern u16 window_overlay_field_36_values[ ];
extern s16 window_overlay_model_values[ ];
extern const WindowParameters window_overlay_parameter_template[];
extern void *window_overlay_render_variants[ ];


/* Imported data with no C definition (decision 74), formerly one-symbol headers. */
/* The first word at 0x800737C0 is the setup guard. Padding retains the
 * retail hi/lo addressing for this large-data compiler view. */
typedef struct AudioTimerSetupGuard {
    s32 value;
    s32 pad[2];
} AudioTimerSetupGuard;

extern AudioTimerSetupGuard audio_timer_setup_guard;
/* The timer-update enable flag at 0x80073824 is one word. Padding retains
 * retail hi/lo addressing in the two functions that access it. */
typedef struct AudioTimerUpdateEnabled {
    s32 value;
    s32 pad[2];
} AudioTimerUpdateEnabled;

extern AudioTimerUpdateEnabled audio_timer_update_enabled;
/* The first word at 0x80085F98 is the audio update guard. The trailing
 * compiler-view padding retains retail hi/lo addressing for its users. */
typedef struct AudioUpdateGuard {
    s32 value;
    s32 pad[3];
} AudioUpdateGuard;

extern AudioUpdateGuard audio_update_guard;
/* Neutral textured quad command and color word at 0x80083208. */
extern s32 default_textured_quad_color[];
/* Resident SLUS facing angle at 0x80083228, read as a signed halfword. */
extern s16 view_facing_angle_alias;
/* Halfword coordinates copied from game work and scaled for town windows. */
extern u16 scaled_window_quad_points[24];

extern s32 spu_address_alignment;
extern s32 spu_address_alignment_enabled;
extern s32 spu_address_alignment_mask;
extern s32 spu_transfer_complete;

#endif
