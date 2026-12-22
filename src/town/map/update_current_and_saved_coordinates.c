#include "common.h"
#include "shared/game_work.h"
#include "town/map.h"
#include "town/data.h"

/* Update current and saved coordinates from the reference, or start a nine-tick transition if they differ. */
void update_current_and_saved_coordinates(MapSecondaryCallbackState *state)
{
    GameWork *reference;
    s32 position_pair;
    u16 coord;

    reference = &g_game_work;
    /* BYTES: The x and y halves are read as one word; an assembled pair or per-member compares change the unit. */
    position_pair = *(s32 *)&state->current_x;
    if ((position_pair != reference->view.view_offset.words[0]) ||
        (state->current_z != reference->view.view_offset.parts.view_offset_z)) {
        /* BYTES: The saved pair is compared as one word; an assembled pair or per-member compares change the unit. */
        if ((position_pair != *(s32 *)&state->saved_x) ||
            (state->current_z != state->saved_z)) {
            state->transition_ticks = 9;
            state->update_coordinates = interpolate_view_components;
            return;
        }

        coord = reference->view.view_offset.parts.view_offset_x;
        state->current_x = coord;
        state->saved_x = coord;
        coord = reference->view.view_offset.parts.view_offset_y;
        state->current_y = coord;
        state->saved_y = coord;
        coord = reference->view.view_offset.parts.view_offset_z;
        state->current_z = coord;
        state->saved_z = coord;
    }
}
