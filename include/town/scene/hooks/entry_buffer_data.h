#ifndef TOWN_SCENE_HOOKS_ENTRY_BUFFER_DATA_H
#define TOWN_SCENE_HOOKS_ENTRY_BUFFER_DATA_H

#include "common.h"
#include "town/scene/object.h"

struct SceneObjectSet;
void *get_shared_entry_buffer(struct SceneObjectSet *unused_set, s32 unused_choice, s32 unused_slot);
extern u8 scene_shared_entry_buffer[];
extern SceneObjectSet library_object_sets[];

#endif
