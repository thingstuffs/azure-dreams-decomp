#ifndef MORE_FRAGMENT_B48C8_H
#define MORE_FRAGMENT_B48C8_H
#include "common.h"
#include "shared/dungeon_floor.h"

typedef struct ActiveNode { struct ActiveNode *next; u8 pad[0x1E - 4]; u16 flags; } ActiveNode;
#include "dungeon/level/unlink_entity_node_api.h"
#endif
