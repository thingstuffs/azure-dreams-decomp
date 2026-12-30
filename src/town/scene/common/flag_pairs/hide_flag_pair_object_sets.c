#include "common.h"
#include "town/scene.h"
#include "town/scene/object.h"

/* Hides each indexed record listed before the 0xFF end mark. */
void hide_flag_pair_object_sets(FlagPairObjectSet *records, u8 *indices) {
    u8 *index_cursor;

    for (index_cursor = indices; *index_cursor != 0xFF; index_cursor++) {
        records[*index_cursor].flags |= OBJECT_SET_HIDDEN;
    }
}
