#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "town/minigame/position.h"
#include "town/minigame/gym.h"

/* Once the gym controller's state is 0, darken the tile's color each update and mark the tile for removal once it is
 * nearly black. */
void fade_scene_tile_when_linked_state_clears(MenuLineBody *tile) {
    GymState *controller;
    s32 state;
    u16 state_value;

    controller = tile->owner;
    /* The state is read twice, into state and state_value, because the simpler form does not match. */
    state = tile->state;
    state_value = tile->state;

    switch (state) {
    case 0:
        if (controller->state == GYM_BEGIN) {
            tile->state = state_value + 1;
        }
        break;

    case 1:
        tile->panel.color += 0xFFF7F7F8U;
        if (tile->panel.color <= 0x80808) {
            NODE_MARK_REMOVE(tile);
        }
        break;

    default:
        break;
    }
}
