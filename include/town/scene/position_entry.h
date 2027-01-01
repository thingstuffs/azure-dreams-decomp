#ifndef TOWN_SCENE_POSITION_ENTRY_H
#define TOWN_SCENE_POSITION_ENTRY_H

#include "common.h"

typedef struct ScenePositionEntry {
    s16 response_key;
    s16 flag_row_index;
    u8 *response; /* script bytes of the answer */
} ScenePositionEntry;

#endif
