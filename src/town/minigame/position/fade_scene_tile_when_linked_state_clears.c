#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "town/minigame/position.h"
#include "town/minigame/gym.h"

/* Wait for the linked object to clear, then reduce the level and set completion flags. */
void fade_scene_tile_when_linked_state_clears(SceneTileObject *entry) {
    GymState *controller;
    s32 state;
    u16 prev_state;
    s32 level;

    controller = entry->linked;
    state = entry->state;
    prev_state = entry->state;

    switch (state) {
    case 0:
        if (controller->state == 0) {
            entry->state = prev_state + 1;
        }
        break;

    case 1:
        level = entry->panel.color + 0xFFF7F7F8U;
        entry->panel.color = level;
        if (level <= 0x80808) {
            NODE_HEADER(entry)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;

    default:
        break;
    }

             /* Retains the register allocation required for a byte-exact match. */
}
