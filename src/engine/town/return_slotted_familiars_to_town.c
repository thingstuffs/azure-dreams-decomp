#include "common.h"
#include "shared/game_state.h"
#include "town/item/carried_item_removal_by_pointer.h"

#include "engine/town.h"
#include "shared/dungeon_item_entries.h"
#include "shared/item_ids.h"
#include "town/shop.h"

/* Moves each familiar in the item list that has a town monster slot into that slot and deletes its item. */
void return_slotted_familiars_to_town(void) {
    if (GAME_STATE->item_list[0] != NULL) {
        GameState *game = GAME_STATE;
        DungeonItemEntry **entry_slot = &GAME_STATE->item_list[0];

        do {
            DungeonItemEntry *entry = *entry_slot;

            if (entry->kind == ITEM_KIND_FAMILIAR) {
                TownSlotSnapshot *snapshot = game->item_monsters + (entry->flags & FAMILIAR_RECORD_MASK);
                s8 slot_code = snapshot->town_monster_slot;
                s32 record_code = slot_code;

                if (record_code >= 0) {
                    itm_mon_koyaw_set(record_code & TOWN_MONSTER_RECORD_MASK, entry,
                                      &GAME_STATE->item_monsters[entry->flags & FAMILIAR_RECORD_MASK], 0);
                    del_t_item_w_ptr(*entry_slot);
                    continue;
                }
            }
            entry_slot++;
        } while (*entry_slot != NULL);
    }
}
