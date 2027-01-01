#include "town/data.h"
#include "common.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"
#include "town/scene/theater_scene_entries.h"

/* Look up a key in theater_entry_value_response_entries and return the entry value. */
u8 *find_theater_entry_value(struct SceneObjectSet *unused_0, s32 unused_1, s32 lookup_key) {
    ScenePositionEntry *table_base = theater_entry_value_response_entries;
    s32 entry_index = find_eight_byte_entry_or_assert(table_base, lookup_key);

    return table_base[entry_index].response;
}
