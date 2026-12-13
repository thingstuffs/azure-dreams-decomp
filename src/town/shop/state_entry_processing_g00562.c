/* State entry processing. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800A2608, CL:town/func_800A265C, CL:town/func_800A2724. */
#include "town/shop/state_entry_processing_g00562.h"
#include "town/shop.h"
#include "engine/object.h"
#include "engine/scene.h"
#include "shared/game_state.h"

/* Load a record into the shared buffer, process it, and write it back. */
void refresh_entity_slot_snapshot(s32 record_ref) {
    restore_actor_stats_from_snapshot(&town_actor_scratch, record_ref);
    reset_person_object_entries(&town_actor_scratch);
    build_entity_slot_snapshot(record_ref, &town_actor_scratch);
}

/* Processes entries in state 19 and triggers their associated sounds. */
void refresh_active_slot_snapshots(void) {
    s32 entry_count;
    s32 entry_index;
    GameState *state_page;
    u8 state;

    entry_count = town_record_capacities[find_target_index_in_list()];
    state_page = GAME_STATE;
    for (entry_index = 0; entry_index < entry_count; entry_index++) {
        state = state_page->town_monster_entries[entry_index].kind;
        if (state != 0) {
            if (state == 19) {
                refresh_entity_slot_snapshot((s32)(0x80010A80 +
                    (state_page->town_monster_entries[entry_index].flags & 0x3F) * sizeof(TownSlotSnapshot)));
                set_resident_bitmap_bit(paired_scene_flag_ids[entry_index]);
            }
        }
    }
}

/*
 * Walks the zero-terminated town item pointer table and processes the 84-byte record selected by
 * each type-0x13 object byte-3 low five bits.
 */
void refresh_item_list_snapshots(void) {
    DungeonItemEntry **object_entry;
    DungeonItemEntry *object;
    s32 object_type;
    u32 table_base;

    if (town_item_list != 0) {
        object_type = 0x13;

        table_base = 0x800102F0;

        object_entry = GAME_STATE->item_list;
        do {
            object = *object_entry;
            if (object->kind == object_type) {
                refresh_entity_slot_snapshot((s32)((object->flags & 0x1F) * sizeof(TownSlotSnapshot) + table_base));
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
