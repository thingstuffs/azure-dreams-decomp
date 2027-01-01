#include "common.h"
#include "shared/game_work.h"
#include "town/map/state.h"
#include "town/map.h"
#include "town/map/object_callbacks_api.h"
#include "town/data.h"

/* Initialize paired state values and install the two callbacks. */
void init_secondary_view_state(MapSecondaryCallbackState *view_state) {
    u16 initial_x;
    u16 initial_y;

    initial_x = g_game_work.view.view_offset.parts.vx;
    view_state->target_xy.parts.x = initial_x;
    view_state->saved_xy.parts.x = initial_x;

    initial_y = g_game_work.view.view_offset.parts.vy;
    view_state->target_xy.parts.y = initial_y;
    view_state->saved_xy.parts.y = initial_y;

    g_game_work.view.view_offset.parts.vz = 1024;
    view_state->target_z = 1024;
    view_state->saved_z = 1024;
    view_state->update_view_target = choose_view_offset_for_player_state;
    view_state->update_coordinates = update_current_and_saved_coordinates;
}
