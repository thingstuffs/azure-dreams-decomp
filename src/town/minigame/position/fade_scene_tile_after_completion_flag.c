#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_links.h"
#include "town/minigame/position.h"
#include "town/minigame/object.h"

/* After the mole game is over, darkens the tile's color each update and marks the tile for removal once it is nearly
 * black. */
void fade_scene_tile_after_completion_flag(MenuLineBody *tile, struct ObjectPosition *unused_position,
                                           struct SpriteFrameState *unused_sprite) {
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
