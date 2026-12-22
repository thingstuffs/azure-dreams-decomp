#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_links.h"
#include "shared/position_views.h"
#include "town/minigame/state.h"
#include "shared/object_node.h"

   /* the 0x2 bytes before obj in update_object_state_and_size, addressed as obj[-1] */


   /* (void *)work in update_object_state_and_size */


/* Advances object state, updates coordinates and size, or sets status flags. */
void update_object_state_and_size(SceneTileObject *object) {
    SceneTileObject *obj;
    s32 state;
    s32 size;
    u16 state_bits;

    obj = object;

    state = obj->state;
    state_bits = obj->state;

    switch (state) {
    case 0:
        obj->state = state_bits + 1;
        break;
    case 1:
    {
        ObjectPosition **coords_ref;
        s32 coord;
        s32 offset;

        coords_ref = obj->linked;
        obj->panel.x = (u16) (((*coords_ref)->x.w.i / 32) + 0x94);
        obj->panel.y = (u16) (((*coords_ref)->y.w.i / 32) + 0x75);
        coord = (*coords_ref)->z.w.i;
        coord = 0 - coord;
        offset = coord >> 6;
        if (coord < 0) {
            offset = (s32) (coord + 0x3F) >> 6;
        }
        if (offset < 0) {
            offset = 0;
        }
        size = offset + 3;
        obj->panel.height = size;
        obj->panel.width = size;
        obj->panel.x =
            (u16) (obj->panel.x - offset);
        obj->panel.y =
            (u16) (obj->panel.y - offset);
        break;
    }
    case 2:
        NODE_MARK_REMOVE(obj);
        break;
    }
}

