#ifndef TOWN_SCENE_H
#define TOWN_SCENE_H

#include "common.h"
#include "shared/object_node.h"
#include "town/map/variant_data.h"
#include "shared/town_dispatch_data.h"
#include "town/scene/collision.h"

struct SceneObjectSet;
struct SVECTOR;

/* select_data_by_cell_code.c */
u8 *select_data_by_cell_code(s32 input_a, s32 input_b, s32 person_id);

/* update_flag_dependencies_and_clear_sources.c */
struct TownFlagDependency;
void update_flag_dependencies_and_clear_sources(const struct TownFlagDependency *records, s32 record_count);

/* select_data_for_requested_kind.c */
u8 *select_data_for_requested_kind(s32 lookup_id, s32 lookup_index, s32 person_id);

/* check_fountain_price_reached.c */
s32 check_fountain_price_reached(void);

u8 *select_first_or_later_use_value(s32 unused_0, s32 unused_1, s32 person_id);
u8 *return_zero_event_value(s32 unused);
extern u8 *scene_choice_first_use_pointers[];
extern u8 *scene_choice_repeat_use_pointers[];

s32 apply_flagged_choice_and_reset_progress(struct SceneObjectSet *set, s32 entry_index);

s32 check_veldil_meeting_once(struct SceneObjectSet *unused_object, s32 unused_check_value);
s32 check_any_entry_matches_predicate(void);
u8 *select_response_with_special_overrides(struct SceneObjectSet *set, s32 unused, s32 person_id);
s32 consume_required_flag_once(s32 requiredFlag, s32 completionFlag);
u8 *select_mode_response_marking_patty_new(s32 unused_0, s32 unused_1, s32 person_id);
u8 *select_response_by_deepest_floor(struct SceneObjectSet *set, s32 entry_index, s32 unused_person_id);

void reset_sbs11_flags_and_counter(void);
s32 count_event_and_check_three_reached(void);

s32 check_counter_threshold(void);
void subtract_threshold_from_counter(void);

s32 select_carpenter_building_and_query_price(void);
s32 get_selected_building_price(void);

s32 set_indexed_entry_flag_when_dac_flag_set(struct SceneObjectSet *set, s32 entry_index);

s32 apply_flagged_choice_marking_when_nico_selro_asa(struct SceneObjectSet *set, s32 entry_index);

/* Map-exit callback invoked by change_map. */
struct MapRuntimeState;
struct CdReadCommand;
void reserve_town_monster_load_two(struct MapRuntimeState *unused_transition, struct CdReadCommand *unused_map_data);

/* Complete TOWN callbacks at the validated phase load addresses. */
s32 apply_flagged_choice_marking_after_any_floor(struct SceneObjectSet *set, s32 entry_index);
s32 apply_flagged_choice_marking_from_floor_5(struct SceneObjectSet *set, s32 entry_index);
s32 set_choice_flag_if_sbs11_pad36(struct SceneObjectSet *set, s32 entry_index);
void set_script_flag_sbs32_pad34(void);
void start_race_track_and_clear_flag(void);
void set_active_entry_script_flag(void);
void mark_active_entry_script_flag(void);

s32 apply_choice_marking_when_selfi_rescued(struct SceneObjectSet *, s32);

s32 update_theater_flags_by_vivian_state(struct SceneObjectSet *set, s32 entry_index);
s32 save_theater_choice_and_update_pad25(struct SceneObjectSet *set, s32 entry_index);

/* Signed scene-position deltas. */
struct SignedPair16;
void set_position_to_player_plus_deltas(struct SignedPair16 *deltas);
/* 0x80019D60: set_position_to_player_plus_deltas a second time, directly behind it in the same image; its callers call both */
void get_player_xy_plus_deltas_second_copy(struct SignedPair16 *deltas);
void apply_half_step_position_deltas(struct SignedPair16 *deltas);
void apply_position_offset_pair(struct SignedPair16 *offsets);

