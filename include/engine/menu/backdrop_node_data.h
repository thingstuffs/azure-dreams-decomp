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

#endif
