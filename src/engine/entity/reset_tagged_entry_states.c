#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/game_state.h"
#include "engine/entity.h"
#include "shared/item_ids.h"

/* Replace state 0x39 with 2 in entries tagged 0x13 and their linked records. */
void reset_tagged_entry_states(void) {
    s32 slot;
    u32 index;

    for (slot = 0x3F; slot >= 0; slot--) {
        if (GAME_STATE->town_monster_entries[slot].kind == ITEM_KIND_FAMILIAR && GAME_STATE->town_monster_entries[slot].subtype == 0x39) {
            index = GAME_STATE->town_monster_entries[slot].flags & TOWN_MONSTER_RECORD_MASK;
            GAME_STATE->town_monster_entries[slot].subtype = 2;
            GAME_STATE->town_monsters[index].species = 2;
        }
    }
    for (slot = 0x13; slot >= 0; slot--) {
        if (GAME_STATE->items[slot].kind == ITEM_KIND_FAMILIAR && GAME_STATE->items[slot].subtype == 0x39) {
            GAME_STATE->items[slot].subtype = 2;
        }
        if (GAME_STATE->carry.items[slot].kind == ITEM_KIND_FAMILIAR && GAME_STATE->carry.items[slot].subtype == 0x39) {
            index = GAME_STATE->carry.items[slot].flags & FAMILIAR_RECORD_MASK;
            GAME_STATE->carry.items[slot].subtype = 2;
            GAME_STATE->carry.familiar_records[index].species = 2;
        }
    }
}
