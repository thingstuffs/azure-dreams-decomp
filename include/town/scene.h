#ifndef TOWN_SCENE_H
#define TOWN_SCENE_H

#include "common.h"
#include "town/map/variant_data.h"
#include "shared/town_dispatch_data.h"
#include "town/scene/collision.h"

struct TownObjectSet;
struct TownVec;


/* dispatch_first_failed_entry.c */
s32 dispatch_first_failed_entry(void);

/* select_data_by_cell_code.c */
void *select_data_by_cell_code(s32 input_a, s32 input_b, s32 input_c, s32 input_d);

/* process_town_records.c */
struct TownFlagDependency;
void process_town_records(const struct TownFlagDependency *records, s32 record_count);


/* select_data_for_requested_kind.c */
void *select_data_for_requested_kind(s32 lookup_id, s32 lookup_index, s32 data_kind);

/* dispatch_first_rejected_entry_b.c */
s32 dispatch_first_rejected_entry_b(void);

/* is_next_entry_zero_after_skipping.c */
s32 is_next_entry_zero_after_skipping(s32 list_index);


/* check_progress_against_callback.c */
s32 check_progress_against_callback(void);



void *select_first_or_later_use_value(s32 unused_0, s32 unused_1, s32 selector);
void *return_zero_event_value(s32 unused);
extern void *scene_choice_first_use_pointers[];
extern void *scene_choice_repeat_use_pointers[];

s32 process_entry_and_clear_cell_code(struct TownObjectSet *set, s32 entry_index);

s32 apply_scene_override_flag(struct TownObjectSet *unused_object, s32 unused_check_value);
s32 check_any_entry_matches_predicate(void);
void *lookup_variant_with_special_overrides(struct TownObjectSet *lookup_key, s32 unused, s32 entry_id);
s32 consume_required_flag_once(s32 requiredFlag, s32 completionFlag);
void *select_mode_response_marking_paty_new(s32 unused_0, s32 unused_1, s32 request_type);
s32 *select_response_by_town_state_count(struct TownObjectSet *set, s32 check_value, s32 unused_selector);

void reset_sbs11_flags_and_counter(void);
s32 bump_event_counter_to_three(void);

s32 check_counter_threshold(void);
void subtract_threshold_from_counter(void);

s32 request_handler_state_9(void);
s32 request_handler_command_17(void);

s32 set_indexed_entry_flag_when_dac_flag_set(struct TownObjectSet *set, s32 entry_index);

s32 process_entry_with_script_flag(struct TownObjectSet *set, s32 entry_index);

/* Map-exit callback invoked by change_map. */
struct MapRuntimeState;
struct CdReadCommand;
void reserve_town_monster_load_two(struct MapRuntimeState *unused_transition, struct CdReadCommand *unused_map_data);

/* Complete TOWN callbacks at the validated phase load addresses. */
s32 process_entry_marking_flag_if_nonzero(struct TownObjectSet *set, s32 entry_index);
s32 process_entry_marking_flag_at_five(struct TownObjectSet *set, s32 entry_index);
s32 set_entry_flag_when_enabled(struct TownObjectSet *set, s32 entry_index);
void set_script_flag_sbs32_pad34(void);
void start_race_track_and_clear_flag(void);
void set_active_entry_script_flag(void);
void mark_active_entry_script_flag(void);

s32 process_entry_with_exit_flag(struct TownObjectSet *, s32);

s32 initialize_scene_action_state(struct TownObjectSet *set, s32 value);
s32 update_scene_and_select_action(struct TownObjectSet *set, s32 value);

/* Signed scene-position deltas. */
struct SignedPair16;
void apply_signed_stat_deltas(void *deltas);
void apply_half_step_position_deltas(struct SignedPair16 *deltas);
void apply_position_offset_pair(void *offset_words);
/* Index-returning flag-table dispatchers. */
s32 call_indexed_callback_failed_test(void);
s32 dispatch_first_failed_entry_b(void);

#include "sdk/libgpu_types.h"
/* The two fixed RAM buffers used by scene image transfers. */
#define SCENE_IMAGE_BUFFER_0 ((u32 *)0x80020000)
#define SCENE_IMAGE_BUFFER_1 ((u32 *)0x80024000)
void sb01_over_pull(void);

/* Calls the scene service at +0x258 with value one. */
void call_scene_service_one(void);

/* Return the selected scene text, including flag-selected alternatives. */
char *resolve_scene_entry_text(struct TownObjectSet *set, s32 unused, s32 selection);

/* Return the stored state byte as the word consumed by scene tests. */
s32 get_state_record_byte(void);

