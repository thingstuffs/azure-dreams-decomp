#include "common.h"
#include "town/shop.h"
#include "shared/game_state.h"

#include "engine/scene.h"
#include "shared/dungeon_item_entries.h"
#include "shared/item_ids.h"


/* Process ITEM_KIND_FAMILIAR entries with nonnegative codes in their indexed records. */
void refresh_monster_items_from_creature_records(void) {
    s32 repeat;
    DungeonItemEntry **cursor;
    DungeonItemEntry *entry;
    GameState *game;
    TownSlotSnapshot *snapshot;
    s8 slot_code;
    s32 record_code;

    if (GAME_STATE->item_list[0] != 0) {
        game = GAME_STATE;
        cursor = GAME_STATE->item_list;
        do {
            entry = *cursor;
            if (entry->kind == ITEM_KIND_FAMILIAR) {
                snapshot = game->item_monsters + (entry->flags & FAMILIAR_RECORD_MASK);
                slot_code = snapshot->town_monster_slot;
                record_code = slot_code;
                if (record_code >= 0) {
                    itm_mon_koyaw_set(record_code & 0x3F, entry,
                                      &GAME_STATE->item_monsters[entry->flags & FAMILIAR_RECORD_MASK], 1);
                }
            }
            cursor++;

            repeat = (*cursor != 0);
        } while (repeat);
    }
}
