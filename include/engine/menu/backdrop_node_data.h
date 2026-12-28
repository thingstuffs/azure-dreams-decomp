#ifndef ENGINE_MENU_BACKDROP_NODE_DATA_H
#define ENGINE_MENU_BACKDROP_NODE_DATA_H

#include "engine/menu.h"
#include "shared/object_node.h"

/* The statically allocated node: the object node header, then the backdrop body. */
typedef struct MenuBackdropNode {
    ObjectNodeHeader header;
    SevenEntryMenuBackdropBody body;
} MenuBackdropNode;

extern MenuBackdropNode menu_backdrop_node_storage;

/* Draw routine that the static menu backdrop node is registered with. */
s32 menu_backdrop_tag(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

#endif