/* Callback entry points. */
struct TownObjectSet *get_data_pointer_1691_c(void);
struct ObjectPosition;
struct ObjectNodeHeader;

/* The slot machine of the old minigame program (create_town_hud, update_slot_machine). It allocates through
 * that program's own function (func_800373DC), so the sizes of the allocated bodies are not known. Members
 * are named from what the creator stores and how the updater uses them. */

/* Body of the machine's root node: create_town_hud allocates it, installs update_slot_machine and creates the
 * three reels into reels[]. */
typedef struct SlotMachineBody {
    /* 0x00 */ SceneCollider scene; /* handed to the scene initializer */
    /* 0x18 */ u8 pad_18[0x30];
    /* 0x48 */ const u8 *interaction_script;
    /* 0x4C */ struct ObjectNodeHeader *reels[3]; /* the three reel nodes (bodies SlotReelBody), by reel index */
    /* 0x58 */ s32 payout; /* winnings of the last spin: the sum over the winning lines of payout table x 1000 x bet */
    /* 0x5C */ s16 state; /* 0 reset, 1 waiting until the coin total reaches 1000 and the player is in place,
                          * 2 betting, 3 return the bet after a delay, 4 start the reels, 5 wait for the reels,
                          * 6 stopping the reels and scoring the lines, 7 paying out */
    /* 0x5E */ s16 ticks; /* repeat delay while betting, then the reel being stopped, then the payout tick */
    /* 0x60 */ s16 stop_delay; /* frames before the next reel can be stopped */
    /* 0x62 */ u16 win_flags; /* 0x1 a line of symbol 0, 0x4..0x40 the winning lines; 0x2 is set by each falling coin and cleared by the machine during payout */
    /* 0x64 */ u16 bet; /* coins bet, 1 to 3 */
} SlotMachineBody;

/* Body of the gauge node create_town_hud creates with update callback animate_hud_gauge (installed through its
 * code address D_8052DE94); the creator stores the slot machine at +0. */
typedef struct SlotGaugeBody {
    /* 0x00 */ SlotMachineBody *machine;
    /* 0x04 */ s16 state; /* 0 waiting for the machine's reel start, 1 turning, 2 turning back */
    /* 0x06 */ s16 ticks; /* decremented every update; set to 10 when turning starts, state 1 ends at zero */
    /* 0x08 */ u8 mode_record[0x48]; /* passed to the scene initializer */
    /* 0x50 */ const u8 *interaction_script;
} SlotGaugeBody;

/* Body of a reel node (created by create_town_hud with the reel callback step_tile_column_animation). */
typedef struct SlotReelBody {
    /* 0x00 */ SlotMachineBody *machine;
    /* 0x04 */ s16 state; /* the machine sets 2 to spin and 4 to stop; it waits for 3 before stopping the next */
    /* 0x06 */ u16 counter; /* each odd tick increases the step while starting */
    /* 0x08 */ s16 index; /* reel 0..2 */
    /* 0x0A */ s16 symbol; /* strip position the reel stopped at */
    /* 0x0C */ s16 step; /* rotation per tick, up to 12 */
    /* 0x0E */ s16 angle; /* a wrap at 32 advances the symbol */
} SlotReelBody;

/* Body of a payout coin node: update_slot_machine allocates one per coin paid, installs step_falling_town_object and gives it a
 * falling scene-node record. */
typedef struct SlotPayoutBody {
    /* 0x00 */ SlotMachineBody *machine;
    /* 0x04 */ s16 state; /* the falling coin update advances this through its bounce and collection states */
    /* 0x06 */ s16 timer;
    /* 0x08 */ u8 mode_record[0x48]; /* scene-node record handed to func_8023FA58 */
    /* 0x50 */ const u8 *interaction_script;
    /* 0x54 */ s16 place; /* 2 hundreds, 1 tens, 0 ones: the digit this coin takes off */
} SlotPayoutBody;

void update_slot_machine(SlotMachineBody *self, struct ObjectPosition *position);

#include "town/scene/object.h"

s32 apply_entry_mia_bikou_start(SquareSceneEntry *set, s32 entry_index);
s32 apply_entry_selfi_rescued(SquareSceneEntry *set, s32 entry_index);
s32 apply_checked_entry_selfi_rescued(SquareSceneEntry *set, s32 entry_index);
s32 apply_entry_selfi_got_egg(SquareSceneEntry *set, s32 entry_index);
s32 apply_entry_selfi_all_talk(SquareSceneEntry *set, s32 entry_index);
void *select_square_entry_or_fallback(SquareSceneEntry *set, s32 entry_index, s32 selection);
void *select_square_entry_or_alternate(SquareSceneEntry *set, s32 entry_index, s32 selection);
s32 flag_entry_if_record_eleven(SquareSceneEntry *set, s32 entry_index);
extern TownSceneChoice square_gate_choices[4];
extern TownSceneChoice square_progress_choices[6];
extern TownSceneChoice square_flag_choices[17];
extern TownSceneChoice square_record_choices[4];


