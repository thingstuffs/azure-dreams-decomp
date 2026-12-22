#include "common.h"
#include "town/minigame/object.h"
#include "town/scene/flags.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"

/*
 * Decrements the work timer and sets local and global removal bit 0x8000 when the result is zero
 * or negative.
 */
void decrement_timer_and_set_completion_flag(SpawnDisplayObject *work) {
    work->timer--;
    if (work->timer <= 0) {
        ObjectFlagBlock *status = &object_flag_block;
        NODE_HEADER(work)->flags |= NODE_REMOVE;
        status->flags |= OBJECT_REMOVE_PENDING;
    }
}
