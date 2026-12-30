#ifndef SLUS_H
#define SLUS_H
#include "engine/graphics/sprite_animation.h"
#include "slus/stream_cue.h"
#include "sdk/libspu.h"

union CommandSlot;
struct MenuSelectionBody;
struct AnimatedSelectionMenuBody;
struct ObjectNodeHeader;
/* Prototypes of small routines of the executable; they are defined under src/engine/. */

#include "common.h"
#include "shared/sound_volume.h"
#include "slus/utility_hooks.h"
#include "shared/audio_commands.h"

struct DungeonItemEntry;
struct ColorCommand;
struct RECT;
struct ActorRecord;
struct ObjectPosition;
struct LitMeshSprite;
struct SpriteFrameState;
union SequenceData;
struct SpritePartTexture;
struct SpritePartTextureRect;
struct SpriteSheetImage;
struct Dst;
struct Elem;
struct MessageWindow;
struct ScriptController;
struct FrameNode;
struct FrameState;
struct ItemMenuPart;
struct SpriteBundle;
struct AnimatedPanelLink;
struct MenuSelectionWidgets;
struct MenuDisplayNode;

void init_memory_card_services(s32 enable_pad);
void copy_words_forward(void *dst, const void *src, int count);
void swap_int_values(int *left, int *right);
#include "shared/slus_cd_callback.h"
int identity_int(int value);
void wait_512_vertical_syncs(void);
struct CdReadCommand;
void pack_tagged_resource_descriptor(int sector_count, void *destination, struct CdReadCommand *descriptor,
                                     int start_sector);
void push_node_onto_free_list(struct ObjectNodeHeader *node);
void flag_all_active_nodes(void);
int count_null_terminated_pointers(void **entries);
void append_frame_callback(void (*callback)(void));
#include "shared/timed_stream.h"
void apply_actor_template_and_class(struct ActorRecord *entity, int species, struct DungeonItemEntry *item);
int draw_linked_lit_meshes(void *object, struct ObjectPosition *position, struct LitMeshSprite *mesh);
short draw_linked_sprites_and_narrow_result(void *payload, struct ObjectPosition *position,
                                            struct SpriteFrameState *sprite);
void clear_sprite_work_table(void);
void *get_sprite_resource_slot_buffer(s32 index);
u16 *get_image_palette_address(struct SpriteSheetImage *image);
s32 get_resource_block_index_from_address(struct SpriteBundle *address);
void load_default_object_palette(short index);
int load_wand_palette(short index);
void load_equipment_change_palette(short index);
void *get_opening_icon_handler(int index);
s32 get_opening_icon_height(s32 index);
s32 count_nonzero_word_prefix(void **entries, s32 limit);
void append_linked_chain(struct ItemMenuPart *tail, struct ItemMenuPart *node);
int is_lifted_familiar_index(int familiar_index);
s32 get_actor_element_priority(struct ActorRecord *actor);
void submit_item_description(struct DungeonItemEntry *item);
int read_item_category_flag_ten(struct DungeonItemEntry *item);
int get_low_flag_priority(int flags);
int set_flag_and_return_success(int *flag);
void init_packet_pair_from_record(struct ColorCommand *line, const struct RECT *rect);
int advance_index_with_single_wrap(int index, int delta, int limit);
#include "slus/menu_count_template.h"
int read_second_argument_scaled_byte(s32 unused_value, struct DungeonItemEntry *item);
s32 get_item_sell_money(struct DungeonItemEntry *item);
s32 get_item_buy_money(struct DungeonItemEntry *item);
void clear_item_data_slot_keys(void);
int compare_int_values(void *left, void *right);
s32 count_pointer_list_entries(struct DungeonItemEntry **entries);
int compare_mapped_leading_bytes(void *left, void *right);
void sort_with_comparator(void *base, s32 count, s32 size, s32 (*compar)(void *, void *));
void create_node_without_callback(unsigned long unused_value);
struct ObjectNodeHeader *find_active_list_node(struct ObjectNodeHeader *target);
void submit_global_cd_command_six(void);
void load_bin_nametwin(void);
void *create_item_view_without_event(struct ObjectNodeHeader *owner, char *item_text);
void init_scaled_entry_cursor(FrameState *stream, FrameNode *node, void **output);
struct DisplayCommand;
struct DisplayCommand *advance_packed_record_by_type(struct DisplayCommand *command);
void glyph_id_to_rect(u32 glyph_id, struct SpritePartTextureRect *rect);
void set_descriptor_grid_byte_coordinates(struct SpritePartTexture *glyph, int text_column, int text_row,
                                          int column_spacing, int extra_line_spacing);
