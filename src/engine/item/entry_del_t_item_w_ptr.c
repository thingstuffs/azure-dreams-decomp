#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "town/shop/item_pointer_removal_g00615.h"
#include "shared/item_ids.h"

#include "engine/item.h"
#include "town/shop.h"

/* Process type-0x13 entries whose indexed status is negative. */
void delete_negative_status_familiar_items(void)
{
    if (GAME_STATE->item_list[0] != 0) {
        u32 target_type = ITEM_KIND_FAMILIAR;
        GameState *game = GAME_STATE;
        DungeonItemEntry **entry_slot = &GAME_STATE->item_list[0];

        do {
            DungeonItemEntry *entry = *entry_slot;

            if (entry->kind == target_type) {
                TownSlotSnapshot *snapshot = game->item_monsters + (entry->flags & FAMILIAR_RECORD_MASK);
                s8 status = snapshot->town_monster_slot;

                if (status < 0) {
                    del_t_item_w_ptr(entry);
                    continue;
                }
            }
            entry_slot++;
        } while (*entry_slot != 0);
    }
}
