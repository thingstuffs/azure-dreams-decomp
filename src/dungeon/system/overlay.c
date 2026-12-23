#include "dungeon/system.h"

/* Forwards the item request with no data override. */
void *allocate_item_without_data_override(struct ObjectNodeHeader *owner, s32 context, s32 mode, struct DungeonItemEntry *item) {
    return allocate_item_object(owner, context, mode, item, 0);
}