#include "sdk/libgpu_types.h"
/* The fixed RAM of the second scene image transfer; the first one uses IMAGE_LOAD_WORDS. */
#define SCENE_IMAGE_BUFFER_1 ((u32 *)0x80024000)
void sb01_over_pull(void);

/* Stores the player's position in the script variables, through the town service anyone_now_pos_get. */
void store_player_position_in_script_variables(void);

/* Return the selected scene text, including flag-selected alternatives. */
u8 *resolve_scene_entry_text(struct SceneObjectSet *set, s32 unused, s32 person_id);

/* Return the stored state byte as the word consumed by scene tests. */
s32 get_finished_player_home_id(void);

/* Callback entry points. */
struct SceneObjectSet *get_third_object_sets(void);
struct ObjectPosition;
struct ObjectNodeHeader;

/* The slot machine, used by the old minigame program (old_slots_initialize, old_slots_update_machine) and by the newer
 * one (create_slot_machine_objects, process_slot_machine_state). */

/* SlotMachineBody.state. */
enum SlotMachineState {
    SLOTS_RESET = 0,
    SLOTS_WAIT_FOR_PLAYER = 1, /* until somebody with money for one bet stands in front of the machine */
    SLOTS_BET = 2,
    SLOTS_CLOSE = 3,           /* after a moment gives back what bet still holds (nothing after a spin) and lets the player go */
    SLOTS_PULL_LEVER = 4,
    SLOTS_SPIN_UP = 5,         /* waits until the first reel spins */
    SLOTS_SPIN = 6,            /* the player stops the reels one by one; after the last the lines are counted */
    SLOTS_PAY_OUT = 7
};

/* SlotReelBody.state. */
enum SlotReelState {
    SLOT_REEL_DRAW = 0,      /* draws the symbols once more and stands */
    SLOT_REEL_STANDS = 1,
    SLOT_REEL_SPEEDS_UP = 2, /* set by the machine */
    SLOT_REEL_SPINS = 3,
    SLOT_REEL_STOPS = 4      /* set by the machine: eases scroll_y to 0, so the reel rests on strip_position */
};

/* SlotGaugeBody.state. */
enum SlotLeverState {
    SLOT_LEVER_WAIT = 0,
    SLOT_LEVER_DOWN = 1,
    SLOT_LEVER_BACK = 2
};

/* Body of the machine's root node: old_slots_initialize allocates it, installs old_slots_update_machine and creates the
 * three reels into reels[]. */
typedef struct SlotMachineBody {
    /* 0x00 */ SceneCollider scene; /* handed to the scene initializer */
    /* 0x18 */ u8 pad_18[0x30];
    /* 0x48 */ const u8 *interaction_script;
    /* 0x4C */ struct SlotReelNode *reels[3]; /* the three reel nodes, by reel index */
    /* 0x58 */ s32 payout; /* winnings of the last spin: the sum over the winning lines of payout table x bet x 1000 in the old program, x 100 in the newer one */
    /* 0x5C */ s16 state; /* enum SlotMachineState */
    /* 0x5E */ s16 ticks_or_reel_index; /* repeat delay while betting, then the reel being stopped, then the payout tick */
    /* 0x60 */ s16 stop_delay; /* frames before the next reel can be stopped */
    /* 0x62 */ u16 win_flags; /* enum SlotWinFlags */
    /* 0x64 */ u16 bet; /* coins bet: 1 to 3, 0 while there is no bet */
} SlotMachineBody;

/* SlotMachineBody.bet counts credits and PairedIndicators.minimum_bet is the minimum bet for a line. */
enum SlotBet {
    SLOTS_NO_BET = 0, /* Leave no active wager and hide every line */
    SLOTS_MIN_BET = 1, /* The center row pays */
    SLOTS_OUTER_BET = 2, /* The top and bottom rows pay too */
    SLOTS_MAX_BET = 3, /* The diagonals pay too */
};

