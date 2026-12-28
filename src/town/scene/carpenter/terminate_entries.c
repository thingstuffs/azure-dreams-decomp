/* Collects callback-approved IDs into four-byte entries and appends a zero terminator. */
#include "shared/item_ids.h"
#include "shared/town_root.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/tagged_entries.h"

/*
 * Clears the first two bytes after count four-byte entries and returns the original entry-table
 * base.
 */
static __inline__ SceneTaggedEntry *terminate_entries(SceneTaggedEntry *base, s32 count)
{
    base[count].item_kind = 0;
    base[count].id = 0;
    return base;
}

/* Lists the buildings that CheckBuildBuildingLand allows as items of kind ITEM_KIND_BUILDING, with an end mark. */
SceneTaggedEntry *collect_buildable_building_items(SceneTaggedEntry *entries_base) {
    s32 entry_count;
    s32 entry_id;

    entry_count = 0;
    entry_id = 0;
    do {
        if (town_scene_root->services->CheckBuildBuildingLand(entry_id) != 0) {
            entries_base[entry_count].id = entry_id;
            entries_base[entry_count].item_kind = ITEM_KIND_BUILDING;
            entries_base[entry_count].trailing_bytes[0] =
                entries_base[entry_count].trailing_bytes[1] = 0;
            entry_count += 1;
        }
        entry_id += 1;
    } while (entry_id < 0x43);

    return terminate_entries(entries_base, entry_count);
}
