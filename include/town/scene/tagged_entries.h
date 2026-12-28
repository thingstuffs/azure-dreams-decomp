#ifndef TOWN_SCENE_TAGGED_ENTRIES_H
#define TOWN_SCENE_TAGGED_ENTRIES_H

#include "common.h"

/* One entry of the list of accepted buildings; a zero tag and id end the list. */
typedef struct SceneTaggedEntry {
    s8 id;
    s8 item_kind;
    s8 trailing_bytes[2];
} SceneTaggedEntry;

SceneTaggedEntry *collect_buildable_building_items(SceneTaggedEntry *entries_base);

#endif
