#include "common.h"
#include "shared/dungeon_floor.h"
#include "dungeon/menu.h"
#include "dungeon/actor/entity_spawn_load.h"
#include "dungeon/menu/object_table_initialization_g00375.h"

/* Redraws the floor-generation value when it differs from the cached value, then updates the cache. */
void update_cached_floor_generation_value(DungeonMenuSetupBody *menu, MenuDisplayNode *unused_node) {
    if (floor_generation_state.floor_number != menu->cached_floor) {
        draw_hud_number_tall(floor_generation_state.floor_number, menu->cached_floor, 2, 0x18C, 0x1B8, 0);
        menu->cached_floor = floor_generation_state.floor_number;
    }
}
