#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "town/minigame/position.h"
#include "town/minigame/gym.h"

/* Wait for the linked object to clear, then reduce the level and set completion flags. */
void fade_scene_tile_when_linked_state_clears(SceneTileObject *tile) {
    GymState *controller;
    s32 state;
    u16 prev_state;

    controller = tile->linked;
    state = tile->state;
    prev_state = tile->state;

    switch (state) {
    case 0:
        if (controller->state == 0) {
            tile->state = prev_state + 1;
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

             /* The state is read twice, into state and prev_state, because the simpler form does not match. */
}
