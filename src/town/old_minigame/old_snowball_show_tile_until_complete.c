#include "common.h"
#include "town/scene/collection.h"
#include "shared/object_node.h"
#include "town/scene/dialogue.h"
#include "town/data.h"
#include "town/minigame/position.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "town/minigame/snowball.h"

/* Clears panel flag 2 after a delay, then marks the panel for removal when the linked flag is set. */
void old_snowball_show_tile_until_complete(MenuLineBody *panel) {
    s16 state;
    s16 remaining;
    u16 next_state;
    u16 panel_flags;
    TownCollectionSequence *sequence;

    state = panel->state;
    sequence = panel->owner;
    switch (state) {
    case 0:
        remaining = --panel->timer;
        if (remaining <= 0) {
            next_state = panel->state;
            panel_flags = panel->panel.flags;
            next_state++;
            panel_flags &= ~MENU_LINE_HIDDEN;
            panel->panel.flags = panel_flags;
            panel->state = next_state;
            return;
        }
        return;
    case 1:
        if (sequence->flags & TOWN_COLLECTION_FINISHED) {
            u16 *node_flags = &NODE_HEADER(panel)->flags;
            *node_flags |= NODE_REMOVE;
            scene_object_flags |= OBJECT_REMOVE_PENDING;
        }
    /* fallthrough */
    default:
        return;
    }
}
