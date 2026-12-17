#ifndef TOWN_SCENE_HOOKS_POSITION_PAIR_DATA_H
#define TOWN_SCENE_HOOKS_POSITION_PAIR_DATA_H

#include "town/scene/position_entry.h"

typedef struct ScenePositionPair {
    ScenePositionEntry entries[2];
} ScenePositionPair;

extern ScenePositionPair scene_pair_position_entries;

#endif
