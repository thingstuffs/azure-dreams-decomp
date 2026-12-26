#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_links.h"
#include "town/minigame/position.h"
#include "town/scene/collection.h"
#include "shared/object_node.h"





/* Advances the countdown state, then sets object and global flags when the status bit is set. */
void show_delayed_scene_tile_until_complete(MenuLineBody *tile)
{
    s16 state;
    TownCollectionSequence *status_data;
    u16 flags;

    state = tile->state;
    status_data = tile->owner;
    switch (state) {
    case 0:
        tile->timer--;
        if (tile->timer > 0) {
            return;
        }
        flags = tile->panel.flags;
        flags &= ~MENU_LINE_HIDDEN;
        tile->panel.flags = flags; tile->state++;
        break;
    case 1:
        if (status_data->flags & TOWN_COLLECTION_FINISHED) {
            NODE_MARK_REMOVE(tile);
        }
        break;
    }
}
