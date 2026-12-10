/* Recovered retail twin. */
#include "common.h"
#include "town/map.h"
#include "town/map/state.h"
#include "town/map/body.h"
#include "town/map/state_ids_data.h"





extern void* town_map_state_values[];

/*
 * Subtracts 0x200 from the inner field at offset 8; once negative, clamps it to zero and restores
 * the callback and indexed state values.
 */
void lower_town_map_value_and_resume_input(TownMapBody *state) {
    state->context->rotation_x -= 0x200;
    if (state->context->rotation_x < 0) {
        state->context->rotation_x = 0;
        state->update = handle_town_map_input;
        state->timer = (s8)town_map_state_ids[state->type_id];
        state->next_update = town_map_state_values[state->type_id];
    }
}
