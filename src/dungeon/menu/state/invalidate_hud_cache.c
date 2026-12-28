#include "dungeon/menu/callback_position_updates_g00373.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/menu/state.h"

#include "shared/dungeon_floor.h"

/* Initializes state with complemented global values and updates it until completion. */
#include "dungeon/menu/object_table_initialization_g00375.h"

void invalidate_hud_cache(ObjectNodeHeader *node) {
    s16 global_value = current_dungeon_floor;
    ActorRecord *source_data = primary_actor_record;
    DungeonMenuSetupBody *state;

    state = NODE_BODY(node);
    state->cached_floor = ~global_value;
    state->cached_money = ~((PlayerRecord *)source_data)->dungeon_money;
    state->cached_hp = ~source_data->creature.hp;
    state->cached_max_hp = ~source_data->creature.max_hp;
    state->cached_level = ~source_data->creature.level;
    set_menu_display_flags_from_cycle_index(state);
    do {
        slide_hud_to_display_position(state);
    } while (state->moving != 0);
}
