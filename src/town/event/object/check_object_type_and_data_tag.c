#include "common.h"
#include "town/event/object.h"

/* All three callers pass the item subtype byte immediately followed by the kind. */
s32 check_object_type_and_data_tag(DungeonItemEntry *item) {
    s32 matches;

    matches = 0;
    if (item->kind == 0xD) {
        matches = item->subtype == 4;
    }
    return matches;
}
