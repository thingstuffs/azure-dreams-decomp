#include "common.h"
#include "town/scene/collection.h"
#include "shared/object_node.h"
#include "town/scene/flags.h"
#include "town/data.h"
#include "town/minigame/position.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "town/minigame/snowball.h"

/* Shows the panel after a delay; once the sequence has finished, fades it out and marks it for removal. */
void old_snowball_fade_tile_on_completion(MenuLineBody *panel) {
    s16 state;
    s16 timer;
    TownCollectionSequence *sequence;
    s16 next_state;
    u16 panel_flags;

    state = panel->state;
    sequence = panel->owner;
    switch (state) {
    case 0:
        timer = --panel->timer;
        if (timer <= 0) {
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
            panel->state = state + 1;
            return;
        }
        break;
    case 2:
        panel->panel.color += 0xFFF7F7F8;
        if (panel->panel.color <= 0x80808) {
            u16 *node_flags = &NODE_HEADER(panel)->flags;
            *node_flags |= NODE_REMOVE;
            scene_object_flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }
}
