#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "town/item/carried_item_removal_by_pointer.h"
#include "shared/item_ids.h"

#include "engine/item.h"
#include "town/shop.h"

/* Delete from the item list every familiar item whose stored familiar has a negative town_monster_slot. */
void remove_negative_town_slot_familiar_items(void) {
    if (GAME_STATE->item_list[0] != NULL) {
        u32 target_type = ITEM_KIND_FAMILIAR;
        GameState *game = GAME_STATE;
        DungeonItemEntry **entry_slot = &GAME_STATE->item_list[0];

        do {
            DungeonItemEntry *entry = *entry_slot;

            if (entry->kind == target_type) {
                TownSlotSnapshot *snapshot = game->item_monsters + (entry->flags & FAMILIAR_RECORD_MASK);
                s8 town_slot = snapshot->town_monster_slot;

                if (town_slot < 0) {
                    del_t_item_w_ptr(entry);
                    continue;
                }
            }
            entry_slot++;
        } while (*entry_slot != NULL);
    }
}
