#include "common.h"
#include "shared/object_flags.h"
#include "town/minigame/state.h"
#include "shared/object_node.h"
#include "town/minigame/object.h"


/* Set object and global flags when the state is zero and linked bit 1 is set. */
void retire_scene_label_after_completion_flag(TownTextSpriteInit *label) {
    MoleGameController *owner = (MoleGameController *)label->owner;

    if (label->state == 0 &&
        (owner->flags & 2) != 0) {
        NODE_HEADER(label)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
