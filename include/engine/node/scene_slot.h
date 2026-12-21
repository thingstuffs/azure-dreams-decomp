#ifndef ENGINE_NODE_SCENE_SLOT_H
#define ENGINE_NODE_SCENE_SLOT_H

#include "common.h"
#include "shared/object_node.h"

/* One 0x124-byte slot of the scene node pool: an object node header and the payload area allocate_list_node carves
 * its sprite and position records from (the allocator clears 0x49 words of it). */
typedef struct SceneNodeSlot {
    ObjectNodeHeader header;
    u8 payload[0x104];
} SceneNodeSlot;

extern SceneNodeSlot scene_node_pool[0x100];

/* The removal setters import only the first word of the resident object flag block. */
extern int D_800814A0;

#endif
