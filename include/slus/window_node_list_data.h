#ifndef SLUS_WINDOW_NODE_LIST_DATA_H
#define SLUS_WINDOW_NODE_LIST_DATA_H

#include "engine/node/scene_slot.h"

/* initialize_message_window_runtime_task clears a single node slot and
 * installs the callback read by both town initializers. The rest of the
 * resident storage lies outside the cleared slot. */
typedef struct WindowNodeStorage {
    SceneNodeSlot task;
    u8 pad_124[0x24];
} WindowNodeStorage;

extern WindowNodeStorage window_node_list_storage;

#endif
