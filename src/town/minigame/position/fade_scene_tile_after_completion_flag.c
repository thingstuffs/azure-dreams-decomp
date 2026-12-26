#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_links.h"
#include "town/minigame/position.h"
#include "town/minigame/object.h"


/* Waits for a trigger flag, then decreases the level and sets completion flags. */
void fade_scene_tile_after_completion_flag(MenuLineBody *tile, s32 unused_lower_color, s32 unused_saved_upper_color, s32 unused_upper_color) {
    MoleGameController *trigger;
    s16 phase;

    trigger = tile->owner;
    phase = tile->state;

    switch (phase) {
    case 0:
        if (trigger->flags & MOLE_GAME_OVER) {
            tile->state++;
        }
        break;

    case 1:
        tile->panel.color += 0xFFF7F7F8U;
        if (tile->panel.color <= 0x80808) {
            NODE_MARK_REMOVE(tile);
        }
        break;
    }

}
