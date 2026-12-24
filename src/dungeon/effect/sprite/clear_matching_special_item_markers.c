#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/game_state.h"
#include "dungeon/effect/sprite.h"
#include "shared/item_ids.h"

/* Clears matching table entries and the associated byte in each indexed record. */
void clear_matching_special_item_markers(void) {
    s32 slot_index;
    GameState *table_base;
    s32 match_byte1;
    s32 match_byte0;
    DungeonItemEntry *entry;
    u32 record_index;

    slot_index = 0x3F;
    table_base = GAME_STATE;
    match_byte1 = ITEM_KIND_FAMILIAR;
    match_byte0 = 2;
    entry = &table_base->town_monster_entries[63];
    do {
        if (table_base->town_monster_entries[slot_index].kind == match_byte1 && table_base->town_monster_entries[slot_index].subtype == match_byte0) {
            record_index = table_base->town_monster_entries[slot_index].flags & TOWN_MONSTER_RECORD_MASK;
            (record_index + table_base->town_monsters)->species = 0;
            *(u32 *)entry = 0;
        }
        entry--;
        slot_index--;
    } while (slot_index >= 0);
}
