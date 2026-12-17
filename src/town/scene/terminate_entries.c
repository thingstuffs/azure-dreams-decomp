/* Collects callback-approved IDs into four-byte entries and appends a zero terminator. */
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
    u32 offset = count * 4;
    SceneTaggedEntry *end;
    offset += (u32)base;
    end = (SceneTaggedEntry *)offset;
    end->tag = 0;
    end->id = 0;
    return base;
}

/* Build a terminated list of four-byte entries for IDs accepted by the callback. */
SceneTaggedEntry *collect_enabled_tagged_entries(register SceneTaggedEntry *entries_base) {
    s32 entry_count;
    register s32 entry_id;
    s32 entry_tag;
    TownResidentPage *globals_page;

    entry_count = 0;
    entry_id = 0;
    globals_page = (TownResidentPage *)0x80010000;
    entry_tag = 0x17;
    do {
        if (globals_page->scene_root->services->callback_070(entry_id) != 0) {
            entries_base[entry_count].id = entry_id;
            entries_base[entry_count].tag = entry_tag;
            entries_base[entry_count].trailing_bytes[1] = 0;
            entries_base[entry_count].trailing_bytes[0] = 0;
            entry_count += 1;
        }
        entry_id += 1;
    } while (entry_id < 0x43);

    return terminate_entries(entries_base, entry_count);
}
