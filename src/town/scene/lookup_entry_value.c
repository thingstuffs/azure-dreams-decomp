#include "common.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"
#include "town/scene/theater_scene_entries.h"


/* Look up a key in D_80018D78 and return the entry value. */
void *lookup_entry_value(s32 unused_first, s32 unused_second, s32 lookup_key) {
    ScenePositionEntry *table_base = D_80018D78;
    s32 entry_index = find_eight_byte_entry_or_assert(table_base, lookup_key);

    return table_base[entry_index].result;
}
