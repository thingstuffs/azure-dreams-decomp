#ifndef TOWN_SCENE_FLAGS_H
#define TOWN_SCENE_FLAGS_H

#include "town/scene/collision.h"
#include "common.h"


/* clear_referenced_object_active_flag.c */
void clear_total_progress_state(void);


/* set_referenced_object_active_flag.c */
void set_total_progress_state(void);


/* copy_flag_state_to_target.c */
void copy_flag_state_to_target(s16 sourceId, s16 targetId);


/* The deferred list passes the four words stored with each callback; a callback lists those that it reads. */
void play_movie_and_reload_town_files(void);

/* Script event that sets the flag Ftt_pad82. */
void set_script_flag_tt_pad82(void);

/* Callback entry points. */
void reset_catalog_lookup_count(void);
struct MenuLineBody;
void old_snowball_fade_tile_on_completion(struct MenuLineBody *panel);


/* Functions and data declared for other files. */
void set_current_entry_script_flag(void);

void clear_event_flag_unless_flag_one(s32 flag_id);
void set_event_flag_bit(s32 bit_index);

struct FlagPairObjectSet;
struct SceneObjectSet;
s32 find_first_zero_choice_predicate(struct FlagPairObjectSet *set);

void dispatch_current_choice_text(void);

s32 apply_choice_after_selfy_dungeon_outcome(struct SceneObjectSet *set, s32 entry_index);
s32 dispatch_entry_for_active_flags(struct SceneObjectSet *set, s32 entry_index);
u8 *select_kenka_override_data(struct SceneObjectSet *dispatch_arg, s32 unused, s32 dispatch_option);
s32 resolve_entry_flag(void *entry_table, struct SceneObjectSet *set, s32 entry_key);
u8 *select_town_map_theater_build_response(struct SceneObjectSet *set, s32 unused, s32 selector);
s32 hide_previous_object_set_on_choice_failure(struct SceneObjectSet *record_field, s32 query_value);
s32 mirror_sbs11_pad32_flag(void);

#include "shared/entity.h"
struct ScenePositionEntry;
s32 query_referenced_flag_for_table_entry(struct ScenePositionEntry *entry_table, struct SceneObjectSet *set, s32 entry_key);
void stop_at_max_x(MovingCollider *collider, ObjectPosition *position, s32 value);
void stop_at_min_x(MovingCollider *collider, ObjectPosition *position, s32 value);
void stop_at_min_y(MovingCollider *collider, ObjectPosition *position, s32 value);
void stop_at_max_y(MovingCollider *collider, ObjectPosition *position, s32 value);
void stop_at_max_z(MovingCollider *collider, ObjectPosition *position, s32 height);
s32 update_scene_action_flags(struct SceneObjectSet *row, s32 entry_index);

struct TextGlyphBody;
void count_down_then_remove_glyph(struct TextGlyphBody *object);
/* The second copy of the same routine in the image of the mole game, for the panels behind the labels. */
void raise_object_flag_when_timer_expires(struct TextGlyphBody *object);


void clear_current_progress_state(void);
void set_indexed_entry_flag(struct SceneObjectSet *record, s32 entry_index);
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
