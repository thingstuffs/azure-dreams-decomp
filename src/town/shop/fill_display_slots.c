#include "common.h"
#include "shared/entity.h"
#include "sdk/libc.h"
#include "town/shop.h"

/* Fill up to three output slots from source entries and clear unused slots. */
void fill_display_slots(ActorRecord *source, ItemMenuPart **output) {
    DungeonItemEntry *entries[3];
    s32 index;
    s32 slot_count;
    s32 scan_base;
    s32 has_room;
    DungeonItemEntry *entry;
    ItemMenuPart *part;
    ItemMenuPart **slot_cursor;
    DungeonItemEntry **entry_cursor;

    slot_count = 0;
    index = slot_count;
    do {
        if (source->abilities[index].id != 0) {
            populate_action_display_row(&source->abilities[index], output, slot_count);
            slot_count += 1;
        }
        index += 1;
    } while (index < 3);
    bzero(entries, 0xC);
    collect_selected_record_values((s32 *)entries, source);
    index = 0;
    has_room = slot_count < 3;
    scan_base = slot_count;
    if (has_room != 0) {
        entry_cursor = entries;
        do {
            entry = *entry_cursor;
            if (entry != 0) {
                populate_display_row(entry, output, slot_count);
                slot_count += 1;
            }
            index += 1;
            entry_cursor++;
        } while ((index + scan_base) < 3);
    }
    if ((slot_count < 3) && (source->carried_item.kind != 0)) {
        populate_display_row(&source->carried_item, output, slot_count);
        slot_count += 1;
    }
    index = slot_count;
    if (index < 3) {
        slot_cursor = (ItemMenuPart **)(index * sizeof(*output) + (unsigned long)output);
        do {
            part = slot_cursor[14];
            slot_cursor++;
            index += 1;
            part->handler = 0;
        } while (index < 3);
    }
}
/* MECHANISM: A 3-pointer stack array forces the retail 0x40 frame. */
