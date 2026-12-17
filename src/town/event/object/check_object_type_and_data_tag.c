#include "common.h"
#include "town/event/object.h"

/* All three callers pass the item subtype byte immediately followed by the kind. */
s32 check_object_type_and_data_tag(u8 *item_tag) {
    s32 matches;

    matches = 0;
    if (item_tag[1] == 0xD) {
        matches = item_tag[0] == 4;
    }
    return matches;
}
