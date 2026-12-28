#ifndef TOWN_SCENE_HOOKS_POSITION_PAIR_DATA_H
#define TOWN_SCENE_HOOKS_POSITION_PAIR_DATA_H

#include "town/scene/position_entries.h"

typedef struct ScenePositionPair {
    ScenePositionEntry entries[2];
} ScenePositionPair;

extern ScenePositionPair scene_pair_position_entries;

extern ScenePositionTemplate scene_template_position_entries;

void *select_scene_position_template_result(struct SceneObjectSet *request, s32 unused, s32 second_value);

#endif
