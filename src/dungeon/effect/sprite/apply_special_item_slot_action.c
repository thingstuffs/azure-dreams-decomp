#include "common.h"
#include "m2c_compat.h"
#include "dungeon/system.h"
#include "dungeon/effect/sprite.h"
#include "shared/dungeon_item_entries.h"
#include "shared/game_state.h"


/* Process entries whose first two bytes are 2 and 0x13 in the 20-entry table. */
void apply_special_item_slot_action(void) {
    DungeonItemEntry *entry;
    s32 entry_index;

    entry = GAME_STATE->items;
    entry_index = 0;
    do {
        if ((entry->kind == 0x13) && (entry->subtype == 2)) {
            release_entity_slot_and_update_flags(entry, 1);
        }
        entry_index += 1;
        entry += 1;
    } while (entry_index < 0x14);
}
