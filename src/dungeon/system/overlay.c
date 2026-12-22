#include "dungeon/system.h"

/* Forwards the item request with no data override. */
void *allocate_item_without_data_override(struct ObjectNodeHeader *owner, s32 context, s32 mode, struct DungeonItemEntry *item) {
    /* owner is passed as an s32 because allocate_item_object stores the address in a signed word. */
    return allocate_item_object((s32)(unsigned long)owner, context, mode, item, 0);
}
