#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_links.h"
#include "shared/object_node.h"
#include "town/minigame/state.h"
#include "town/minigame/keima.h"

/* Follow the selected row and retire the highlight when the menu closes. */
void update_tile_row_position(SceneTileObject *tile) {
    KeimaSelectionMenu *menu;

    menu = tile->linked;
    tile->panel.y = (menu->selection * 0xC) + 0x1E;
    if (menu->flags & 0x8000) {
        NODE_MARK_REMOVE(tile);
    }
}