/* SlotMachineBody.win_flags. A bet of one coin plays the middle line, two add the two others and three the diagonals. */
enum SlotWinFlags {
    SLOTS_JACKPOT = 0x1,         /* a winning line shows symbol 0 */
    SLOTS_COIN_ALIVE = 0x2,      /* set by every coin on each update until it is gone, cleared by the machine while it pays */
    SLOTS_LINE_MIDDLE = 0x4,     /* the winning lines: row 1 of the three reels, */
    SLOTS_LINE_ROW_2 = 0x8,
    SLOTS_LINE_ROW_0 = 0x10,
    SLOTS_LINE_DIAGONAL_2 = 0x20, /* from row 2 of the first reel to row 0 of the last */
    SLOTS_LINE_DIAGONAL_0 = 0x40  /* from row 0 to row 2 */
};

/* Body of the lever's node: old_slots_initialize installs old_slots_update_start_lever, create_slot_machine_objects
 * animate_slot_lever. */
typedef struct SlotGaugeBody {
    /* 0x00 */ SlotMachineBody *machine;
    /* 0x04 */ s16 state; /* enum SlotLeverState */
    /* 0x06 */ s16 ticks; /* decremented every update; set to 10 when turning starts, state 1 ends at zero */
    /* 0x08 */ SceneCollider scene;
    /* 0x20 */ u8 pad_20[0x30];
    /* 0x50 */ const u8 *interaction_script;
} SlotGaugeBody;

/* Body of a reel node: old_slots_initialize installs old_slots_update_reel_scroll, create_slot_machine_objects
 * update_slot_reel. */
typedef struct SlotReelBody {
    /* 0x00 */ SlotMachineBody *machine;
    /* 0x04 */ s16 state; /* enum SlotReelState; the machine lets the player stop the reels once the first one spins */
    /* 0x06 */ u16 spin_up_ticks; /* Odd ticks increase scroll_pixels_per_tick up to 12. The next odd tick selects SLOT_REEL_SPINS. */
    /* 0x08 */ s16 index; /* reel 0..2 */
    /* 0x0A */ s16 strip_position; /* place on the strip of 12; each underflow of scroll_y moves it on, and it stays while the reel stops */
    /* 0x0C */ s16 scroll_pixels_per_tick; /* scroll of the picture in pixels per update, up to 12 */
    /* 0x0E */ s16 scroll_y; /* a wrap at 32 moves strip_position on by one */
} SlotReelBody;

/* SlotReelBody.index orders the three columns from low to high X in the texture. */
enum SlotReelColumn { SLOT_REEL_LEFT = 0, SLOT_REEL_CENTER = 1, SLOT_REEL_RIGHT = 2 };

/* A reel node: the list header and its body. */
typedef struct SlotReelNode {
    ObjectNodeHeader header;
    SlotReelBody body;
} SlotReelNode;

/* Body of the slot machine's value label. The text has a four-byte prefix and a five-column value; the label stays
 * in place until the machine enters state 3, then leaves the screen by the nearer edge. */
typedef struct SlotValueLabel {
    /* 0x00 */ s16 state;
    /* 0x02 */ s16 step_y;
    /* 0x04 */ char *text;
    /* 0x08 */ u16 *units;
    /* 0x0C */ SlotMachineBody *machine;
    /* 0x10 */ u32 color;
    /* 0x14 */ s16 x;
    /* 0x16 */ s16 y;
} SlotValueLabel;

/* SlotValueLabel.text reserves a prefix before its numeric field. */
enum SlotLabelLayout {
    SLOT_LABEL_VALUE_OFFSET = 4, /* Skip the four prefix bytes before writing the bet amount */
    SLOT_LABEL_VALUE_WIDTH = 5, /* Print the bet in five space-padded columns */
};

/* SlotValueLabel.state controls the bet label while the machine opens and closes. */
enum SlotLabelState {
    SLOT_LABEL_SHOW = 0, /* Refresh the displayed bet until closing, then choose the nearer screen edge */
    SLOT_LABEL_EXIT = 1, /* Slide the label vertically and remove it when it leaves the screen */
};

/* Body of a payout coin node, one per coin paid: old_slots_update_machine installs old_slots_update_payout_object,
 * process_slot_machine_state update_slot_payout_coin. */
