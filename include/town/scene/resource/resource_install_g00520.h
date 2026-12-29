#ifndef TOWN_SCENE_RESOURCE_RESOURCE_INSTALL_G00520_H
#define TOWN_SCENE_RESOURCE_RESOURCE_INSTALL_G00520_H
/* Resource install shared declarations. */

#include "common.h"
#include "shared/resident_resources.h"
#include "town/scene/resource.h"



#include "shared/resource_descriptor_table_data.h"
#include "engine/scene/command_words.h"


CdReadDescriptor *find_packed_resource_descriptor(s32 flag_bit, s32 high_key, s32 low_key);
s32 install_resource_descriptor_at_front(s32 kind, s32 group, s32 id, s32 start_index);
void ensure_resource_at_front(s32 kind, s32 group, s32 id);
struct SceneCollider;
void run_town_object_script(struct SceneCollider *collider);
s32 find_resource_index_by_key(s32 kind, s32 group, s32 id);

#endif
