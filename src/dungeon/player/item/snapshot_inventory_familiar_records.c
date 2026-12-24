#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/player/item.h"
#include "engine/scene.h"
#include "shared/game_state.h"
#include "dungeon/player/familiar_record.h"

/* A slot points to either the live actor or its saved 0x8C prefix. */

/* Resets slot state and updates slots referenced by records of type 0x13. */
void snapshot_inventory_familiar_records(void)
{
    TownSlotSnapshot *slot;
    u8 *record;
    void **slot_table;
    s32 record_type;
    void *linked_slot;
    s32 count;
    u32 slot_index;

    slot = GAME_STATE->item_monsters;
    for (count = 0x13; count >= 0; count--) {
        slot->species = 0;
        slot++;
    }

    count = 0;
    record_type = 0x13;
    slot_table = familiar_record_slots;
    record = &GAME_STATE->items[0].flags;
loop_1:
    if (record[-2] == record_type) {
        slot_index = record[0] & FAMILIAR_RECORD_MASK;
        linked_slot = slot_table[slot_index];
        if (linked_slot != 0) {
            build_entity_slot_snapshot(&GAME_STATE->item_monsters[slot_index], linked_slot);
        }
    }
    count++;
    record += 4;
    if (count < 0x14)
        goto loop_1;
}
