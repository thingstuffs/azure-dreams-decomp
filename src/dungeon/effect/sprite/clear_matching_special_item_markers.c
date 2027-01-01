#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/game_state.h"
#include "dungeon/effect/sprite.h"
#include "shared/item_ids.h"
#include "shared/monster_ids.h"

/* Removes every Kewne familiar from the town storage and clears the species in its monster record. */
void remove_town_kewne_familiars(void) {
    s32 slot_index;
    GameState *game;
    s32 match_byte1;
    s32 match_byte0;
    DungeonItemEntry *entry;

    slot_index = TOWN_MONSTER_COUNT - 1;
    game = GAME_STATE;
    match_byte1 = ITEM_KIND_FAMILIAR;
    match_byte0 = MONSTER_KEWNE;
    entry = &game->town_monster_entries[TOWN_MONSTER_COUNT - 1];
    do {
        if (game->town_monster_entries[slot_index].kind == match_byte1 &&
            game->town_monster_entries[slot_index].subtype == match_byte0) {
            u32 record_index = game->town_monster_entries[slot_index].flags & TOWN_MONSTER_RECORD_MASK;
            TownSlotSnapshot *record = &game->town_monsters[record_index];

            record->species = TOWN_SLOT_EMPTY_SPECIES;
            CLEAR_ITEM_ENTRY(entry);
        }
        entry--;
        slot_index--;
    } while (slot_index >= 0);
}
