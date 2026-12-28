#include "common.h"
#include "shared/game_work.h"
#include "town/map/state.h"
#include "town/map.h"
#include "town/map/object_callbacks_api.h"
#include "town/data.h"




/* Initialize paired state values and install the two callbacks. */
void initialize_secondary_view_state(MapSecondaryCallbackState *state) {
    u16 initial_ac;
    u16 initial_ae;

    initial_ac = g_game_work.view.view_offset.parts.vx;
    state->target_x = initial_ac;
    state->saved_x = initial_ac;

    initial_ae = g_game_work.view.view_offset.parts.vy;
    state->target_y = initial_ae;
    state->saved_y = initial_ae;

    g_game_work.view.view_offset.parts.vz = 0x400;
    state->target_z = 0x400;
    state->saved_z = 0x400;
    state->update_view_target = choose_view_offset_for_player_state;
    state->update_coordinates = update_current_and_saved_coordinates;
}
