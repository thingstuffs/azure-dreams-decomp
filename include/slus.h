#ifndef SLUS_H
#define SLUS_H
#include "engine/graphics/sprite_animation.h"
#include "slus/stream_cue.h"
#include "sdk/libspu.h"

struct MenuSelectionBody;
struct AnimatedSelectionMenuBody;
struct ObjectNodeHeader;
/* Prototypes of the functions defined in src/slus/. */

#include "common.h"
#include "shared/sound_volume.h"
#include "slus/utility_hooks.h"

struct DungeonItemEntry;
struct ColorCommand;
struct RECT;
struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
struct SpritePartTexture;
struct Dst;
struct Elem;
struct MessageWindow;
struct ScriptController;
struct FrameNode;
struct FrameState;
struct ItemMenuPart;
struct VtableObj;
struct SpriteBundle;
struct AnimatedPanelLink;
struct MenuSelectionWidgets;

/* code.c */
void initialize_memory_card_services(s32 enable_pad);
void copy_words_forward(void *dst, const void *src, int count);
void swap_int_values(int *left, int *right);
#include "shared/slus_cd_callback.h"
int identity_int(int value);
void wait_512_vertical_syncs(void);
void pack_tagged_resource_descriptor(int tag, int id, int *descriptor, int value);
void push_node_onto_free_list(struct ObjectNodeHeader *node);
void flag_all_active_nodes(void);
int count_null_terminated_pointers(void **entries);
void append_terminated_runtime_word(void (*value)(void));
#include "shared/timed_stream.h"
void apply_actor_template_and_class(struct ActorRecord *entity, int species, struct DungeonItemEntry *item);
int draw_linked_lit_meshes(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
short draw_linked_sprites_and_narrow_result(void *payload, struct ObjectPosition *coords, struct SpriteFrameState *sprite);
void clear_sprite_work_table(void);
void *get_sprite_resource_slot_buffer(s32 index);
u16 *get_image_palette_address(u16 *image);
s32 get_resource_block_index_from_address(struct SpriteBundle *address);
void load_default_object_palette(short index);
int load_wand_palette(short index);
void load_equipment_change_palette(short index);
struct SpriteBundle **load_town_sprite_bundle(void);
struct SpriteBundle **load_alternate_town_sprite_bundle(void);
void *read_display_spacing_word(int index);
s32 read_display_spacing_byte(s32 index);
s32 count_nonzero_word_prefix(u16 **entries, s32 limit);
void append_linked_chain(struct ItemMenuPart *tail, struct ItemMenuPart *node);
int is_type_twenty(int type);
s32 get_enabled_record_flag_priority(struct ActorRecord *actor);
void get_item_name(struct DungeonItemEntry *item);
int read_item_category_flag_ten(struct DungeonItemEntry *item);
int get_low_flag_priority(int flags);
int set_flag_and_return_success(int *flag);
void initialize_packet_pair_from_record(struct ColorCommand *line, const struct RECT *rect);
int advance_index_with_single_wrap(int index, int delta, int limit);
#include "slus/menu_count_template.h"
int read_second_argument_scaled_byte(s32 unused_value, struct DungeonItemEntry *item);
s32 get_item_sell_money(struct DungeonItemEntry *item);
s32 get_item_buy_money(struct DungeonItemEntry *item);
void clear_floor_resource_state_table(void);
int compare_int_values(int *left, int *right);
s32 count_pointer_list_entries(struct DungeonItemEntry **entries);
int compare_mapped_leading_bytes(unsigned char **left, unsigned char **right);
void sort_with_comparator(void *base, s32 count, s32 size, s32 (*compar)(u8 *, u8 *));
void create_single_callback_payload(unsigned long unused_value);
struct ObjectNodeHeader *find_active_list_node(struct ObjectNodeHeader *target);
void submit_global_cd_command_six(void);
void load_bin_nametwin(void);
void *create_item_view_without_event(struct ObjectNodeHeader *owner, char *item_text);
void initialize_scaled_entry_cursor(FrameState *stream, FrameNode *node, void **cursor);
struct DisplayCommand;
struct DisplayCommand *advance_packed_record_by_type(struct DisplayCommand *command);
void glyph_id_to_rect(u32 glyph_id, u8 *rect);
void set_descriptor_grid_byte_coordinates(struct SpritePartTexture *glyph, int width, int height, int column, int row);
void set_message_mode(int value);
void reset_message_command_queue(void);
void clear_win_sw0_resident_bit(void);
void set_glyph_style_index(struct SpritePartTexture *glyph, int index);
unsigned char *read_decimal_digit_value(unsigned char *text, int *digit);
void format_reversed_decimal_space_padded(int value, unsigned short width, char *buf);
void noop_release_notification(void *text);
void flag_optional_object_for_removal(void *object);
void flag_optional_object_for_removal_b(unsigned short *object);
void noop_display_setup_hook(void);
void clear_card_server_initialized_flag(void);

#include "slus/resource_transition_task.h"
struct SevenEntryMenuBackdropBody;
void build_menu_backdrop_display_buffers(struct SevenEntryMenuBackdropBody *backdrop);
void *link_menu_backdrop_display_nodes(struct AnimatedPanelLink **entries);
void set_menu_backdrop_owner(struct ObjectNodeHeader **dest, struct ObjectNodeHeader *owner);
void noop_selection_menu_animation_idle(struct AnimatedSelectionMenuBody *unused);
void initialize_menu_record_value(struct AnimatedSelectionMenuBody *menu);
struct ActorRecord *read_selected_menu_entry_word(struct ObjectNodeHeader *object);
s32 resolve_selected_menu_entry(struct ObjectNodeHeader *object);
void handle_selection_menu_object_input(struct MenuSelectionBody *menu);
void invoke_leading_object_callback(struct VtableObj *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void *link_selection_menu_entries(struct MenuSelectionWidgets *entries);
struct ObjectNodeHeader *submit_enabled_saved_display_value(struct ObjectNodeHeader *unused_owner, s32 unused_argument);
void run_town_movie_callbacks(void);
void run_town_transition_callbacks(void);
void load_direct_resource_descriptor(void);
struct CdReadCommand;
void submit_cd_command_six_and_drain(struct CdReadCommand *descriptor);
short SD_Call(int flags);
void sound_set_cd_playback_volume_scale(s16 value);
void sound_set_voice_gain_scale(s16 value);
int func_800542A4(void);
int select_audio_mode_attenuation(int mode);
void func_800555FC(void);
void func_80055604(void);
void stop_matching_effect_voices(s32 packed_key, s32 packed_channel);
#include "engine/audio/commands.h"
void initialize_audio_ramp_defaults(SoundTask *task);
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
int add_to_sequence_counter(int *counter, int delta);
void noop_sequence_status_hook(u8 status);
void service_audio_timer_callback(void);
void set_audio_timer_state(int value);
void run_enabled_sound_sequence_update(void);
void audio_disable_mono_mix(void);
void noop_audio_init_hook(u8 *unused_data, s32 unused_arg1, s32 unused_arg2);
void shut_down_spu_audio(void);
void set_sound_flag_update_suppression(short value);
void flush_pending_sound_voice_flags(void);
void enable_spu_reverb(void);
int set_reverb_depth(short x, short y);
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
void dispatch_audio_driver_halfword_flags(s32 value);
void initialize_spu_default(void);
void _spu_FsetDelayW(void);
void _spu_FsetDelayR(void);
void set_dma_channel_4_callback(void (*callback)(void));
s32 is_tone_parameter_flag_set(void);
s32 set_reverb_voice_mask(s32 first, s32 second);
s32 get_reverb_voice_mask(void);
void apply_voice_attributes_and_key_on(struct SpuVoiceAttr_ *attributes);

/* code2.c */
void set_scene_phase_callback(void (*value)(void));
void reset_scene_frame_callback_list(void);
void bind_view_triplet_source(void *source);
void initialize_timed_motion_step(unsigned short countdown, unsigned int amount);
struct Vec3s;
void bind_global_triplet_source(struct Vec3s *source);
int audio_enable_mono_mix(void);
void audio_set_all_track_tempo_steps(int unused, int value);
void set_current_and_previous_menu_selection(struct ObjectNodeHeader *object, s32 value);
int cancel_pending_sound_selection(void);
void invalidate_four_sprite_resource_slots(void);
const char *monster_get_species_name_text(int index);
void clear_vram_row_upload_cache(void);
void item_clear_recorded_category_pair(int first_value, int second_value);
void scene_save_previous_mode_and_reset_callbacks(void);
s32 select_display_spacing_table_entry(s32 index, s32 count);
void load_secondary_optional_resource_descriptor(void);
u8 get_previous_cd_command(void);
void audio_disable_reverb(void);
int audio_get_channel_pan(int unused, short index);
int audio_get_channel_pitch_bend(int unused, short index);
void audio_set_channel_pitch_bend_value(s32 unused, s16 index, s32 value);
void resource_load_current_optional_descriptor(void);

/* konami_runtime_directory.c */
s32 find_runtime_table_key_index(void *key);
s32 find_or_load_runtime_resource_key(void *key);
void initialize_runtime_resource_directory(void);

/* konami_runtime_w_80034EC4.c */
void initialize_script_controller(struct ScriptController *controller);

/* konami_runtime_w_80038AB8.c */
s32 interpret_script_opcodes(struct MessageWindow *window, struct ScriptController *controller);

/* konami_runtime_w_80038C40.c */
s32 is_message_byte_in_lookup_set(s8 value);

/* sound_dma_lifecycle.c */
s32 _spu_init(s32 warm);
#include "engine/audio/spu/sound_transfer_frontends.h"
void _spu_FiDMA(void);
void _spu_Fr_(s32 ram_address, s16 spu_address, s32 block_count);
void _spu_Fw1ts(void);

/* sound_key_buffer.c */
u32 update_spu_register_pair(s32 mode, u32 value, s32 low_index, s32 high_index);

/* sound_streaming_transfer.c */
s32 SpuClearReverbWorkArea(s32 voice);

/* w_8003E34C.c */
void reset_cd_command_retry_state(void);

/* w_8003E4FC.c */
#include "modules/control_cd.h"
s32 func_8003E4FC(s32 event_code, void *event_data, s32 payload);

/* w_8003E758.c */
void service_cd_command_queue(void);

/* w_8003F368.c */
s32 query_validated_cd_sector_with_retry(void);

/* w_8003F5AC.c */
s32 get_cd_flags_with_retry_bit(void);

/* w_8003F624.c */
void cd_set_mode_with_retry(void);

/* w_80041094.c */
void request_scene_state_with_parameters(u16 notify_value, s16 state_10, s16 state_12, s16 state_14, s32 state_16);

/* w_80041134.c */
void remove_runtime_callback(void (*value)(void));

/* w_80049E88.c */
s32 select_mapped_object_status_code(struct ActorRecord *actor);

/* w_8004DCA8.c */
void register_message_command_object(const char *text);

/* w_8004DCEC.c */
void call_message_mode_handler(void);

/* w_8004DD2C.c */
void submit_script_with_registered_context(const char *text);

/* w_8004DDE4.c */
void build_object_registration_script(const char *text);

/* w_8004DE88.c */
void dispatch_control_coded_message(char *message);

/* w_8004DF8C.c */
void dispatch_control_string_with_suffix(const char *text);

/* w_8004E130.c */
void enqueue_script_message_command(void);

/* w_8004EF90.c */
void *build_ellipse_glow_commands(void *cursor);

/* w_8004EFF4.c */
void *build_menu_backdrop_corner_glow(void *cursor);

/* w_8004F068.c */
void *build_menu_backdrop_corner_glow_mirrored(void *cursor);

/* w_80050DA8.c */
void begin_selection_menu_teardown_and_fade(struct ObjectNodeHeader *object);

/* w_80050E20.c */
void destroy_selection_menu_and_release_owner(struct ObjectNodeHeader *object);

/* w_80053EF0.c */
/* mode 1: the sequence, 4: the stream. Returns 0 when idle and -1 for another mode; likely 1 while it plays, 2 when paused or ready, 3 while a start is pending. */
s32 read_sound_mode_blocking_status(s32 mode);

/* w_8005ACDC.c */
void drain_ready_sound_voice_flags(void);

/* w_8005AE08.c */
s16 allocate_sequence_bank_slot(u32 *header, s32 sequence_id);

/* Data declarations. */
#include "engine/scene/cd_state.h"
#include "slus/sort_rank_81540.h"
extern u8 indexed_byte_table_count_plus_five;
extern u8 indexed_byte_table_double_count_plus_five;
extern s32 message_handler_mode;
extern s32 message_output_control_word;
extern s32 runtime_directory_entry_count;
#include "slus/saved_value_b98.h"

int main(void);

int count_tagged_records(struct SpritePartTexture *commands);

struct Source_827C;
struct Source_827C *bind_sprite_resource_slot_record(struct Source_827C *node, short entry_id);

#endif
