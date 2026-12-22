#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"
#include "shared/object_links.h"
#include "town/minigame/state.h"

/* Set record and global flags when the linked object has state 8. */
void retire_line_effect_on_linked_phase(TownCollectionLine *record) {
    if (record->sequence->state == 8) {
        NODE_HEADER(record)->flags = (u16) (NODE_HEADER(record)->flags
            | NODE_REMOVE);
        object_flag_block.flags = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
    }
}