/* A terminal scene choice accepts unconditionally and has an argument-free
 * action. The layout is the ordinary 16-byte scene choice record. */
typedef s32 (*TownTerminalPredicate)(void);
typedef s32 (*TownTerminalAction)(void);
typedef u8 *TownTerminalData;
typedef struct {
    TownTerminalPredicate predicate;
    TownTerminalAction action;
    TownTerminalData value;
    s16 script_flag;
    s16 reserved;
} TownTerminalChoice;

/* Street-event opcode 0x4C callbacks. */

/* Functions and data declared for other files. */
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
void func_800C8D34(TownObjectRecord *object, ObjectPosition *context, SpriteFrameState *sprite);
struct SceneCollider;
struct CollisionBounds;
void init_secondary_list_record(struct SceneCollider *collider, ObjectPosition *position, struct CollisionBounds *bounds);

struct SceneCollider *find_overlapping_active_node(struct SceneCollider *origin);

s32 count_listed_enabled_records(void);

void advance_event_dispatch_state(void);
s32 advance_to_next_enabled_entry(void);
s32 apply_selected_entry_values(struct TownObjectSet *set, s32 entry_index);
s32 check_callback_record_bytes(s32 expected_second, s32 expected_first);
s32 count_enabled_town_entries(void);
s32 find_first_enabled_entry_id(void);
u8 *get_special_data_for_low_value_id(s32 id);
s32 process_checked_entry(struct TownObjectSet *set, s32 entryIndex);
s32 select_status_code_from_callback(void);

void dispatch_paired_table_values(void);
void process_flagged_goods_entries(void);

struct SignedPair16;
s32 blend_point_2s_by_signed_weight(struct SignedPair16 *base_point, struct SignedPair16 *other_point,
                                    s32 blend_weight, s32 other_weight, struct SignedPair16 *result_point);
void fetch_scene_position_xy(s16 *xy, s32 handler_arg);


struct UnsignedPair16;
TownSpawnEntry *build_entry_list(s32 entry_index);
TownSpawnEntry *build_selected_entry_output(s32 selected_index);
TownSpawnEntry *build_three_value_block(void);
struct SceneCollider;
struct CollisionBounds;
void init_scene_node_mode_3(struct SceneCollider *collider, struct ObjectPosition *position, struct CollisionBounds *bounds);
void copy_town_record_pair_fields(TownSpawnEntry *dest, const struct UnsignedPair16 *src);
void copy_words(void *dst, void *src, s32 count);
s32 find_entry_index_by_grid_bytes(s32 match_byte_1, s32 match_byte_0);
u8 *get_special_data_by_id(s32 id);
s32 has_matching_entry_result(s32 first_value, s32 second_value);
void invoke_match_callback_or_lookup(void);
s32 *lookup_with_override_fallback(struct TownObjectSet *set, s32 unused, s32 selection);
void post_slot_ready_code(s32 group, s32 slot);
TownSpawnEntry *prepare_stored_value_pair(void);
TownSpawnEntry *prepare_stored_value_block(void);
void print_scene_sequence_number_sno(s32 kind);
void process_flagged_entries_after_header(DungeonItemEntry *entries);
void load_record_list_by_mode(s32 table_index, s32 mode);
s32 has_entry_at_grid_position(s32 grid_y, s32 grid_x);

u8 *select_town_response_data(void);

void init_scene_node_mode_1(struct SceneCollider *collider, struct ObjectPosition *position, struct CollisionBounds *bounds);

