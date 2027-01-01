/* Restore familiar stats in hut and carried-item snapshots. For familiar entries within hut capacity,
 * also set the slot's resident bit, skipping flag IDs 0 and 1. */
#include "shared/dungeon_item_entries.h"
#include "town/system/refresh_familiar_snapshots.h"
#include "engine/town.h"
#include "town/shop.h"
#include "engine/object.h"
#include "engine/scene.h"
#include "shared/item_ids.h"
#include "shared/game_state.h"

/* Use the shared actor buffer to clear status effects, refill HP and MP and restore base attack and defense, then
 * save the refreshed snapshot. */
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
    GameState *game;
    u8 item_kind;

    entry_count = town_record_capacities[get_monster_hut_size_index()];
    game = GAME_STATE;
    for (entry_index = 0; entry_index < entry_count; entry_index++) {
        item_kind = game->town_monster_entries[entry_index].kind;
        if (item_kind != ITEM_KIND_NONE) {
            if (item_kind == ITEM_KIND_FAMILIAR) {
                refresh_entity_slot_snapshot(&GAME_STATE->town_monsters[game->town_monster_entries[entry_index].flags &
                                                                        TOWN_MONSTER_RECORD_MASK]);
                set_resident_bitmap_bit(paired_scene_flag_ids[entry_index]);
            }
        }
    }
}

/* Refreshes the monster snapshot of each familiar in the item list. */
void refresh_item_list_snapshots(void) {
    DungeonItemEntry **items;
    s32 i;
    DungeonItemEntry *object;

    if (GAME_STATE->item_list[0] != NULL) {
        items = GAME_STATE->item_list;
        i = 0;
        do {
            object = items[i];
            if (object->kind == ITEM_KIND_FAMILIAR) {
                refresh_entity_slot_snapshot(&GAME_STATE->item_monsters[object->flags & FAMILIAR_RECORD_MASK]);
            }
            i++;
        } while (items[i] != NULL);
    }
}

/* Calls refresh_active_slot_snapshots followed by refresh_item_list_snapshots. */
void refresh_all_snapshots(void) {
    refresh_active_slot_snapshots();
    refresh_item_list_snapshots();
}
