#include "shared/actor_status_flags.h"
#include "dungeon/level/tile_flags.h"
#include "dungeon/player/held_item_kind_data.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "common.h"
#include "dungeon/player/state.h"
#include "dungeon/actor/effect.h"
#include "engine/scene.h"
#include "slus.h"
#include "dungeon/system.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

/* Clear the item and compact the inventory list, end carrying or clear the floor selection and update its tile, as
 * appropriate. */
void clear_item_slot(DungeonItemEntry *item) {
    s16 entry_index;
    if (item != NULL) {
        CLEAR_ITEM_ENTRY(item);
        entry_index = find_table_value_index(item);
        if (entry_index >= 0) {
            compact_item_entry_table(entry_index);
            return;
        }
        if (item == &held_item_record) {
            PlayerRecord *player = dungeon_player_actor;
            player->carried_or_pushed_object = NULL;
            player->actor.creature.state_flags &= ~ACTOR_CARRYING;
            return;
        }
        if (item == &temporary_item_record || item == dungeon_player_actor->selected_floor_entry) {
            s16 record_index;
            CLEAR_ITEM_ENTRY(&temporary_item_record);
            record_index = get_bounded_stride_index(
                (unsigned long)dungeon_player_actor->selected_floor_entry,
                (unsigned long)dungeon_ground_items, DUNGEON_ITEM_BYTES, GROUND_ITEM_COUNT);
            if (record_index >= 0) {
                update_map_cell_flags_with_item_limit(dungeon_ground_item_positions[record_index].x,
                                                      dungeon_ground_item_positions[record_index].y, TILE_HAS_ITEM);
            }
            CLEAR_ITEM_ENTRY(dungeon_player_actor->selected_floor_entry);
        }
    }
}
