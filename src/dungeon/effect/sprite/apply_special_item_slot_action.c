#include "shared/monster_ids.h"
#include "common.h"
#include "dungeon/system.h"
#include "dungeon/effect/sprite.h"
#include "shared/dungeon_item_entries.h"
#include "shared/game_state.h"
#include "shared/item_ids.h"


/* Process entries whose first two bytes are 2 and 0x13 in the 20-entry table. */
void apply_special_item_slot_action(void) {
    DungeonItemEntry *entry;
    s32 entry_index;

    entry = GAME_STATE->items;
    for (entry_index = 0; entry_index < 0x14; entry_index++) {
        if ((entry->kind == ITEM_KIND_FAMILIAR) && (entry->subtype == MONSTER_KEWNE)) {
            release_entity_slot_and_update_flags(entry, 1);
        }
        entry += 1;
    }
}