typedef struct SlotPayoutBody {
    /* 0x00 */ SlotMachineBody *machine;
    /* 0x04 */ s16 state; /* the falling coin update advances this through its bounce and collection states */
    /* 0x06 */ s16 timer;
    /* 0x08 */ SceneCollider scene;
    /* 0x20 */ u8 pad_20[0x30];
    /* 0x50 */ const u8 *interaction_script;
    /* 0x54 */ s16 place; /* 2 hundreds, 1 tens, 0 ones: the digit this coin takes off */
} SlotPayoutBody;

void old_slots_update_machine(SlotMachineBody *machine, struct ObjectPosition *position);

#include "town/scene/object.h"

s32 apply_entry_mia_bikou_start(SquareSceneEntry *set, s32 entry_index);
s32 apply_entry_selfi_rescued(SquareSceneEntry *set, s32 entry_index);
s32 apply_checked_entry_selfi_rescued(SquareSceneEntry *set, s32 entry_index);
s32 apply_entry_selfi_got_egg(SquareSceneEntry *set, s32 entry_index);
s32 apply_entry_selfi_all_talk(SquareSceneEntry *set, s32 entry_index);
u8 *select_square_entry_or_fallback(SquareSceneEntry *set, s32 unused, s32 selection);
u8 *select_square_entry_or_alternate(SquareSceneEntry *set, s32 unused, s32 selection);
s32 flag_entry_if_record_eleven(SquareSceneEntry *set, s32 entry_index);
extern SceneChoice square_gate_choices[4];
extern SceneChoice square_progress_choices[6];
extern SceneChoice square_flag_choices[17];
extern SceneChoice square_record_choices[4];

/* Functions and data declared for other files. */
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
struct SceneCollider;
struct CollisionBounds;
void init_secondary_list_record(struct SceneCollider *collider, ObjectPosition *position,
                                struct CollisionBounds *bounds);

struct SceneCollider *find_overlapping_active_node(struct SceneCollider *origin);

s32 count_listed_enabled_records(void);

void advance_event_dispatch_state(void);
s32 advance_to_next_enabled_entry(void);
s32 apply_choice_flag_if_unblocked(struct SceneObjectSet *set, s32 entry_index);
s32 is_held_item(s32 item_kind, s32 item_id);
s32 count_enabled_town_entries(void);
s32 find_first_enabled_entry_id(void);
u8 *get_nico_house_response_for_high_anchor(s32 id);
s32 apply_choice_flag_if_entry_flagged(struct SceneObjectSet *set, s32 entryIndex);
s32 choose_event_building(void);

void sync_resident_flags_with_hut_familiars(void);
void process_flagged_goods_entries(void);

struct SignedPair16;
s32 blend_point_2s_by_signed_weight(struct SignedPair16 *base_point, struct SignedPair16 *other_point,
                                    s32 blend_weight, s32 other_weight, struct SignedPair16 *result_point);
void fetch_scene_position_xy(struct SignedPair16 *xy, s32 person_id);

struct UnsignedPair16;
TownSpawnEntry *build_home_spawn_list_for_selection(s32 entry_index);
TownSpawnEntry *build_home_spawn_list_by_flags(s32 selected_index);
TownSpawnEntry *build_home_triple_slot_spawn_offsets(void);
struct SceneCollider;
struct CollisionBounds;
void init_scene_node_mode_3(struct SceneCollider *collider, struct ObjectPosition *position,
                            struct CollisionBounds *bounds);
void copy_spawn_xy_offsets(TownSpawnEntry *dest, const struct UnsignedPair16 *src);
void copy_words(void *dst, void *src, s32 count);
s32 find_carried_item_index(s32 item_kind, s32 item_id);
u8 *get_nico_house_script_for_high_anchor(s32 id);
void take_octopus_dumplings_from_player(void);
u8 *select_response_with_override_fallback(struct SceneObjectSet *set, s32 unused, s32 selection);
TownSpawnEntry *fill_home_pair_slot_spawn_offsets(void);
TownSpawnEntry *fill_home_single_slot_spawn_offsets(void);
void process_flagged_entries_after_header(DungeonItemEntry *entries);
/* Mode passed to load_record_list_by_mode after testing the two shop flags. */
enum SceneListMode { SCENE_LIST_BY_ROW = 0, SCENE_LIST_OVERRIDE = 2 };

