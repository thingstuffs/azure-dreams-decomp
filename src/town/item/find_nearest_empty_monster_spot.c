#include "town/menu.h"
#include "common.h"
#include "town/map/variant_data.h"
#include "shared/entity.h"
#include "engine/resource.h"
#include "town/shop.h"
#include "town/scene/monster_hut/timed_item_slot_targeting.h"
#include "town/data.h"
#include "slus/data.h"
#include "shared/item_ids.h"

/* Among monster spots with item kind zero, return the item slot nearest the given position by estimated XY distance.
 * Return -1 if none qualifies. */
s32 find_nearest_empty_monster_spot(s32 record_set, ObjectPosition *position)
{
    s32 best_distance = 0x7FFFFFFF;
    s32 count = town_record_capacities[record_set];
    TownRectangle *rectangle = town_script_state_slots[0];
    TownSpawnEntry *records = rectangle->entry_list[1];
    s16 base_x = rectangle->origin_x;
    s16 base_y = rectangle->origin_y;
    s32 nearest = 0;
    s32 i;

    for (i = 0; i < count; i++) {
        if (GAME_STATE->town_monster_entries[i].kind == ITEM_KIND_NONE) {
            s32 distance = estimate_vector_length(
                ((s16)records[i].x_offset + base_x - position->x.w.i) << 16,
                ((s16)records[i].y_offset + base_y - position->y.w.i) << 16);

            if (distance < best_distance) {
                best_distance = distance;
                nearest = i;
            }
        }
    }
    return best_distance == 0x7FFFFFFF ? -1 : records[nearest].item_slot;
}

