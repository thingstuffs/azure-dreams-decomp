#include "dungeon/menu/callback_position_updates_g00373.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/menu/state.h"

#include "shared/dungeon_floor.h"

/* Force the floor, money, HP, max HP and level to redraw on the next check, then move the HUD until it settles. */
#include "dungeon/menu/object_table_initialization_g00375.h"

void invalidate_hud_cache(ObjectNodeHeader *node) {
    s16 floor_number = current_dungeon_floor;
    ActorRecord *primary_actor = primary_actor_record;
    DungeonMenuSetupBody *menu;

    menu = NODE_BODY(node);
    menu->cached_floor = ~floor_number;
    menu->cached_money = ~((PlayerRecord *)primary_actor)->dungeon_money;
    menu->cached_hp = ~primary_actor->creature.hp;
    menu->cached_max_hp = ~primary_actor->creature.max_hp;
    menu->cached_level = ~primary_actor->creature.level;
    set_menu_display_flags_from_cycle_index(menu);
    do {
        slide_hud_to_display_position(menu);
    } while (menu->moving != 0);
}
