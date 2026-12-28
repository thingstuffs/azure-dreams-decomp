#ifndef TOWN_SCENE_RECORD_ACTIONS_H
#define TOWN_SCENE_RECORD_ACTIONS_H

#include "common.h"
struct SceneObjectSet;

void *func_8001793C(struct SceneObjectSet *entry, s32 entry_index, s32 context);
s32 check_record_flag_if_unblocked(const struct SceneObjectSet *set);
s32 find_first_eligible_entry(struct SceneObjectSet *set, s32 unused_group_bits);

/* Placed entry points for apply_choice_flag_if_unblocked. */
s32 func_800173CC(struct SceneObjectSet *record, s32 entry_index);
s32 func_8001991C(struct SceneObjectSet *record, s32 entry_index);
s32 func_80017D80(struct SceneObjectSet *record, s32 entry_index);

s32 func_80018504(struct SceneObjectSet *record, s32 entry_index);

s32 apply_entry_values_and_set_nico_love(struct SceneObjectSet *set, s32 entry_index);
s32 apply_choice_with_gurus_pot_check(struct SceneObjectSet *record, s32 entry_index);
s32 apply_selected_entry_values_for_mascot1(struct SceneObjectSet *set, s32 entry_index);
s32 set_entry_flag_if_s24_door_open(struct SceneObjectSet *record, s32 entry_index);

struct TownSpawnEntry;
struct TownSpawnEntry *fill_spawn_records_and_adjust_callback(void);

extern u8 library_eyeglasses_missing_response[16];
extern u8 library_eyeglasses_held_response[16];
extern u8 library_first_entry_response[16];
extern u8 bar_pad32_set_default_script[];
extern u8 bar_pad32_clear_default_script[];
#endif
