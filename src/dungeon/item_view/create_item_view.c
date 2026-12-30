#include "common.h"
#include "dungeon/system.h"

/* Create an item view with the supplied owner, context, mode, item entry and text; returns the view object. */
void *create_item_view(struct ObjectNodeHeader *owner, s32 related_context, s32 mode, struct DungeonItemEntry *item,
                       char *item_text) {
    return create_item_view_with_panels(owner, related_context, mode, item, item_text);
}
