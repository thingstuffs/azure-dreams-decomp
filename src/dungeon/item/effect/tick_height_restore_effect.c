#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/item/effect.h"


/* Decrements an entity's countdown and finalizes it when the countdown expires. */
void tick_height_restore_effect(HeightRestoreTask *task) {
    s16 remainingTicks;
    ActorRecord *destination;

    remainingTicks = task->remaining_ticks - 1;
    task->remaining_ticks = remainingTicks;
    if (remainingTicks <= 0) {
        destination = task->target;
        destination->ground_height = task->height;
        NODE_HEADER(task)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
    }
}