void set_message_mode(int value);
void reset_message_command_queue(void);
void clear_win_sw0_resident_bit(void);
void set_glyph_style_index(struct SpritePartTexture *glyph, int index);
char *read_decimal_digit_value(char *text, int *digit);
void format_reversed_decimal_space_padded(int value, unsigned short width, char *buf);
void noop_release_notification(struct SpritePartTexture *glyphs);
void flag_optional_object_for_removal(struct SpritePartTexture *glyphs);
void flag_optional_object_for_removal_b(unsigned short *object);
void noop_display_setup_hook(void);
void clear_card_server_initialized_flag(void);

#include "slus/resource_transition_task.h"
struct SevenEntryMenuBackdropBody;
void build_menu_backdrop_display_buffers(struct SevenEntryMenuBackdropBody *backdrop);
void *link_menu_backdrop_display_nodes(struct AnimatedPanelLink **entries);
void set_menu_backdrop_owner(struct ObjectNodeHeader **dest, struct ObjectNodeHeader *owner);
void noop_selection_menu_animation_idle(struct AnimatedSelectionMenuBody *unused);
void init_menu_record_value(struct AnimatedSelectionMenuBody *menu);
struct ActorRecord *read_selected_menu_entry_word(struct ObjectNodeHeader *object);
s32 resolve_selected_menu_entry(struct ObjectNodeHeader *object);
void handle_selection_menu_object_input(struct MenuSelectionBody *menu, struct ObjectPosition *unused_position,
                                        struct MenuDisplayNode *unused_gauge);
void invoke_leading_object_callback(struct MenuSelectionBody *menu, struct ObjectPosition *position,
                                    struct MenuDisplayNode *gauge);
void *link_selection_menu_entries(struct MenuSelectionWidgets *entries);
struct ObjectNodeHeader *create_selection_menu_with_saved_value(struct ObjectNodeHeader *unused_owner,
                                                                s32 unused_argument);
void run_town_callbacks_before_sound(void);
void run_town_callbacks_after_sound(void);
void load_direct_resource_descriptor(void);
struct CdReadCommand;
void submit_cd_command_six_and_drain(struct CdReadCommand *descriptor);
void sound_set_cd_playback_volume_scale(s16 volume_scale);
void sound_set_voice_gain_scale(s16 value);
int func_800542A4(void);
int select_audio_mode_attenuation(int mode);
void func_800555FC(void);
void func_80055604(void);
void stop_matching_effect_voices(s32 packed_key, s32 note_pitch);
#include "engine/audio/commands.h"
void init_audio_ramp_defaults(SoundTask *task);
void func_80055CEC(void);
void func_80055E6C(void);
void noop_voice_start_notification(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3, s32 unused_arg4);
void noop_channel_control_notification(s32 kind, s32 channel, s32 value);
void func_80056D3C(void);
void noop_midi_aftertouch(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2);
void noop_midi_channel_pressure(s32 unused_arg0, s32 unused_arg1);
void tick_enabled_sequence_tracks(void);
void func_800587F8(void);
unsigned int pack_big_endian_word(int byte_3, int byte_2, int byte_1, int byte_0);
int pack_big_endian_halfword(int high, int low);
int add_to_sequence_counter(u32 *counter, int delta);
void noop_sequence_status_hook(u8 status);
void service_audio_timer_callback(void);
void set_audio_timer_state(int value);
void run_enabled_sound_sequence_update(void);
void audio_disable_mono_mix(void);
void noop_audio_init_hook(char *unused_table, s16 unused_1, s16 unused_2);
void shut_down_spu_audio(void);
void set_sound_flag_update_suppression(short value);
void flush_pending_sound_voice_flags(void);
void enable_spu_reverb(void);
int set_reverb_depth(short left_depth, short right_depth);
int read_sequence_tempo_step(void);
void set_audio_channel_volume_control(int unused, short index, int value);
void set_audio_channel_pan_control(int unused, short index, int value);
void func_8005C980(void);
void func_8005C988(void);
void func_8005C990(void);
void func_8005C998(void);
void func_8005C9A0(void);
void set_spu_master_volume_pair(s16 first, s16 second);
void reset_and_release_audio_sequence_banks(void);
void submit_audio_driver_byte_command(s32 first, s32 second, s32 third);
void submit_audio_driver_scaled_pair(unsigned char code, short first, short second);
void key_off_all_configured_voices(s32 value);

