#include "common.h"
#include "town/event/object.h"
#include "shared/item_ids.h"

/* Returns whether the item is the town's music box. */
s32 is_music_box_item(DungeonItemEntry *item) {
    s32 matches;

    matches = 0;
    if (item->kind == ITEM_KIND_TOWN_ITEM) {
        matches = item->subtype == ITEM_MUSIC_BOX;
    }
    return matches;
}
