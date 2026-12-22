#include "dungeon/system.h"

/* Forwards the item request with no data override. */
void *allocate_item_without_data_override(void *owner, s32 context, s32 mode, void *descriptor) {
    /* owner is passed as an s32 because allocate_item_object stores the address in a signed word. */
    return allocate_item_object((s32)(unsigned long)owner, context, mode, descriptor, 0);
}
