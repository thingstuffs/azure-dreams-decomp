#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/record_ptrs.h"
#include "dungeon/player/item.h"


/* Copy the current entry attribute and set damage from the item category damage table. */
void copy_item_category_damage(u8 *entry, DungeonItemEntry *item) {
    entry[3] = primary_actor_record->luck;
    entry[0x26] = item_kind_damage_values[item->kind];
}
