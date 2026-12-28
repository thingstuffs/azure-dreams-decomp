#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_links.h"
#include "shared/position_views.h"
#include "town/minigame/state.h"
#include "shared/object_node.h"

/* Race map marker: places a square from its runner's X and Y, grows it with the runner's height, and marks it for
 * removal in state 2. */
void update_race_track_marker(MenuLineBody *tile) {
    s32 state;
    s32 size;
    u16 state_bits;

    state = tile->state;
    state_bits = tile->state;

    switch (state) {
    case 0:
        tile->state = state_bits + 1;
        break;
    case 1:
    {
        ObjectPosition **coords_ref;
        s32 coord;
        s32 offset;

        coords_ref = tile->owner;
        tile->panel.x = ((*coords_ref)->x.w.i / 32) + 0x94;
        tile->panel.y = ((*coords_ref)->y.w.i / 32) + 0x75;
        coord = (*coords_ref)->z.w.i;
        coord = 0 - coord;
        offset = coord >> 6;
        if (coord < 0) {
            offset = (coord + 0x3F) >> 6;
        }
        if (offset < 0) {
            offset = 0;
        }
        size = offset + 3;
        tile->panel.width = tile->panel.height = size;
        tile->panel.x -= offset;
        tile->panel.y -= offset;
        break;
    }
    case 2:
        NODE_MARK_REMOVE(tile);
        break;
    }
}

