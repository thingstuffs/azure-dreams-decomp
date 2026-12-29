#ifndef ENGINE_NODE_SCENE_SLOT_H
#define ENGINE_NODE_SCENE_SLOT_H

#include "common.h"
#include "shared/object_node.h"

#define SCENE_NODE_BODY_SIZE 0x104

/* One 0x124-byte slot of the scene node pool: an object node header and the payload area from which
 * allocate_list_node carves its sprite and position records. It clears 0x49 words of the slot. */
typedef struct SceneNodeSlot {
    ObjectNodeHeader header;
    u8 payload[SCENE_NODE_BODY_SIZE];
} SceneNodeSlot;

extern SceneNodeSlot scene_node_pool[0x100];

/* A complete scene node includes the object header and the body with its optional tail. */
enum SceneNodeSize {
    SCENE_NODE_WORDS = 0x49, /* Size of a whole scene node in words */
};

#endif
