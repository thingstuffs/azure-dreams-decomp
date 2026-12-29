#include "shared/monster_ids.h"
#include "common.h"
#include "dungeon/system.h"
#include "dungeon/effect/sprite.h"
#include "shared/dungeon_item_entries.h"
#include "shared/game_state.h"
#include "shared/item_ids.h"


/* Release the familiar of every Kewne item among the 20 inventory items, removing a deployed one from the floor. */
void release_carried_kewne_familiars(void) {
    DungeonItemEntry *entry;
    s32 entry_index;

    entry = GAME_STATE->items;
    for (entry_index = 0; entry_index < CARRIED_ITEM_COUNT; entry_index++) {
        if ((entry->kind == ITEM_KIND_FAMILIAR) && (entry->subtype == MONSTER_KEWNE)) {
            release_familiar_and_clear_item(entry, RELEASE_SLOT_DETACH);
        }
        entry += 1;
    }
}
