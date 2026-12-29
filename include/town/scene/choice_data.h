#ifndef TOWN_SCENE_CHOICE_DATA_H
#define TOWN_SCENE_CHOICE_DATA_H

#include "common.h"
#include "town/map/variant_data.h"

/* Selected town scene choice at 0x80019BB4. */
extern s32 scene_choice_index;

TownSpawnEntry *set_choice_callback_id_by_index(s32 index);

extern void *choice_response_pointers[];
extern TownSpawnEntry town_choice_zero_spawn_entries[];
extern TownSpawnEntry town_choice_one_spawn_entries[];
extern u8 variant_default_response[];

extern TownSpawnEntry scene_choice_spawn_entries[4];
extern void *choice_kind_one_response_pointers[];
extern void *choice_mode_response_pointers[];
extern void *choice_default_response_pointers[];
extern TownSpawnEntry choice_spawn_entries[];

#endif
