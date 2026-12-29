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
static __inline__ DungeonItemEntry *terminate_entries(DungeonItemEntry *base, s32 count)
{
    base[count].kind = ITEM_KIND_NONE;
    base[count].subtype = 0;
    return base;
}

/* Lists the buildings that CheckBuildBuildingLand allows as items of kind ITEM_KIND_BUILDING, with an end mark. */
DungeonItemEntry *collect_buildable_building_items(DungeonItemEntry *entries_base) {
    s32 entry_count;
    s32 entry_id;

    entry_count = 0;
    entry_id = 0;
    do {
        if (town_scene_root->services->CheckBuildBuildingLand(entry_id) != 0) {
            entries_base[entry_count].subtype = entry_id;
            entries_base[entry_count].kind = ITEM_KIND_BUILDING;
            entries_base[entry_count].amount =
                entries_base[entry_count].flags = 0;
            entry_count += 1;
        }
        entry_id += 1;
    } while (entry_id < 0x43);

    return terminate_entries(entries_base, entry_count);
}
