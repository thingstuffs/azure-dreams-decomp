#include "common.h"
#include "town/map.h"
#include "town/map/state_ids_data.h"
#include "dungeon/level/townmap.h"

extern void *town_map_state_values[];

/* Resume input and reset the countdown if the decrease takes the value below zero. */
void lower_town_map_value_to_input(TownMapBody *state) {
    state->context->rotation_y -= 0x200;
    if ((s16)state->context->rotation_y < 0) {
        state->context->rotation_y = 0;
        state->update = handle_town_map_input;
        state->timer = (s8)town_map_state_ids[state->type_id];
        state->next_update = town_map_state_values[state->type_id];
    }
}
