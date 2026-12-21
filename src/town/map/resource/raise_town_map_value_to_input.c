#include "common.h"
#include "town/map.h"
#include "town/map/state.h"
#include "town/map/body.h"
#include "town/map/state_ids_data.h"
#include "dungeon/level/townmap.h"





extern void* town_map_state_values[];

/* Advance the inner value by 0x200, clamping and loading indexed state when positive. */
void raise_town_map_value_to_input(TownMapBody *actor) {
    WindowModel *sub = actor->context;

    sub->rotation_x += 0x200;
    if ((s16)actor->context->rotation_x > 0) {
        actor->context->rotation_x = 0;
        actor->update = handle_town_map_input;
        actor->timer = town_map_state_ids[actor->type_id];
        actor->next_update = town_map_state_values[actor->type_id];
    }
}
