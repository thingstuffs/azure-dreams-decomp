#include "shared/object_node_flags.h"
#include "dungeon/level/tile_flags.h"
#include "common.h"
#include "shared/object_flags.h"

#include "dungeon/level/floor_object_positions.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

/* Clears a slot's state and flags any attached entity before detaching it. */
#include "dungeon/level.h"

void clear_slot_and_detach_entity(s32 slot_index) {
    DungeonFloorObjectPosition *slot_base;
    DungeonFloorObjectPosition *slot;
    ObjectNodeHeader *entity;
    u16 entity_flags;
    s32 global_flags;

    slot_base = dungeon_floor_object_positions;
    CLEAR_ITEM_ENTRY(&floor_objects[slot_index]);
    slot = &slot_base[slot_index];
    update_map_cell_flags_with_item_limit(slot->x, slot->y, TILE_HAS_OBJECT);
    entity = slot->attached_node;
    if (entity != NULL) {
        entity_flags = entity->flags;
        global_flags = object_flag_block.flags;
        entity->flags = entity_flags | NODE_REMOVE;
        object_flag_block.flags = global_flags | OBJECT_REMOVE_PENDING;
        slot->attached_node = NULL;
    }
}
