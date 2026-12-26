/* Apply pending values to flagged player records. */
#include "town/player/pending_record_values_g00577.h"
#include "town/player.h"

/* Looks up a table value using the signed low 16 bits of the index. */
AnimationFrameEntry *get_town_record_by_index(s32 index) {
    SpriteFrameGroup *table = (*reference_tile_object.animation_resource)->parts.list.groups;
    index = (s16)index;
    return table[index].entries;
}

/* Walks active records and installs the callback in each command carrying flag 0x20. */
void set_flagged_record_values(AnimationFrameEntry *records, SpritePartCallback callback)
{
    s32 entryIndex;
    s32 lastEntryFlag;

    s32 i;

    for (i = 0; records[i].value != 0; i++) {
        entryIndex = 0;
        do {
            /* BYTES: the callback flag is tested in the whole first word; tested as the member it is loaded as a byte. */
            if (*(u32 *)&records[i].source.commands[entryIndex].flags & 0x20) {
                records[i].source.commands[entryIndex].data.callback = callback;
            }
            lastEntryFlag = records[i].source.commands[entryIndex].flags & 0x80;
            entryIndex++;
        } while (!lastEntryFlag);
    }
}

/* Resolve the low-byte index, apply its value, and clear the pending state. */
void apply_pending_indexed_value(s32 index, SpritePartCallback callback) {
    SpritePartCommand **pending_state;
    set_flagged_record_values(get_town_record_by_index(index & 0xFF), callback);
    pending_state = pending_record_value;
    *pending_state = 0;
}

/* Apply the table entry selected by the signed low-halfword index and clear pending state. */
void apply_pending_table_entry(s32 index, SpritePartCallback callback) {
    s32 shifted_index = (s16)index;
    SpriteFrameGroup *entries;
    entries = (*loaded_town_resource_attributes[0])->parts.list.groups;

    set_flagged_record_values(entries[shifted_index].entries, callback);
    pending_record_value[0] = 0;
}
