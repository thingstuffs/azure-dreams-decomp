#include "town/scene.h"
#include "common.h"
#include "town/scene/object.h"

/* Hide each object set entry whose index is listed before the 0xFF end mark. */
void mark_indexed_records_8000(SceneObjectSet *entries, u8 *entry_indices) {
    u8 *index_cursor = entry_indices;

    if (*index_cursor != 0xFF) {
        do {
            entries[*index_cursor].flags |= OBJECT_SET_HIDDEN;
            index_cursor++;
        } while (*index_cursor != 0xFF);
    }
}
