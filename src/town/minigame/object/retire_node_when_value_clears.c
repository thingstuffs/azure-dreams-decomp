#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "town/minigame/object.h"

#include "town/minigame/gym.h"

/* Set record and global flags when the linked value is zero. */
void retire_node_when_value_clears(GymSpriteObject *record) {
    if (record->controller->state == 0) {
        NODE_HEADER(record)->flags |= NODE_REMOVE;
        object_flag_block.flags = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
    }
}
