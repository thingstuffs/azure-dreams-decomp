/* Recovered retail twin. */
#include "common.h"
#include "town/map.h"
#include "town/map/state.h"
#include "town/map/state_ids_data.h"





extern void* town_map_state_values[];

/*
 * Subtracts 0x200 from the inner field at offset 8; once negative, clamps it to zero and restores
 * the callback and indexed state values.
 */
void lower_town_map_value_and_resume_input(Func8008E3F0Arg* state) {
    state->inner->unk8 -= 0x200;
    if (state->inner->unk8 < 0) {
        state->inner->unk8 = 0;
        state->update = handle_town_map_input;
        state->timer = (s8)town_map_state_ids[state->index];
        state->next_update = town_map_state_values[state->index];
    }
}
