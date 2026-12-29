#ifndef SHARED_TOWN_LOOKUP_DATA_H
#define SHARED_TOWN_LOOKUP_DATA_H

#include "town/scene/position_entry.h"

/* A lookup copies four IDs at once. List readers stop at the first zero. */
typedef struct {
    unsigned char ids[4];
} TownLookupList;

/* Weapon shop response tables for the three handlers with floor thresholds of 10, 20 and 30. */
extern ScenePositionEntry level_10_fallback_entries[];
extern ScenePositionEntry level_20_fallback_entries[];
extern ScenePositionEntry level_30_fallback_entries[];

#endif
