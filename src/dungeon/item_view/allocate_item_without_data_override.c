#include "dungeon/system.h"

/* Build the item view with panels and look up its text from the item. */
void *create_item_view_without_data_override(struct ObjectNodeHeader *owner, s32 context, s32 mode,
                                             struct DungeonItemEntry *item) {
    return create_item_view_with_panels(owner, context, mode, item, NULL);
}
