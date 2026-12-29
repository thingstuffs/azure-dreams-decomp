#ifndef TOWN_SCENE_FLAGS_H
#define TOWN_SCENE_FLAGS_H

#include "town/scene/collision.h"
#include "common.h"


/* clear_referenced_object_active_flag.c */
void clear_total_progress_state(void);


/* set_referenced_object_active_flag.c */
void set_total_progress_state(void);


/* copy_flag_state_to_target.c */
/* One flag to copy: clear_listed_flag_pairs clears both. */
typedef struct FlagTestTargetPair16 {
    s16 source_flag;
    s16 target_flag;
} FlagTestTargetPair16;
void copy_flag_state_to_target(s16 sourceId, s16 targetId);


/* The deferred list passes the four words stored with each callback; a callback lists those that it reads. */
void play_movie_and_reload_town_files(void);

/* Script event that sets the flag Ftt_pad82. */
void set_script_flag_tt_pad82(void);

/* Callback entry points. */
struct MenuLineBody;


/* Functions and data declared for other files. */
void set_current_entry_script_flag(void);

void clear_event_flag_unless_flag_one(s32 flag_id);
void set_event_flag_bit(s32 bit_index);

struct FlagPairObjectSet;
struct SceneObjectSet;
struct ScenePositionEntry;
s32 find_first_zero_choice_predicate(struct FlagPairObjectSet *set);

void dispatch_current_choice_text(void);

s32 apply_choice_after_selfy_dungeon_outcome(struct SceneObjectSet *set, s32 entry_index);
s32 dispatch_entry_for_active_flags(struct SceneObjectSet *set, s32 entry_index);
u8 *select_kenka_override_data(struct SceneObjectSet *set, s32 unused, s32 person_id);
s32 resolve_entry_flag(struct ScenePositionEntry *entries, struct SceneObjectSet *set, s32 entry_key);
u8 *select_town_map_theater_build_response(struct SceneObjectSet *set, s32 unused, s32 selector);
s32 hide_previous_object_set_on_choice_failure(struct SceneObjectSet *set, s32 entry_index);
s32 mirror_sbs11_pad32_flag(void);

#include "shared/entity.h"
s32 query_referenced_flag_for_table_entry(struct ScenePositionEntry *entry_table, struct SceneObjectSet *set, s32 entry_key);
s32 update_scene_action_flags(struct SceneObjectSet *row, s32 entry_index);

struct TextGlyphBody;
/* The second copy of the same routine in the image of the mole game, for the panels behind the labels. */


void clear_current_progress_state(void);
void set_indexed_entry_flag(struct SceneObjectSet *set, s32 entry_index);
void set_current_progress_state(void);
s32 replace_record_flag_with_entry_flag(struct SceneObjectSet *set, s32 entry_index);


extern s16 record_flag_global_guard_flag_id;

s32 get_total_progress_state(void);
void func_80016CD8(void);

/* set_current_entry_script_flag at 0x800179A0. */
void func_800179A0(void);

/* set_current_entry_script_flag at 0x800178D0. */
void func_800178D0(void);

/* Linked copies of set_current_entry_script_flag. */
void func_80019988(void);
void func_80016A78(void);

/* Linked copy of hide_previous_object_set_on_choice_failure. */
s32 func_80017410(struct SceneObjectSet *, s32);

/* query_referenced_flag_for_table_entry at 0x80019DA0. */
s32 resolve_entry_second_flag(struct ScenePositionEntry *, struct SceneObjectSet *, s32);

/* Choice predicates of SceneChoice.predicate, installed by scene data and called by find_first_eligible_entry. */
s32 passes_home_level_two_check(struct SceneObjectSet *set, s32 choice_index);
s32 passes_home_level_three_check(struct SceneObjectSet *set, s32 choice_index);

struct MapRuntimeState;
struct CdReadCommand;
void invoke_scene_callback_unless_pool_event(struct MapRuntimeState *unused_0, struct CdReadCommand *unused_1);


#endif