void load_record_list_by_mode(s32 table_index, s32 mode);

u8 *select_town_response_by_pad89_and_chappie(void);

void init_scene_node_mode_1(struct SceneCollider *collider, struct ObjectPosition *position,
                            struct CollisionBounds *bounds);

#include "shared/town_object.h"
s32 advance_counter_modulo_eight(void);
void advance_town_events_and_dispatch_entry(void);
s32 mark_floor_reached_and_apply_choice(struct SceneObjectSet *set, s32 entry_index);
void blit_default_rectangle(void);
s32 is_bar_top_flag_set(void);
void init_scene_node_mode_4(struct SceneCollider *collider, struct ObjectPosition *position,
                            struct CollisionBounds *bounds);
void set_dispatch_mode_two(void);
s32 find_eligible_entry(struct SceneObjectSet *set);
s32 get_deepest_floor_value(void);
s32 get_min_surface_probe_capped(ObjectPosition *motion, struct SVECTOR **plane_out);
s32 is_angle_within_tolerance(s32 value_a, s32 value_b);
u8 *select_hospital_response_by_healing_herb(struct SceneObjectSet *set, s32 unused, s32 person_id);
s32 apply_entry_and_write_flag_range(struct SceneObjectSet *set, s32 entry_index);
struct SceneObjectSet;
u8 *get_bar_message_if_sbs32_pad06(struct SceneObjectSet *unused_set, s32 unused_index);
u8 *select_data_for_pad82_flag(struct SceneObjectSet *unused_set, s32 entry_index, s32 code);
u8 *select_response_by_tt_pad80(void);
u8 *give_gift_once_and_select_response(struct SceneObjectSet *unused_set, s32 unused_index, s32 unused_code);
struct CardDevSlotDetails;
struct TownPlayerRecord;
struct ObjectNodeHeader;

void apply_gravity_and_clamp_to_surface(s32 unused, ObjectPosition *position);
void apply_gravity_and_clamp_to_nonpositive_z(struct TownPlayerRecord *unused_player, ObjectPosition *motion);

struct ScenePositionEntry;
void update_script_flags_by_key(struct ScenePositionEntry *entryTable, struct SceneObjectSet *set, s32 entryKey);
s32 find_entry_index_or_assert(struct ScenePositionEntry *entries, s32 key);
u8 *find_entry_value_and_set_flag(struct ScenePositionEntry *entries, struct SceneObjectSet *set, s32 lookup_key);
void process_flagged_entries_mode_append(TownFlaggedSceneEntryTable *entries);
u8 *select_fallback_when_below_threshold(u8 *script);

struct SceneObjectSet *select_first_sets_by_pad00_and_sekkyo_end(struct SceneObjectSet *(**getter_out)(void));

