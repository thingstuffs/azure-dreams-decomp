#include "common.h"
#include "shared/game_work.h"
#include "town/map.h"
#include "town/data.h"

/* Moves the view offset toward its target over the transition ticks, then saves it and hands over to
 * update_current_and_saved_coordinates. */
void interpolate_view_components(MapSecondaryCallbackState *transition) {
    GameWork *state_base;
    u16 target_component;

    state_base = &g_game_work;
    state_base->view.view_offset.parts.vx +=
        (transition->target_xy.parts.x - state_base->view.view_offset.parts.vx) /
        transition->transition_ticks;
    state_base->view.view_offset.parts.vy +=
        (transition->target_xy.parts.y - state_base->view.view_offset.parts.vy) /
        transition->transition_ticks;
    state_base->view.view_offset.parts.vz +=
        (transition->target_z - state_base->view.view_offset.parts.vz) /
        transition->transition_ticks;

    transition->transition_ticks--;
    if (transition->transition_ticks <= 0) {
        target_component = transition->target_xy.parts.x;
        transition->saved_xy.parts.x = target_component;
        state_base->view.view_offset.parts.vx = target_component;

        target_component = transition->target_xy.parts.y;
        transition->saved_xy.parts.y = target_component;
        state_base->view.view_offset.parts.vy = target_component;

        target_component = transition->target_z;
        transition->saved_z = target_component;
        state_base->view.view_offset.parts.vz = target_component;

        transition->update_coordinates = update_current_and_saved_coordinates;
    }
}
