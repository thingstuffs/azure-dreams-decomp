#ifndef TOWN_SCENE_FLAGS_H
#define TOWN_SCENE_FLAGS_H

#include "town/scene/collision.h"
#include "common.h"


/* clear_referenced_object_active_flag.c */
void clear_referenced_object_active_flag(void);


/* set_referenced_object_active_flag.c */
void set_referenced_object_active_flag(void);


/* clear_indexed_flag_bit_unless_index_one.c */
void clear_indexed_flag_bit_unless_index_one(s32 bit_index);


/* copy_flag_state_to_target.c */
void copy_flag_state_to_target(s16 sourceId, s16 targetId);


/* set_indexed_flag_bit.c */
void set_indexed_flag_bit(s32 flag_id);

/* The deferred list passes the four words stored with each callback. */
void play_movie_and_reload_town_files(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);

/* Script event that records the flag before ending the message. */
void set_script_flag_tt_pad82(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);

/* Callback entry points. */
void reset_catalog_lookup_count(void);
struct SceneTileObject;
void fade_panel_after_linked_flag(struct SceneTileObject *panel);


/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
void set_current_entry_script_flag(void);

void clear_indexed_flag_unless_identifier(s32 flag_id);
/* The same flag operation in the 0x80016000 scene copy. */
void func_80016BDC(s32 flag_id);
void set_object_bitmap_bit(s32 bit_index);

struct TownObjectSet;
s32 run_flag_test_callbacks(struct TownObjectSet *context);

void dispatch_flag_test_state(void);

s32 apply_record_value_for_either_flag(struct TownObjectSet *entry, s32 entry_index);
s32 dispatch_entry_for_active_flags(struct TownObjectSet *entry, s32 entry_index);
u8 *select_kenka_override_data(struct TownObjectSet *dispatch_arg, s32 unused, s32 dispatch_option);
void post_code_107_if_entry_bit_0(s32 row, s32 column);
s32 resolve_entry_flag(void *entry_table, struct TownObjectSet *context, s32 entry_key);
u8 *select_context_data_with_flag_override(struct TownObjectSet *context, s32 unused, s32 selector);
s32 set_record_flag_on_query_failure(struct TownObjectSet *record_field, s32 query_value);
s32 test_indexed_flag_bit(s32 bit);
s32 mirror_sbs11_pad32_flag(void);

#include "shared/entity.h"
#include "records/Rec_D_800CFCB4.h"
#include "records/Rec_func_8008F2D4_arg0.h"
#include "records/Rec_func_8008F2D4_arg1.h"
struct ScenePositionEntry;
s32 get_selected_flag_stage(s32 unused_captured_value);
s32 query_referenced_flag_for_table_entry(struct ScenePositionEntry *entry_table, struct TownObjectSet *context, s32 entry_key);
void stop_at_max_x(MovingCollider *collider, ObjectPosition *position, s32 value);
void stop_at_min_x(MovingCollider *collider, ObjectPosition *position, s32 value);
void stop_at_min_y(MovingCollider *collider, ObjectPosition *position, s32 value);
void stop_at_max_y(MovingCollider *collider, ObjectPosition *position, s32 value);
void stop_at_max_z(MovingCollider *collider, ObjectPosition *position, s32 value);
s32 update_scene_action_flags(struct TownObjectSet *row, s32 entry_index);

struct SpawnDisplayObject;
void decrement_timer_and_set_completion_flag(struct SpawnDisplayObject *work);

void clear_indexed_flag_bit(s32 flag_id);
void process_pair_16_bit_table(void);

void clear_indexed_entry_flag(void);
void set_indexed_entry_flag(struct TownObjectSet *record, s32 entry_index);
void set_current_entry_flag(void);
s32 replace_record_flag_with_entry_flag(struct TownObjectSet *record, s32 entry_index);

/* Address-qualified entries of distinct diagnostic devkit builds. */
void clear_indexed_flag_bit_unless_index_one_80700d20(s32 bit_index);

/* Additional diagnostic copies recovered while resolving import floors. */
void dispatch_entry_flags_a0700244(s32 index);
void dispatch_entry_flags_80700c54(s32 index);

void update_entry_value_flag_from_test_flag(s32 entry_index);
void update_combined_flag_from_two_flags(void);


typedef struct FlagPair {
    u16 test_flag;
    u16 value;
} FlagPair;

extern FlagPair scene_entry_test_value_flag_pairs[];

extern s16 record_flag_global_guard_flag_id;
extern s32 *devkit_flag_bitset_pointer[];

s32 get_referenced_object_active_flag(void);
void func_80016CD8(void);

/* set_current_entry_script_flag at 0x800179A0. */
void func_800179A0(void);

/* set_current_entry_script_flag at 0x800178D0. */
void func_800178D0(void);

/* update_entry_value_flag_from_test_flag at 0x800007F0. */
void func_800007F0(s32 entry_index);

/* Linked copies of set_current_entry_script_flag. */
void func_80019988(void);
void func_80016A78(void);

/* Linked copy of set_record_flag_on_query_failure. */
s32 func_80017410(struct TownObjectSet *, s32);

/* query_referenced_flag_for_table_entry at 0x80019DA0. */
s32 resolve_entry_second_flag(struct ScenePositionEntry *, struct TownObjectSet *, s32);

/* Choice predicates of TownSceneChoice.predicate, installed by scene data and called by find_first_eligible_entry. */
s32 is_state_at_least_two(struct TownObjectSet *set, s32 choice_index);
s32 is_state_at_least_three(struct TownObjectSet *set, s32 choice_index);

struct MapRuntimeState;
void invoke_scene_callback_unless_pool_event(struct MapRuntimeState *unused_0, void *unused_1);

#endif
