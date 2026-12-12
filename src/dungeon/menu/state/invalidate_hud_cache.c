#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/menu/state.h"

#include "shared/dungeon_floor.h"

/* Initializes state with complemented global values and updates it until completion. */
#include "dungeon/menu/object_table_initialization_g00375.h"

void slide_menu_cursor_to_index(DungeonMenuSetupBody *state);
void update_state_activity_flags(DungeonMenuSetupBody *record);

void invalidate_hud_cache(ObjectNodeHeader *node) {
    s16 global_value = current_dungeon_floor;
    ActorRecord *source_data = primary_actor_record;
    DungeonMenuSetupBody *state;

    state = NODE_BODY(node);
    state->cached_floor = ~global_value;
    state->cached_money = ~((PlayerRecord *)source_data)->dungeon_money;
    state->cached_hp = ~source_data->hp;
    state->cached_max_hp = ~source_data->max_hp;
    state->cached_level = ~source_data->level;
    update_state_activity_flags(state);
    do {
        slide_menu_cursor_to_index(state);
    } while (state->unk_58 != 0);
}
