#include "common.h"
#include "shared/game_work.h"
#include "town/map.h"
#include "town/data.h"

/* Update current and saved coordinates from the reference, or start a nine-tick transition if they differ. */
void update_current_and_saved_coordinates(MapSecondaryCallbackState *object)
{
    GameWork *reference;
    s32 position_pair;
    u16 coord;

    reference = &g_game_work;
    /* BYTES: The x and y halves are read as one word; an assembled pair or per-member compares change the unit (bytes-20261221-tf1). */
    position_pair = *(s32 *)&object->current_x;
    if ((position_pair != reference->view.view_offset.words[0]) ||
        (object->current_z != reference->view.view_offset.parts.view_offset_z)) {
        /* BYTES: The saved pair is compared as one word; an assembled pair or per-member compares change the unit (bytes-20261221-tf2). */
        if ((position_pair != *(s32 *)&object->saved_x) ||
            (object->current_z != object->saved_z)) {
            object->transition_ticks = 9;
            object->update_coordinates = interpolate_view_components;
            return;
        }

        coord = reference->view.view_offset.parts.view_offset_x;
        object->current_x = coord;
        object->saved_x = coord;
        coord = reference->view.view_offset.parts.view_offset_y;
        object->current_y = coord;
        object->saved_y = coord;
        coord = reference->view.view_offset.parts.view_offset_z;
        object->current_z = coord;
        object->saved_z = coord;
    }
}
