/* State entry processing. */
#include "shared/dungeon_item_entries.h"
#include "town/shop/state_entry_processing_g00562.h"
#include "engine/town.h"
#include "town/shop.h"
#include "engine/object.h"
#include "engine/scene.h"
#include "shared/item_ids.h"
#include "shared/game_state.h"

/* Load a record into the shared buffer, process it, and write it back. */
void refresh_entity_slot_snapshot(TownSlotSnapshot *snapshot) {
    restore_actor_stats_from_snapshot(&town_actor_scratch.creature, snapshot);
    clear_actor_status_and_restore_stats(&town_actor_scratch);
    build_entity_slot_snapshot(snapshot, &town_actor_scratch);
}

/* For each familiar among the town monster entries within capacity, refreshes its snapshot and sets the resident flag
 * of that entry. */
void refresh_active_slot_snapshots(void) {
    s32 entry_count;
    s32 entry_index;
    GameState *state_page;
    u8 state;

    entry_count = town_record_capacities[get_monster_hut_size_index()];
    state_page = GAME_STATE;
    for (entry_index = 0; entry_index < entry_count; entry_index++) {
        state = state_page->town_monster_entries[entry_index].kind;
        if (state != 0) {
            if (state == ITEM_KIND_FAMILIAR) {
                refresh_entity_slot_snapshot(&GAME_STATE->town_monsters[state_page->town_monster_entries[entry_index].flags & TOWN_MONSTER_RECORD_MASK]);
                set_resident_bitmap_bit(paired_scene_flag_ids[entry_index]);
            }
        }
    }
}

/* Refreshes the monster snapshot of each familiar in the item list. */
void refresh_item_list_snapshots(void) {
    DungeonItemEntry **object_entry;
    DungeonItemEntry *object;
    s32 object_type;
    u32 table_base;

    if (GAME_STATE->item_list[0] != 0) {
        object_type = ITEM_KIND_FAMILIAR;

        table_base = 0x800102F0;

        object_entry = GAME_STATE->item_list;
        do {
            object = *object_entry;
            if (object->kind == object_type) {
                /* BYTES: Indexing the snapshots swaps the operands of the snapshot address. */
                refresh_entity_slot_snapshot((TownSlotSnapshot *)((object->flags & FAMILIAR_RECORD_MASK) * sizeof(TownSlotSnapshot) + table_base));
            }
            object_entry++;
        } while (*object_entry != 0);
    }
}

/* Calls refresh_active_slot_snapshots followed by refresh_item_list_snapshots. */
void refresh_all_snapshots(void) {
    refresh_active_slot_snapshots();
    refresh_item_list_snapshots();
}
