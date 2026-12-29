#ifndef TOWN_SCENE_POSITION_ENTRY_H
#define TOWN_SCENE_POSITION_ENTRY_H

#include "common.h"

typedef struct ScenePositionEntry {
    s16 id;
    s16 selector;
    u8 *result; /* script bytes of the answer */
} ScenePositionEntry;

#endif
