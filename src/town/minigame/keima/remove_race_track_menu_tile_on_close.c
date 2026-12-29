#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/object_links.h"
#include "town/minigame/state.h"
#include "town/minigame/keima.h"

/* Removes the race betting menu's tile once the menu closes. */
void remove_race_track_menu_tile_on_close(MenuLineBody *tile) {
    KeimaSelectionMenu *menu = tile->owner;

    if (menu->flags & KEIMA_MENU_DISMISS) {
        NODE_MARK_REMOVE(tile);
    }
}
