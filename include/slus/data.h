#ifndef SLUS_DATA_H
#define SLUS_DATA_H
struct ResourceTransitionBody;
/* Data declarations for this image. */

#include "common.h"
#include "sdk/libgpu_types.h"
#include "shared/sprite_part_command.h"
#include "shared/sprite_source.h"
#include "sdk/libgte_matrix.h"
#include "m2c_compat.h"
#include "shared/game_work.h"
#include "shared/resident_resources.h"
#include "shared/movie_list.h"
#include "shared/sprite_frame_state.h"
#include "shared/sound_state.h"
#include "sdk/libspu.h"
#include "slus/window_choice_data.h"
#include "engine/window/params.h"
#include "engine/scene/command_words.h"
#include "engine/effect/cd_sequence.h"

struct AudioSelectionBlock;
struct InputRecord;
struct WindowModel;
struct RECT;

/* Data declarations. */
/* Packed default color shared by the resident primitive builders. */
extern SpriteColor shared_primitive_color;
/* Resident slots registered by register_sprite_slot and drained by flush_sprite_resource_slots. */
extern SpriteFrameState *sprite_resource_pointer_slots[4];
extern MovieListNode town_callbacks_before_sound;
extern MovieListNode town_callbacks_after_sound;
extern u8 scene_string_fallback[];
extern MATRIX sprite_projection_matrix;
void D_800212DC(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern s16 map_change_reset_state[ 5 ];
extern s8 status_code_query_effect_ids[ ];
extern u8 mapped_object_status_codes[ ];
extern MATRIX effect_view_matrix; /* view matrix the effect and linked-sprite renderers compose with; t[2] takes the projection distance or the scaled sprite depth */
extern char *item_description_fallback_texts[ 4 ];
extern unsigned char menu_backdrop_link_indices[ 16 ];
extern unsigned char selection_menu_link_indices[ 16 ];
extern s32 audio_sequence_reset_state;
extern const char message_window_sync_trace_format[];
extern int global_cd_command_six_payload;
extern CdReadCommand secondary_optional_resource_descriptor[2];
extern CdReadCommand primary_optional_resource_descriptor[2];
extern CdReadCommand map_change_optional_resource_descriptor;
extern s32 object_flag_block_loop_alias;
extern u32 object_flag_block_scalar_alias;
extern s32 object_flag_block_store_alias;
extern s32 object_flag_block_tail_alias;
extern u16 frame_counter_halfword_alias[ ];

extern char audio_init_hook_data[]; /* 0x210 bytes set aside at start-up; nothing else uses it */
extern s32 sound_stream_fade_phase;
extern int sequence_tempo_step[ 4 ];
extern char *creature_default_name_pointers[ 3 ];
extern void (*script_indexed_callbacks[])(void); /* script opcode 0x26 calls entry n with no argument and drops its result */
extern SpritePartCommand shared_fade_initial_sprite_commands[1];
extern s32 (**script_group_callback_tables[])(u32); /* per service group: a table of message service handlers */
extern u8 town_map_resource_buffer[ ];
extern u8 upper_frame_packet_limit[ 12 ];
extern u8 lower_frame_packet_limit[ 12 ];
/* WINDOW_NODE_STORAGE: 0x124-byte static storage of one runtime node (the four are 0x124 apart from 0x800820A8);
 * initialize_runtime_node_storage clears 0x49 words, links the leading ObjectNodeHeader and carves the position
 * and sprite records from the tail.  Declared as an unsized array so no .extern size reaches the assembly. */
extern ObjectNodeHeader attached_window_node_storage[]; /* WINDOW_NODE_STORAGE */
extern struct WindowModel attached_window_object_storage[];
extern s16 audio_active_sequence_sub_id;
extern s16 audio_current_bank_slot;
extern s32 audio_event_data_counts[ 16 ];
extern u8 audio_force_center_pan[ 16 ];
extern int audio_pending_channel_flags_alias[ 3 ];
extern u8 audio_sequence_entry_marker[ 12 ];
extern s8 audio_sequence_header_tag[ ];
extern s32 audio_sequence_stream_limit;
extern s32 audio_sequence_task_phase;
extern s32 audio_sequence_active_division;
extern s8 audio_sequence_track_tag[ ];
extern int audio_timer_service_state[ 3 ];
extern u8 audio_staging_storage[ ];
extern s32 audio_timer_event_handle;
extern short audio_voice_drain_suppressed[ 5 ];
extern u8 *mia_initial_speaker_name[];
extern u8 callback_node_storage[ ];
extern u8 cd_command_status_flags[ 1 ];
extern u8 cd_location_second_byte_alias[ 2 ];
extern u8 cd_location_third_byte_alias[ 1 ];
extern u8 cd_read_status_bytes[ 8 ];
extern unsigned char cd_sector_position_result[ 8 ];
extern u32 cd_stream_end_sector[ 3 ];
extern void *cursor_variant_sprite_sources[ ];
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
extern s16 cursor_mode_y_offsets[];
extern struct WindowModel default_window_model_storage;
extern ObjectNodeHeader default_window_node_storage[]; /* WINDOW_NODE_STORAGE */
extern CdReadCommand direct_load_resource_descriptor;
extern s32 media_start_sectors[ ];
extern u8 entity_class_lookup[ 9 ];
extern s32 entity_cubic_table_constant[ 3 ];
extern struct SpriteSourceEntry flagged_effect_source_0[5];
extern struct SpriteSourceEntry flagged_effect_source_1[5];
extern const u8 *frame_packet_limit_pointers[3];
extern GameView game_view_state_alias;
extern s32 packed_glyph_rectangles[ ];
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
extern CdReadCommand *indexed_resource_packages[ ];
#include "slus/indexed_sprite_bundle_data.h"
extern struct SpritePartCommand *display_icon_commands[ 256 ];
extern char *item_name_suffix_texts[ ];
extern char *item_text_checked_fallback_pair[ 4 ];
extern char *item_text_default_fallback_pair[ 4 ];
extern s32 item_value_multipliers[ ];
extern SpriteBundle **loaded_sprite_bundle_attributes;
extern s16 map_change_pending[ 5 ];
extern u8 menu_leaf_template_0[ 12 ];
extern u8 menu_leaf_template_1[ 12 ];
extern u8 menu_leaf_template_2[ 12 ];
extern u8 menu_leaf_template_3[ 12 ];
extern u8 menu_leaf_template_4[ 12 ];
extern u8 selection_cursor_commands[ 12 ];
extern u8 menu_leaf_variant_template_0[ 12 ];
extern u8 menu_leaf_variant_template_1[ 12 ];
extern u8 menu_object_pointer_order[ ];
extern u8 menu_state_callback_flags[ ];
extern char message_appended_suffix[ ];
extern u8 cd_cue_defaults_by_target_slot[ ];
extern u8 message_mode_row_counts[ ];
extern u8 message_mode_work_buffer[ 2 ];
extern s32 message_primary_output_control_word;
extern s32 message_row_heights[ ];
extern const char message_window_audio_sync_format[];
extern s32 movie_frame_control;
extern s32 movie_start_sector;
extern s32 (*preferred_draw_callbacks[ ])();
extern s32 ellipse_glow_center_color[ 4 ];
extern s32 ellipse_glow_extent[ 4 ];
extern u32 ellipse_glow_edge_color[ 4 ];
extern s32 corner_glow_center_color[ ];
extern s32 corner_glow_extent[ ];
extern s32 corner_glow_edge_color[ ];
/* Three adjacent imported words; only the first word at each name is used. The padding is on purpose: without
 * the 12-byte size the access does not match. */
typedef struct BackdropGlowWord {
    s32 value;
    u8 pad_04[8];
} BackdropGlowWord;

extern BackdropGlowWord mirrored_corner_glow_center_color;
extern BackdropGlowWord mirrored_corner_glow_extent;
extern BackdropGlowWord mirrored_corner_glow_edge_color;
extern SVECTOR object_render_rotation_angles;
extern u8 orbit_motion_sprite_source[ 12 ];
extern SpriteColor panel_gradient_primitive_template[1];
extern RECT panel_primary_primitive_template[1];
extern s16 selection_reverb_depths[ ] [ 16 ];
extern s32 primary_mode_resource_table;
extern u8 patterned_icon_indices[ 16 ];
extern u16 primary_voice_volume_scale_alias[ 8 ];
#include "engine/text.h"
#include "slus/command_slots_81554.h"
extern u8 record_sort_key_weights[ 256 ];
extern ResidentBitmapEntry resident_bitmap_key_map[ ];
extern u8 *kewne_speaker_name[];
extern u8 *speaker_name_table[];
extern u16 resident_byte_lookup_keys[ ];
extern u8 resident_byte_lookup_values[ ];
extern RECT resource_directory_upload_rectangles[];
extern s8 resource_sentinel_keys[ ];
extern struct SpeakerResourceEntry *resource_sentinel_values[];
extern char *dungeon_creature_default_names[ 3 ];
extern struct WindowModel runtime_object_pool[];
extern u8 runtime_pool_service_script[ ];
extern u8 saved_option_toggle_flags;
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
extern u8 unpatterned_icon_indices[ 256 ];
extern u8 selection_menu_animation_keys[][3];
extern u8 selection_menu_shade_keys[ ];
extern s32 sequence_header_word;
extern u8 session_default_kewne_name[ 10 ];
extern u8 session_default_player_name[ 10 ];
/* Two words describing the CD read for the movie overlay. */
extern u32 resource_read_descriptors[2];
extern s8 movie_overlay_loaded;
extern CdCueSequenceFrame sixteen_sprite_sequence_source[];
extern s32 sound_ram_reserved_sizes[ 9 ];
/* Stream buffer 0 holds the selection data used to build the sequence pointer table. */
extern struct AudioSelectionBlock sound_stream_primary_marker_address;
extern struct AudioSelectionBlock sound_stream_secondary_marker_address; /* of stream buffer 1 */
extern s16 sprite_copy_offset_amplitudes[ ];
extern MATRIX sprite_fixed_transform_matrix;
extern CdReadCommand sprite_image_read_descriptor;
extern CdReadCommand sprite_metadata_read_descriptor;
extern s32 sprite_scaled_depth_word[ ];
extern u8 sprite_transform_copy_flags[ ];
extern SpuRamBlock spu_allocation_record_storage[];
extern u16 timed_entity_motion_delta_alias[ ];
extern u16 town_facing_angles[ ];
extern CdReadCommand town_initial_object_resource_0;
extern CdReadCommand town_initial_object_resource_1;
extern CdReadCommand town_initial_object_resource_2;
extern MovieListNode setup_town_scene_callback;
extern MovieListNode init_town_runtime_sleep_callback;
extern MovieListNode init_town_runtime_callback;
extern MovieListNode init_town_runtime_with_sequence_callback;
extern MovieListNode init_town_runtime_with_sound_effect_callback;
extern MovieListNode load_town_start_resources_callback;
extern CdReadCommand town_movie_primary_resource;
extern MovieListNode move_town_vram_strip_callback;
extern CdReadCommand town_movie_secondary_resource;
extern s32 town_record_capacities[ ];
extern s16 town_saved_sequence_command;
extern s16 town_saved_stream_index;
extern CdReadCommand town_scene_resource;
extern CdReadCommand town_scene_setup_resource;
extern struct InputRecord town_transition_map_descriptor;
extern CdReadCommand transition_data_resource;
extern CdReadCommand transition_texture_resource;
extern ObjectNodeHeader triggered_cursor_node_storage[]; /* WINDOW_NODE_STORAGE */
extern struct WindowModel triggered_cursor_record_storage[];
extern s32 user_name_window_value[ ];
extern s16 voice_packed_tone[ ];
extern s16 voice_tremolo_left_volume_alias[ 8 ];
extern s32 vram_row_upload_cache[ 128 ];
extern SpritePartCommand window_overlay_default_render_data[];
extern u16 window_overlay_textured_heights[ ];
extern u16 window_overlay_gradient_heights[ ];
extern u16 window_overlay_gradient_texture_heights[ ];
extern s16 window_overlay_y_translations[ ];
extern const WindowParameters window_overlay_parameter_template[];
extern void *window_overlay_render_variants[ ];

/* Imported data that no C file defines. */
extern s32 audio_timer_setup_guard;
/* The timer update enable flag is one word. The padding is on purpose: without it the two functions that read the flag
 * do not match. */
typedef struct AudioTimerUpdateEnabled {
    s32 value;
    s32 pad[2];
} AudioTimerUpdateEnabled;

extern AudioTimerUpdateEnabled audio_timer_update_enabled;
extern s32 audio_update_guard;
/* Neutral textured quad command and color word at 0x80083208. */
extern s32 default_textured_quad_color[];
/* Resident SLUS facing angle at 0x80083228, read as a signed halfword. */
extern s16 view_facing_angle_alias;
/* Halfword coordinates copied from game work and scaled for town windows. */
extern u16 scaled_window_quad_points[24];


extern u8 opening_step_icon_ids[];

/* audio_update_guard prevents timer callbacks from entering a sound update in progress. */
enum AudioUpdateGuard {
    AUDIO_UPDATE_IDLE = 0, /* No sound update is in progress */
    AUDIO_UPDATE_BUSY = 1, /* Timer ticks leave the sequencer and the voices alone */
};

/* audio_sequence_stream_limit bounds reads until a format supplies its own end position. */
enum SequenceStreamLimit {
    SEQUENCE_RESIDENT_LIMIT = 0xC000, /* Set the initial read limit for the resident sequence */
    SEQUENCE_MARKER_SCAN_LIMIT = 0x10000, /* Read limit until the end marker of the sequence is known */
};

/* The low two bits select an initial heading from town_facing_angles. */
enum TownFacingIndex {
    TOWN_FACING_INDEX_MASK = 3, /* Keep the facing index within the four town headings */
};

#endif
