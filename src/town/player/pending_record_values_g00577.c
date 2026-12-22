/* Apply pending values to flagged player records. */
#include "town/player/pending_record_values_g00577.h"
#include "town/player.h"

/* Looks up a table value using the signed low 16 bits of the index. */
TownRecord *get_town_record_by_index(s32 index) {
    TownRecord **table = **reference_tile_record_directory_alias.records;
    index = (s16)index;
    return table[index];
}

/* Walks active records and writes the supplied value to +8 of each entry carrying flag 0x20. */
void set_flagged_record_values(TownRecord *record, s32 entryValue)
{
    s32 entryIndex;
    s32 lastEntryFlag;

    s32 i;

    for (i = 0; record[i].active != 0; i++) {
        entryIndex = 0;
        do {
            /* BYTES: the callback flag is tested in the whole first word. */
            if (*(u32 *)&record[i].data[entryIndex].flags & 0x20) {
                *(s32 *)&record[i].data[entryIndex].data.callback = entryValue;
            }
            lastEntryFlag = record[i].data[entryIndex].flags & 0x80;
            entryIndex++;
        } while (!lastEntryFlag);
    }
}

/* Resolve the low-byte index, apply its value, and clear the pending state. */
void apply_pending_indexed_value(s32 index, s32 value) {
    s32 *pending_state;
    set_flagged_record_values(get_town_record_by_index(index & 0xFF), value);
    pending_state = pending_record_value;
    *pending_state = 0;
}

/* Apply the table entry selected by the signed low-halfword index and clear pending state. */
void apply_pending_table_entry(s32 index, s32 entryValue) {
    s32 shifted_index = (s16)index;
    TownRecord **entries;
    entries = **loaded_town_resource_attributes;

    set_flagged_record_values(entries[shifted_index], entryValue);
    pending_record_value[0] = 0;
}
