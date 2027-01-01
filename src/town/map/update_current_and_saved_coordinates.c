#include "common.h"
#include "shared/game_work.h"
#include "town/map.h"
#include "town/data.h"

/* When the current coordinates differ from the view, start a nine-tick transition if they were changed since they
 * were saved, else take over the view's. */
void update_current_and_saved_coordinates(MapSecondaryCallbackState *view_state) {
    GameWork *reference;
    s32 position_pair;
    u16 coord;

    reference = &g_game_work;
    /* BYTES: The x and y halves are read as one word; an assembled pair or per-member compares change the unit. */
    position_pair = view_state->target_xy.word;
    if ((position_pair != reference->view.view_offset.words[0]) ||
        (view_state->target_z != reference->view.view_offset.parts.vz)) {
        /* BYTES: The saved pair is compared as one word; an assembled pair or per-member compares change the unit. */
        if ((position_pair != view_state->saved_xy.word) ||
            (view_state->target_z != view_state->saved_z)) {
            view_state->transition_ticks = 9;
            view_state->update_coordinates = interpolate_view_components;
            return;
        }

        coord = reference->view.view_offset.parts.vx;
        view_state->target_xy.parts.x = coord;
        view_state->saved_xy.parts.x = coord;
        coord = reference->view.view_offset.parts.vy;
        view_state->target_xy.parts.y = coord;
        view_state->saved_xy.parts.y = coord;
        coord = reference->view.view_offset.parts.vz;
        view_state->target_z = coord;
        view_state->saved_z = coord;
    }
}
