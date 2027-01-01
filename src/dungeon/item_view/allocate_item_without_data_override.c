#include "dungeon/system.h"

/* Build the item view with panels and look up its text from the item. */
struct ObjectNodeHeader *create_item_view_without_data_override(struct ObjectNodeHeader *owner,
                                                                s32 return_list_position, s32 mode,
                                                                struct DungeonItemEntry *item) {
    return create_item_view_with_panels(owner, return_list_position, mode, item, NULL);
}
