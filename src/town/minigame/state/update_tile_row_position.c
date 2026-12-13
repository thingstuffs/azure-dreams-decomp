#include "common.h"
#include "shared/object_flags.h"
#include "m2c_compat.h"
#include "shared/object_links.h"
#include "shared/object_node.h"
#include "town/minigame/state.h"
#include "town/minigame/keima.h"

/* Follow the selected row and retire the highlight when the menu closes. */
void update_tile_row_position(SceneTileObject *object) {
    KeimaSelectionMenu *menu;

    menu = object->linked;
    object->panel.y = (s16) ((menu->selection * 0xC) + 0x1E);
    if (menu->flags & 0x8000) {
        NODE_HEADER(object)->flags = (u16) (NODE_HEADER(object)->flags | 0x8000);
        object_flag_block.flags = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
    }
}