void init_eye_glasses_town_item(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
s32 is_object_set_in_chosen_building(SceneObjectSet *set);
s32 is_player_in_target_region(void);
s32 find_first_enabled_paired_entry(void);
s32 are_menu_pad_00_to_14_flags_set(void);
s32 find_eight_byte_entry_or_assert(struct ScenePositionEntry *entries, s32 entry_id);
struct DungeonItemEntry;
struct DungeonItemEntry *init_fifteen_meal_items(struct DungeonItemEntry *records);

s32 sum_flagged_terminated_entries(DungeonItemEntry *item, s32 price_mode);
void update_dependent_script_flags(s16 source_flag, s16 repeat_flag, s16 target_flag);

void init_circular_list_head(void);
void init_town_motion_list(void);
TownSpawnEntry *populate_and_dispatch_entry_records(TownSpawnEntry *dst, TownSpawnEntry *src, s32 object_set_flags,
                                                    s32 set_index);

void remove_scene_runtime_callback(void);

TownSpawnEntry *copy_records_with_control_bits(TownSpawnEntry *dst, TownSpawnEntry *src, s32 control_bits,
                                               s32 set_index);
TownSpawnEntry *prepare_selected_entry_buffer(s32 entryIndex);

s32 store_two_record_block_in_mode_ten_entry(SceneObjectSet *set, s32 entry_index);

s32 apply_entry_mia_bikou_end(SquareSceneEntry *entry, s32 entry_index);

void change_map_for_sbs11_pad29_event(void);

s32 store_two_record_block_in_mode_seven_entry(SceneObjectSet *set, s32 entry_index);

s32 apply_entry_set_mascot2(SquareSceneEntry *entry, s32 entry_index);

void set_speech_balloon_preset_c(void);

/* Jacof, See and the boy share these tables in slots 31, 59 and 82. See uses separate tables at the pool. */
extern TownAnimationSource *jacof_see_boy_animation_lists[];

extern PersonDescriptor jacof_see_boy_descriptor[];

extern TownStateHandler jacof_see_boy_state_handlers[];

extern TownIndexedHandler jacof_see_boy_script_action_handlers[];

s32 rand_sn(s32 limit);

extern u8 bar_pad06_message[];
/* Format of the three trace lines, a label and a number. Each program has its own copy. */
extern char selection_trace_format[];
/* Label of the kind in the trace. Each program has its own copy. */
extern char selection_trace_kind_label[];
/* Label of the mode in the trace. Each program has its own copy. */
extern char selection_trace_mode_label[];
/* Label of the selected row in the trace. Each program has its own copy. */
extern char selection_trace_row_label[];
extern u8 temple_scene_record[];
extern u8 tower_level_requirement_message[];
extern u8 hospital_cherrl_scene_default_script[];
extern u8 bar_pad15_clear_default_script[];
extern u8 hospital_cherrl_first_visit_default_script[];
extern u32 old_wheel_panel_mesh_indices[];

s32 select_next_eligible_wrapped_entry(void);
s32 advance_mia_bikou_counter(SceneObjectSet *set, s32 entry_index);
u8 *select_response_for_player_or_other(SceneObjectSet *unused_a, s32 unused_b, s32 person_id);

u8 *dispatch_first(struct SceneObjectSet *dispatch_value, s32 unused, s32 dispatch_option);

u8 *select_response_with_override_e(SquareSceneEntry *, s32, s32);
void process_table_pairs_one_three(void);

u8 *dispatch_scene_alt_tables_f(SquareSceneEntry *, s32, s32);
u8 *dispatch_scene_alt_tables_g(SquareSceneEntry *, s32, s32);
u8 *dispatch_scene_alt_tables_h(SquareSceneEntry *, s32, s32);
u8 *dispatch_scene_alt_tables_i(SquareSceneEntry *, s32, s32);
u8 *select_response_with_override_d(SquareSceneEntry *, s32, s32);
s32 mark_entry_and_apply_choice_if_unblocked(SquareSceneEntry *, s32);
u8 *dispatch_scene_alt_tables_j(SquareSceneEntry *, s32, s32);
void reset_fur_animations_after_countdown(void *, s32, s32);
s32 is_scene_event_flag_set_d(void);

/* init_restaurant_entries_and_default_script installs the object-set table of the restaurant as restaurant_active_sets, and
 * mark_indexed_records_8000 sets bit 0x8000 of flags in each listed row. */
extern struct SceneObjectSet restaurant_object_sets[];
void mark_indexed_records_8000(struct SceneObjectSet *entries, u8 *entry_indices);

u8 *select_mode_response_by_kind(s32 unused_0, s32 unused_1, s32 person_id);

struct TownSpawnEntry;

/* Linked copy of blit_default_rectangle. */
void blit_nonzero_rectangle_from_table_b(void);

/* Linked copy of apply_choice_flag_if_entry_flagged. */
s32 func_80017D48(struct SceneObjectSet *, s32);

/* Linked copy of fill_home_pair_slot_spawn_offsets. */
struct TownSpawnEntry *func_8001A7E8(void);

/* Linked copy of prepare_selected_entry_buffer. */
struct TownSpawnEntry *prepare_selected_entry_buffer_b(s32);

/* Linked copy of spawn_mia_storker_for_slot. */
void func_8001DCD4(s32);

/* Linked copy of apply_entry_values_flag_at_floor_10. */
s32 apply_entry_values_flag_at_floor_10_c(struct SceneObjectSet *, s32);
void select_object_set_callback_by_flags(struct SceneObjectSet *(**getter_out)());
struct SceneObjectSet *get_paired_scene_second_object_sets(void);
struct SceneObjectSet *get_paired_scene_fourth_object_sets(void);

/* Choice predicates of SceneChoice.predicate (include/town/scene/object.h), installed by scene data and
 * called by find_first_eligible_entry; each returns zero to select the choice. */
s32 advance_town_scene_finish_early(struct SceneObjectSet *set, s32 entry_index);
s32 store_built_value_block_in_entry(struct SceneObjectSet *set, s32 entry_index);
s32 store_home_spawn_triple_in_mode_zero(struct SceneObjectSet *set, s32 index);
s32 store_entry_buffer_in_mode_two(struct SceneObjectSet *set, s32 entry_index);
s32 store_lookup_in_state_9_entry(struct SceneObjectSet *set, s32 entry_index);
s32 store_lookup_in_state_7_entry(struct SceneObjectSet *set, s32 entry_index);
s32 store_mode_2_selection_in_entry(struct SceneObjectSet *set, s32 entry_index);
s32 store_state_selected_entry_pointer(struct SceneObjectSet *set, s32 entry_index);
s32 store_value_in_state_1_record(struct SceneObjectSet *set, s32 record_index);

/* Scene routines reached from other files under another name or through a table; declared here so the
 * definitions see one prototype. */
void attach_scene_event_data(void);
void install_scene_14_object_sets(void);
void spawn_mia_storker_for_slot(s32 previous_map_index);
void install_library_object_sets(void);
void set_script_flag_sbs20_pad07(void);
/* Linked copy of set_script_flag_sbs20_pad07 whose call reaches clear_script_flag_bit. */
void clear_script_flag_sbs20_pad07(void);

extern CollisionBounds betting_panel_trigger_bounds;

extern const u8 devkit_slot_machine_empty_interaction_script[];

extern CollisionBounds devkit_slot_machine_trigger_bounds;
void old_slots_update_payout_object(struct SlotPayoutBody *pickup, struct ObjectPosition *position,
                                    struct SpriteFrameState *sprite);

/* old_slots_draw_reel.c */
void old_slots_draw_reel(s16 column, s16 row, s16 scroll_y);
void old_slots_update_reel_scroll(struct SlotReelBody *reel);
void old_slots_update_start_lever(struct SlotGaugeBody *, ObjectPosition *, LitMeshSprite *);

/* The older slot machine converts SlotValueLabel.units and SlotPayoutBody prizes to money. */
#define OLD_SLOTS_UNIT 1000 /* Multiply credits by the price of one bet to display or collect the amount in money */

/* The reel drawing and scoring loops share the visible symbol grid. */
#define SLOTS_ROWS 3 /* Rows of symbols that a stopped reel shows */
#define SLOTS_STRIP_LENGTH 12 /* Symbols on each circular reel */

/* At rest the three symbols occupy VRAM rows starting at Y 192, 160 and 128. */
enum SlotSymbolRow {
    SLOT_BOTTOM_ROW = 0,
    SLOT_MIDDLE_ROW = 1,
    SLOT_TOP_ROW = 2,
};

/* The older wheel adds a mesh group offset to BettingPanel.index in old_wheel_panel_mesh_indices. */
enum WheelPanelMeshBase {
    WHEEL_IDLE_MESH_BASE = 3, /* Use the idle field mesh when the player can bet but is off this panel */
    WHEEL_CHOICE_MESH_BASE = 6, /* Use the highlighted mesh at creation and when the player chooses the field */
};

#endif
