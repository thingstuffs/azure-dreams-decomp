#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/player/item.h"
#include "engine/scene.h"
#include "shared/game_state.h"
#include "dungeon/player/familiar_record.h"
#include "shared/item_ids.h"

/* A familiar_record_slots entry points to the live actor or to its saved copy in familiar_record_storage. */

/* Clear the saved species bytes, then snapshot each familiar referenced by an inventory item with a populated slot. */
void snapshot_inventory_familiar_records(void) {
    TownSlotSnapshot *slot;
    DungeonItemEntry *item;
    void *linked_slot;
    s32 count;
    u32 slot_index;

    slot = GAME_STATE->item_monsters;
    for (count = FAMILIAR_RECORD_COUNT - 1; count >= 0; count--) {
        slot->species = TOWN_SLOT_EMPTY_SPECIES;
        slot++;
    }

    item = GAME_STATE->items;
    for (count = 0; count < CARRIED_ITEM_COUNT; count++) {
        if (item->kind == ITEM_KIND_FAMILIAR) {
            slot_index = item->flags & FAMILIAR_RECORD_MASK;
            linked_slot = familiar_record_slots[slot_index];
            if (linked_slot != NULL) {
                build_entity_slot_snapshot(&GAME_STATE->item_monsters[slot_index], linked_slot);
            }
        }
        item++;
    }
}
