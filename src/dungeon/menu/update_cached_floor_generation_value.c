#include "common.h"
#include "shared/dungeon_floor.h"
#include "dungeon/menu.h"
#include "dungeon/actor/entity_spawn_load.h"
#include "dungeon/menu/object_table_initialization_g00375.h"

/* Redraws the floor number on the HUD when it has changed. */
void refresh_hud_floor_number(DungeonMenuSetupBody *menu, MenuDisplayNode *unused_node) {
    if (floor_generation_state.floor_number != menu->cached_floor) {
        draw_hud_number_tall(floor_generation_state.floor_number, menu->cached_floor, 2, 0x18C, 0x1B8,
                             HUD_NUMBER_PAD_SEPARATE);
        menu->cached_floor = floor_generation_state.floor_number;
    }
}