#include "shared/town_object.h"
s32 advance_counter_modulo_eight(void);
void advance_town_events_and_dispatch_entry(void);
s32 apply_record_value_when_enabled(struct TownObjectSet *set, s32 entry_index);
void blit_default_rectangle(void);
s32 is_bar_top_flag_set(void);
void init_scene_node_mode_4(struct SceneCollider *collider, struct ObjectPosition *position, struct CollisionBounds *bounds);
void set_dispatch_mode_two(s32 state_input);
s32 find_eligible_entry(struct TownObjectSet *set);
s32 get_linked_record_value(void);
s32 get_min_surface_probe_capped(ObjectPosition *motion, struct TownVec **out_detail);
s32 is_angle_within_tolerance(s32 value_a, s32 value_b);
void *lookup_entry_after_grid_match(struct TownObjectSet *dispatch_context, s32 unused, s32 dispatch_arg);
s32 apply_entry_and_write_flag_range(struct TownObjectSet *set, s32 entry_index);
struct TownObjectSet;
char *select_address_based_input(struct TownObjectSet *unused_set, s32 unused_index);
void *select_data_for_pad82_flag(struct TownObjectSet *unused_set, s32 entry_index, s32 code);
void *select_data_pointer_based_result(void);
s32 *select_item_gift_response(s32 unused_first_value, s32 unused_second_value, s32 unused_code);
void load_fixed_record_list(s32 unused_list_length, s32 unused_record_value);
struct CardDevSlotDetails;
struct ObjectNodeHeader;
void write_value_through_pointer(struct CardDevSlotDetails *panel, struct ObjectNodeHeader *owner);

void fall_to_ground_height(s32 unused, ObjectPosition *position);
void fall_to_height_capped_at_zero(void *unused, ObjectPosition *motion);

struct ScenePositionEntry;
void apply_entry_keyed_values(struct ScenePositionEntry *entryTable, struct TownObjectSet *resource, s32 entryKey);
s32 find_entry_index_or_assert(struct ScenePositionEntry *entries, s32 key);
void *lookup_entry_value_and_set_flag(struct ScenePositionEntry *entries, struct TownObjectSet *set, s32 lookup_key);
void process_flagged_entries_mode_append(TownFlaggedSceneEntryTable *entries);
s32 *select_fallback_when_below_threshold(s32 *input);
/* Address-qualified entries of distinct diagnostic devkit builds. */
s32 is_next_entry_zero_after_skipping_80700ce8(s32 list_index);

struct TownObjectSet *select_alternate_data_for_conditions(s32 **out_data);

