#ifndef DUNGEON_TOWN_LOAD_H
#define DUNGEON_TOWN_LOAD_H
#include "town/scene/resource.h"
#include "common.h"
#include "town/scene/resource_queue_data.h"
extern void *town_resource_descriptors[16];
s32 resource_value_table_contains(void *value);
s32 has_listed_resource_in_slots(void);
s32 find_slot_for_resource_entry(void);
#endif
