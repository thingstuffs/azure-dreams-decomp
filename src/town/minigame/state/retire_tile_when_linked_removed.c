#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/object_links.h"
#include "town/minigame/state.h"
#include "town/minigame/keima.h"

/* Propagate bit 15 from the linked record to the record and global flags. */
void remove_race_track_menu_tile_on_close(MenuLineBody *tile) {
    KeimaSelectionMenu *menu = tile->owner;

    if (menu->flags & 0x8000) {
        NODE_MARK_REMOVE(tile);
    }
}
