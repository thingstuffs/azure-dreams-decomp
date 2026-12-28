#include "common.h"
#include "shared/game_work.h"
#include "town/map.h"
#include "town/data.h"

/* When the current coordinates differ from the view, start a nine-tick transition if they were changed since they
 * were saved, else take over the view's. */
void update_current_and_saved_coordinates(MapSecondaryCallbackState *state)
{
    GameWork *reference;
    s32 position_pair;
    u16 coord;

    reference = &g_game_work;
    /* BYTES: The x and y halves are read as one word; an assembled pair or per-member compares change the unit. */
    position_pair = *(s32 *)&state->target_x;
    if ((position_pair != reference->view.view_offset.words[0]) ||
        (state->target_z != reference->view.view_offset.parts.vz)) {
        /* BYTES: The saved pair is compared as one word; an assembled pair or per-member compares change the unit. */
        if ((position_pair != *(s32 *)&state->saved_x) ||
            (state->target_z != state->saved_z)) {
            state->transition_ticks = 9;
            state->update_coordinates = interpolate_view_components;
            return;
        }

        coord = reference->view.view_offset.parts.vx;
        state->target_x = coord;
        state->saved_x = coord;
        coord = reference->view.view_offset.parts.vy;
        state->target_y = coord;
        state->saved_y = coord;
        coord = reference->view.view_offset.parts.vz;
        state->target_z = coord;
        state->saved_z = coord;
    }
}
