#include "common.h"
#include "town/scene/flags.h"
#include "town/scene/animation.h"
#include "shared/object_node.h"
#include "town/data.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* After linked flag 2 is set, subtracts 0x080808 per update and retires the node at <= 0x080808. */
void old_mole_fade_tile_on_completion(MenuLineBody *panel)
{
    s16 state;
    FallingSceneController *owner;

    state = panel->state;
    owner = panel->owner;
    switch (state) {
    case 0:
        if (owner->flags & MOLE_GAME_OVER) {
            panel->state = state + 1;
        }
        break;
    case 1:
        panel->panel.color -= 0x80808;
        if (panel->panel.color <= 0x80808) {
            u16 *flags = &NODE_HEADER(panel)->flags;
            *flags |= NODE_REMOVE;
            scene_object_flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }
}
