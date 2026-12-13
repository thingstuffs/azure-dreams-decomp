#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "m2c_compat.h"
#include "shared/object_links.h"
#include "town/minigame/state.h"
#include "town/minigame/keima.h"

/* Propagate bit 15 from the linked record to the record and global flags. */
void retire_tile_when_linked_removed(SceneTileObject *record) {
    KeimaSelectionMenu *menu = record->linked;

    if (menu->flags & 0x8000) {
        NODE_HEADER(record)->flags = (u16) (NODE_HEADER(record)->flags
            | 0x8000);
        object_flag_block.flags = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
    }
}
