#include "slus/sort_rank_81540.h"

/*
 * Counts the initial run of records whose field at offset 1 matches the first record, advancing
 * the supplied pointer table.
 */
s32 count_entries_matching_first(DungeonItemEntry **entries)
{
    s32 count;
    s32 first_value;
    DungeonItemEntry **entry;

    entry = entries;
    first_value = (*entry)->kind;
    count = 0;
    /* BUG: the table ends in a null pointer, and retail loads the kind through each entry before the cursor test
     * (0x8004AFFC, 0x8004B004), so at the terminator it reads the kind byte at address 1 through a null item.
     * Harmless on the console: the low 64 KB is mapped kernel RAM, so the load does not fault. */
    while (entry != 0 && (*entry)->kind == first_value) {
        entry += 1;
        count += 1;
    }
    return count;
}
