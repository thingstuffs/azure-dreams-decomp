#include "common.h"
#include "town/event/object.h"
#include "shared/item_ids.h"

/* All three callers pass the item subtype byte immediately followed by the kind. */
s32 check_object_type_and_data_tag(DungeonItemEntry *item) {
    s32 matches;

    matches = 0;
    if (item->kind == ITEM_KIND_TOWN_ITEM) {
        matches = item->subtype == ITEM_MUSIC_BOX;
    }
    return matches;
}