void set_scene_phase_callback(void (*update)(void));
void reset_scene_frame_callback_list(void);
void bind_view_triplet_source(void *source);
void start_camera_shake(unsigned short countdown, unsigned int amplitude);
struct Vec3s;
void bind_camera_position_vector_source(struct Vec3s *source);
int audio_enable_mono_mix(void);
void audio_set_all_track_tempo_steps(int unused, int tempo);
void set_current_and_previous_menu_selection(struct ObjectNodeHeader *object, s32 selection);
int cancel_pending_sound_selection(void);
void invalidate_monster_status_cache(void);
const char *monster_get_species_name_text(int index);
void clear_vram_row_upload_cache(void);
void item_clear_recorded_category_pair(int kind, int subtype);
void save_previous_scene_and_load_next(void);
s32 select_opening_icon_frame(s32 index, s32 count);
void load_secondary_optional_resource_descriptor(void);
u8 get_previous_cd_command(void);
void audio_disable_reverb(void);
int audio_get_channel_pan(int unused, short index);
int audio_get_channel_pitch_bend(int unused, short index);
void audio_set_channel_pitch_bend_value(s32 unused, s16 index, s32 value);
void resource_load_current_optional_descriptor(void);

/* resource_directory.c */
s32 find_runtime_table_key_index(struct CdReadCommand *key);
s32 find_or_load_runtime_resource_key(struct CdReadCommand *key);
void init_runtime_resource_directory(void);

/* initialize_script_controller.c */
void init_script_controller(struct ScriptController *controller);

/* interpret_script_opcodes.c */
s32 interpret_script_opcodes(struct MessageWindow *window, struct ScriptController *controller);

/* can_continue_instant_text_at_byte.c */
s32 can_continue_instant_text_at_byte(s8 value);

/* cd_command_queue.c */
void reset_cd_command_retry_state(void);

#include "engine/cd/cd_command_queue.h"
s32 func_8003E4FC(s32 event_code, void *event_data, s32 payload);

void service_cd_command_queue(void);

s32 query_validated_cd_sector_with_retry(void);

s32 get_cd_status_with_stream_start_bit(void);

void cd_set_mode_with_retry(void);

/* request_scene_state_with_parameters.c */
void request_scene_state_with_parameters(u16 scene_id, s16 spawn_x, s16 spawn_y, s16 spawn_z, s32 transition_flags);

/* runtime_callbacks.c */
void remove_runtime_callback(void (*callback)(void));

/* display_icons.c */
s32 select_mapped_object_status_code(struct ActorRecord *actor);

/* message_commands.c */
void append_message_text_pointer(const char *text);

void call_message_mode_handler(void);

void submit_script_with_registered_context(const char *text);

void show_message_and_wait_button(const char *text);

void dispatch_two_choice_message(char *message);

void dispatch_two_choice_message_with_suffix(const char *text);

void enqueue_script_message_command(void);

/* build_ellipse_glow_commands.c */
union CommandSlot *build_ellipse_glow_commands(union CommandSlot *slot);

/* build_menu_backdrop_corner_glow.c */
union CommandSlot *build_menu_backdrop_corner_glow(union CommandSlot *slot);

/* build_menu_backdrop_corner_glow_mirrored.c */
union CommandSlot *build_menu_backdrop_corner_glow_mirrored(union CommandSlot *slot);

/* saved_menu_value.c */
void begin_selection_menu_teardown_and_fade(struct ObjectNodeHeader *object);

void remove_selection_menu_and_owner(struct ObjectNodeHeader *object);

/* read_sound_mode_blocking_status.c */
/* mode 1: the sequence, 4: the stream. Returns 0 when idle and -1 for another mode; 1 while it plays, 2 when paused, 3
 * while it fades out, and SOUND_STATUS_STARTING for a stream that is not yet heard. */
s32 read_sound_mode_blocking_status(s32 mode);

/* finished_voice_cleanup.c */
void key_off_finished_sound_voices(void);

s16 claim_free_sequence_slot(union SequenceData *header, s32 bank_slot);

/* Data declarations. */
#include "engine/scene/cd_state.h"
#include "engine/menu/category_sort.h"

int main(void);

int count_tagged_records(struct SpritePartTexture *commands);

struct ObjectNodeHeader;
struct ObjectNodeHeader *bind_sprite_resource_slot_record(struct ObjectNodeHeader *node, short entry_id);

/* set_message_mode selects the handler used to display subsequent messages. */
enum MessageMode {
    MESSAGE_MODE_EXIT_PROMPT = 0, /* Use the handler for floor exit and elevator confirmations */
    MESSAGE_MODE_MENU = 1, /* Use the handler for menu descriptions, notices and fusion prompts */
    MESSAGE_MODE_FAMILIAR_COMMAND = 2, /* Use the handler for familiar commands, behavior and formation */
};

#endif