/* The request a choice predicate receives; the low six bits of its last byte are the town state value. */
typedef struct TownInput {
    u8 pad_00[3];
    s8 value;
} TownInput;
void initialize_falling_object_sprite(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
s32 match_input_low_bits_to_state(struct TownInput *input);
s32 is_player_in_target_region(void);
s32 find_first_enabled_paired_entry(void);
s32 are_all_checks_set(void);
s32 find_eight_byte_entry_or_assert(struct ScenePositionEntry *entries, s32 entry_id);
struct DungeonItemEntry;
struct DungeonItemEntry *init_sequential_command_records(struct DungeonItemEntry *records);

s32 sum_flagged_terminated_entries(DungeonItemEntry *item, s32 callback_mode);
void update_dependent_entry_ids(s16 checked_id, s16 first_id, s16 second_id);

void initialize_circular_list_head(void);
void init_town_motion_list(void);
void pass_pair_table_values(void);
TownSpawnEntry *populate_and_dispatch_entry_records(TownSpawnEntry *records, void *entries, s32 flags, s32 tag);
s32 select_first_unmet_table_entry(void);

void remove_scene_runtime_callback(void);

TownSpawnEntry *copy_records_with_control_bits(TownSpawnEntry *dst, TownSpawnEntry *src, s32 control_bits, s32 byte_value);
TownSpawnEntry *prepare_selected_entry_buffer(s32 entryIndex);

s32 store_two_record_block_in_mode_ten_entry(TownObjectSet *set, s32 entry_index);

s32 apply_entry_mia_bikou_end(SquareSceneEntry *entry, s32 entry_index);

void change_map_for_sbs11_pad29_event(void);

s32 store_two_record_block_in_mode_seven_entry(TownObjectSet *set, s32 entry_index);

s32 apply_entry_set_mascot2(SquareSceneEntry *entry, s32 entry_index);

void set_speech_balloon_preset_c(void);

/* Tables of scene slots 31, 59 and 82; slot 59 has tables of its own in another routine. */
extern void **slot_31_first_source_table[];

extern PersonDescriptor slot_31_second_source_table[];

extern TownStateHandler slot_31_first_registration_table[];

extern TownIndexedHandler slot_31_second_registration_table[];

void initialize_scene_slot_82(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);

s32 rand_sn(s32 limit);

extern s32 devkit_scene_list_cursor_index;
extern char bar_pad06_message[];
extern char scene_sno_trace_format[];
extern char scene_sno_trace_kind_label[];
extern char scene_sno_trace_flags_label[];
extern char scene_sno_trace_value_label[];
extern u8 temple_scene_record[];
extern u8 D_800181F7[];
extern u8 D_80018FD0[];
extern s32 hospital_cherrl_scene_default_script;
extern s8 bar_pad15_clear_default_script[];
extern s32 hospital_cherrl_first_visit_default_script;
extern u32 item_panel_state_sprite_sources[];


s32 select_next_eligible_wrapped_entry(void);
s32 is_next_entry_zero_after_skipping_b(s32 list_index);
void advance_table_index_by_eight_byte_stride(void);
s32 advance_mia_bikou_counter(TownObjectSet *fallback_arg_a, s32 fallback_arg_b);
void *select_record_by_mode(TownObjectSet *unused_a, s32 unused_b, s32 selector);

void *dispatch_first(struct TownObjectSet *dispatch_value, s32 unused, s32 dispatch_option);

void *func_80017C34(SquareSceneEntry *, s32, s32);
void process_table_pairs_one_three(void);

void *dispatch_through_table_bb_5_c(SquareSceneEntry *, s32, s32);
void *dispatch_through_table_bb_64(SquareSceneEntry *, s32, s32);
void *dispatch_through_table_bb_74(SquareSceneEntry *, s32, s32);
void *dispatch_through_table_bbc_4(SquareSceneEntry *, s32, s32);
void *func_80017B5C(SquareSceneEntry *, s32, s32);
s32 func_80017D74(SquareSceneEntry *, s32);
void *forward_values_to_fixed_data_handler(SquareSceneEntry *, s32, s32);
s32 func_80000760(s32);
s32 func_800006C4(s32);
s32 func_80000754(s32);
void run_record_countdown_follow_up(void *, s32, s32);
void func_80000C8C(void);
s32 apply_stored_value_17974(void);
s32 select_table_entry_zero(void);

/* init_entry_pointers installs the object-set table of the restaurant as scene_current_cell_pointer, and
 * mark_indexed_records_8000 sets bit 0x8000 of flags in each listed row. */
extern struct TownObjectSet restaurant_cell_record_entries[];
void mark_indexed_records_8000(struct TownObjectSet *entries, u8 *entry_indices);

void *select_mode_response_by_kind(s32 unused_0, s32 unused_1, s32 data_kind);

struct TownSpawnEntry;

/* blit_default_rectangle at 0x8001DDA0. */
void blit_nonzero_rectangle_from_table_b(void);

/* Linked copy of process_checked_entry. */
s32 func_80017D48(struct TownObjectSet *, s32);

/* Linked copy of prepare_stored_value_pair. */
struct TownSpawnEntry *func_8001A7E8(void);

/* Linked copy of prepare_selected_entry_buffer. */
struct TownSpawnEntry *func_8001A6D0(s32);

/* Linked copy of invoke_enabled_entry_callback. */
void func_8001DCD4(s32);

/* Linked copy of run_preliminary_callback_count_ten. */
s32 func_8001822C(struct TownObjectSet *, s32);
struct TownObjectSet *get_data_pointer_16400(void);
struct TownObjectSet *get_data_pointer_16_a_0_c(void);

/* Choice predicates of TownSceneChoice.predicate (include/town/scene/object.h), installed by scene data and
 * called by find_first_eligible_entry; each returns zero to select the choice. */
s32 advance_town_scene_finish_early(struct TownObjectSet *kind, s32 entry_index);
s32 store_built_value_block_in_entry(struct TownObjectSet *set, s32 entry_index);
s32 store_current_value_if_state_zero(struct TownObjectSet *set, s32 index);
s32 store_entry_buffer_in_mode_two(struct TownObjectSet *set, s32 entry_index);
s32 store_lookup_in_state_9_entry(struct TownObjectSet *set, s32 entry_index);
s32 store_lookup_in_state_7_entry(struct TownObjectSet *set, s32 entry_index);
s32 store_mode_2_selection_in_entry(struct TownObjectSet *set, s32 entry_index);
s32 store_state_selected_entry_pointer(struct TownObjectSet *set, s32 entry_index);
s32 store_value_in_state_1_record(struct TownObjectSet *set, s32 record_index);

/* Scene routines reached from other files under another name or through a table; declared here so the
 * definitions see one prototype. */
void attach_scene_event_data(void);
void init_first_buffer_pointer(void);
void invoke_enabled_entry_callback(s32 slot_id);
void multiply_array_value_by_eight_and_add_offset(void);
void *point_d_80018e50_at_d_80018ce8(s32 unused);
s32 post_entry_gates_allow_handler(s32 id);
void reset_byte_pointer(void);
void set_script_flag_sbs20_pad07(void);
void setup_data_and_resolve_record_indices(s32 unused_list_length, s32 unused_record_value);

extern u8 betting_panel_trigger_bounds[24];

extern const u8 devkit_slot_machine_empty_interaction_script[];

extern u8 devkit_slot_machine_trigger_bounds[24];

#endif
