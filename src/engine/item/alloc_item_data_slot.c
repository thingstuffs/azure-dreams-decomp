#include "common.h"
#include "shared/resident_resources.h"
#include "engine/item.h"


/* Stores the two keys in the first free item data slot and returns its record, or 0 when all 20 slots are taken. */
ItemDataSlotRecord *alloc_item_data_slot(s32 first_value, s32 second_value)
{
    ItemDataSlotRecord *record = 0;
    s32 slot = find_item_data_slot(0, 0);

    if (slot < 0x14) {
        record = GAME_STATE->item_data + slot;
        GAME_STATE->item_data_keys[slot].category = first_value;
        GAME_STATE->item_data_keys[slot].record_index = second_value;
    }

    return record;
}
