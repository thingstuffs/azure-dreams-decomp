#ifndef TOWN_MENU_INDEXED_OBJECT_STATE_G00569_H
#define TOWN_MENU_INDEXED_OBJECT_STATE_G00569_H

#include "common.h"
#include "shared/object_node.h"
#include "shared/dungeon_effect_views.h"

extern ObjectNodeHeader *allocate_list_node(s32, ObjectNodeHeader **);

void *create_scattered_motion_object(ObjectPosition *source_data, s32 initial_value);

#endif
