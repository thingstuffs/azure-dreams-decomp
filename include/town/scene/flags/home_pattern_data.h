#ifndef TOWN_SCENE_FLAGS_HOME_PATTERN_DATA_H
#define TOWN_SCENE_FLAGS_HOME_PATTERN_DATA_H

#include "common.h"
#include "town/scene/object.h"

typedef struct {
    u8 flags[4];
    s32 script_var_4;
} HomeFlagPattern;

extern HomeFlagPattern home_flag_pattern_records[];
extern s16 home_flag_pattern_check_flags[];
extern u8 home_flag_pattern_fallback_value[];

extern s8 *scene_flag_matched_value_tables[];
extern s16 scene_flag_matched_value_ids[];
extern TownSpawnEntry *scene_flag_matched_spawn_entries;

extern s16 event_flag_unless_entry_two;
extern s16 event_flag_unless_entry_three;
extern s16 event_flag_unless_entry_six;

#endif
