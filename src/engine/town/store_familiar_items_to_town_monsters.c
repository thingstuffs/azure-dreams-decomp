#include "common.h"
#include "town/shop.h"
#include "shared/game_state.h"

#include "engine/scene.h"
#include "shared/dungeon_item_entries.h"
#include "shared/item_ids.h"

/* Stores the carried familiar items and their monster records in the town's monster hut, each in its recorded slot,
 * if it has one. */
void store_familiar_items_to_town_monsters(void) {
    s32 repeat;
    DungeonItemEntry **cursor;
    DungeonItemEntry *entry;
    GameState *game;
    TownSlotSnapshot *snapshot;
    s8 slot_code;
    s32 record_code;

    if (GAME_STATE->item_list[0] != NULL) {
        game = GAME_STATE;
        cursor = GAME_STATE->item_list;
        do {
            entry = *cursor;
            if (entry->kind == ITEM_KIND_FAMILIAR) {
                snapshot = game->item_monsters + (entry->flags & FAMILIAR_RECORD_MASK);
                slot_code = snapshot->town_monster_slot;
                record_code = slot_code;
                if (record_code >= 0) {
                    itm_mon_koyaw_set(record_code & TOWN_MONSTER_RECORD_MASK, entry,
                                      &GAME_STATE->item_monsters[entry->flags & FAMILIAR_RECORD_MASK], 1);
                }
            }
            cursor++;

            repeat = (*cursor != NULL);
        } while (repeat);
    }
}
