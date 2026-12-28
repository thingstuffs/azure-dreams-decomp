#ifndef TOWN_SHOP_GROUP_INDEX_H
#define TOWN_SHOP_GROUP_INDEX_H

#include "common.h"

/* A value and its zero-based group of ten. Two disjoint instances occur
 * at +0x1c and +0x2c in the storage input body. */
typedef struct TownGroupIndex {
    s32 page;
    s32 last_page;
    s32 selection;
    s32 entry_count;
} TownGroupIndex;

void set_group_last_page_index(TownGroupIndex *group);

#endif
