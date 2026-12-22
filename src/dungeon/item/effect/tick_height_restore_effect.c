#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/item/effect.h"


/* Decrements an entity's countdown and finalizes it when the countdown expires. */
void tick_height_restore_effect(HeightRestoreTask *task) {
    ActorRecord *destination;

    task->remaining_ticks--;
    if ((s16)task->remaining_ticks <= 0) {
        destination = task->target;
        destination->ground_height = task->height;
        NODE_MARK_REMOVE(task);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
    }
}
