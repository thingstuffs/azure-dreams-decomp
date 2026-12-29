#include "town/menu.h"
#include "common.h"
#include "town/map/variant_data.h"
#include "town/shop.h"
#include "town/shop/target_position_data.h"

/* Sets shop_target_position to the spawn entry's place at Z -32, keeps the index and returns it. */
s32 set_hut_slot_target(s32 entryIndex) {
    TownRectangle *root = town_script_state_slots[0];
    TownSpawnEntry *entries;
    FixedVector3 *output;
    u32 rootX;
    u16 rootY;
    u32 entryX;

    shop_target_entry_index = entryIndex;
    entries = root->entry_list[1];
    rootX = root->origin_x;
    rootY = root->origin_y;
    shop_target_position.x.v = 0;
    entryX = entries[entryIndex].x_offset;
    output = &shop_target_position;
    output->y.v = 0;
    entryX += rootX;
    output->x.w.i = entryX;
    output->y.w.i = entries[entryIndex].y_offset + rootY;
    output->z.v = WORLD_UNITS(-32);
    return entryIndex;
}
