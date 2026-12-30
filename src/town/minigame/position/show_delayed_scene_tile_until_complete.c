#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_links.h"
#include "town/minigame/position.h"
#include "town/scene/collection.h"
#include "shared/object_node.h"

/* Show the tile when the timer expires and remove it when the snowball sequence finishes. */
void show_delayed_scene_tile_until_complete(MenuLineBody *tile) {
    s16 state;
    TownCollectionSequence *sequence;
    u16 flags;

    state = tile->state;
    sequence = tile->owner;
    switch (state) {
    case 0:
        tile->timer--;
        if (tile->timer > 0) {
            return;
        }
        flags = tile->panel.flags;
        flags &= ~MENU_LINE_HIDDEN;
        tile->panel.flags = flags;
        tile->state++;
        break;
    case 1:
        if (sequence->flags & TOWN_COLLECTION_FINISHED) {
            NODE_MARK_REMOVE(tile);
        }
        break;
    }
}
