#include "common.h"
#include "shared/game_work.h"
#include "town/map.h"
#include "town/data.h"

/* Interpolate three state components toward their targets and advance the transition when complete. */
void interpolate_view_components(MapSecondaryCallbackState *transition)
{
    GameWork *state_base;
    s32 ticks_left;
    u16 target_component;

    state_base = &g_game_work;
    state_base->view.view_offset.parts.view_offset_x =
        ((u16)state_base->view.view_offset.parts.view_offset_x) +
        ((transition->current_x - state_base->view.view_offset.parts.view_offset_x) /
         transition->transition_ticks);
    state_base->view.view_offset.parts.view_offset_y =
        ((u16)state_base->view.view_offset.parts.view_offset_y) +
        ((transition->current_y - state_base->view.view_offset.parts.view_offset_y) /
         transition->transition_ticks);
    state_base->view.view_offset.parts.view_offset_z =
        ((u16)state_base->view.view_offset.parts.view_offset_z) +
        ((transition->current_z - state_base->view.view_offset.parts.view_offset_z) /
         transition->transition_ticks);

    ticks_left = transition->transition_ticks - 1;
    transition->transition_ticks = ticks_left;
    if (ticks_left <= 0) {
        target_component = transition->current_x;
        transition->saved_x = target_component;
        state_base->view.view_offset.parts.view_offset_x = target_component;

        target_component = transition->current_y;
        transition->saved_y = target_component;
        state_base->view.view_offset.parts.view_offset_y = target_component;

        target_component = transition->current_z;
        transition->saved_z = target_component;
        state_base->view.view_offset.parts.view_offset_z = target_component;

        transition->update_coordinates = update_current_and_saved_coordinates;
    }
}
