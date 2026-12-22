#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"
#include "town/minigame/effect.h"

/* Set record and global flags when the record value is zero. */
void retire_transient_line_effect(TownCollectionLine *record) {
    if (record->state == 0) {
        NODE_HEADER(record)->flags = (u16) (NODE_HEADER(record)->flags
            | NODE_REMOVE);
        object_flag_block.flags = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
    }
}
