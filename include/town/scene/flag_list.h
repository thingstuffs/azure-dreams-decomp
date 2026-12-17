#ifndef TOWN_SCENE_FLAG_LIST_H
#define TOWN_SCENE_FLAG_LIST_H

#include "common.h"

typedef struct SceneFlagListLink {
    u16 first;
    u16 next;
} SceneFlagListLink;

extern SceneFlagListLink D_00000F28[];

void shift_index_and_add_offset(void);

#endif
