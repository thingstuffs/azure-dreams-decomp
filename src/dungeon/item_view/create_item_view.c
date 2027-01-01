#include "common.h"
#include "dungeon/system.h"

/* Create an item view with the supplied owner, return list position, mode, item entry and text; returns the view object. */
struct ObjectNodeHeader *create_item_view(struct ObjectNodeHeader *owner, s32 return_list_position, s32 mode,
                                          struct DungeonItemEntry *item, char *item_text) {
    return create_item_view_with_panels(owner, return_list_position, mode, item, item_text);
}
