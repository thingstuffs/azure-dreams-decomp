#ifndef DUNGEON_SYSTEM_TOWN_MAP_ENTRY_PROCESSOR_G00214_H
#define DUNGEON_SYSTEM_TOWN_MAP_ENTRY_PROCESSOR_G00214_H
/* Town map entry processor shared declarations. */

#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "town/map/position.h"

#ifndef NULL
#define NULL 0
#endif

extern void pack_map_row_into_table(s32);

extern void *town_map_processor;

/* Functions defined in this translation unit. */
void create_town_map_entry_processor(void);

#endif
