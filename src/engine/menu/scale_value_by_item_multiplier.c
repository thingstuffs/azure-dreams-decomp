#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/game_state.h"
#include "engine/menu.h"
#include "engine/item.h"

/* Returns the value raised by a quarter of itself for each level of the familiar that the item stands for. */
s32 scale_value_by_familiar_level(s32 value, DungeonItemEntry *entry_selector,
                                   ItemCategory *unused_2, ItemRecord *unused_3) {
    u32 base_value = value;
    TownSlotSnapshot *table = GAME_STATE->item_monsters;

    return base_value + ((base_value >> 2) * table[entry_selector->flags & FAMILIAR_RECORD_MASK].level);
}
