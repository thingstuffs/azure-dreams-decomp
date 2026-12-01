#include "common.h"
#include "town/map.h"
#include "town/map/state.h"
#include "town/map/state_ids_data.h"





extern void* town_map_state_values[];

/* Advance the inner value by 0x200, clamping and loading indexed state when positive. */
void raise_town_map_value_to_input(Func8008E3F0Arg* state) {
    state->inner->unk8 += 0x200;
    if (state->inner->unk8 > 0) {
        state->inner->unk8 = 0;
        state->update = handle_town_map_input;
        state->timer = (s8)town_map_state_ids[state->index];
        state->next_update = town_map_state_values[state->index];
    }
}
