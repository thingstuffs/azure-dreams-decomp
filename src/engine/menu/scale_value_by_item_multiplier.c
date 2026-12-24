#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/game_state.h"
#include "engine/menu.h"
#include "engine/item.h"

/*
 * Adds the unsigned base shifted right two bits times the slot snapshot byte +0x11 multiplier
 * selected by the low five bits of entry_selector->flags.
 */
s32 scale_value_by_item_multiplier(s32 value, DungeonItemEntry *entry_selector,
                                   ItemCategory *unused_2, ItemRecord *unused_3) {
    u32 base_value = value;
    TownSlotSnapshot *table = GAME_STATE->item_monsters;

    return base_value + ((base_value >> 2) * table[entry_selector->flags & FAMILIAR_RECORD_MASK].level);
}
