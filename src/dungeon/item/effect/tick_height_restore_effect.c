#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/item/effect.h"


/* After a delay, gives the target its new ground height, removes itself and ends the pending action. */
void tick_height_restore_effect(HeightRestoreTask *task) {
    ActorRecord *destination;

    task->remaining_ticks--;
    if (task->remaining_ticks <= 0) {
        destination = task->target;
        destination->creature.ground_height = task->height;
        NODE_MARK_REMOVE(task);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
    }
}
