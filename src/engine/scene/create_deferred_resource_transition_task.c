#include "shared/object_node.h"
#include "common.h"

#include "engine/resource.h"
#include "engine/scene.h"
#include "slus/node_update_data.h"



/* Creates a task with a mode-dependent lookup result and the supplied payload values. */
DeferredResourceTransitionTask *create_deferred_resource_transition_task(s16 mode, s16 lookup_id, void *(*handler)(void *), void *context)
{
    TaskPayload *payload;
    DeferredResourceTransitionTask *task;

    task = (DeferredResourceTransitionTask *)allocate_flagged_object_node(0);
    if (task != 0) {
        task->callback = update_deferred_resource_transition_task;
        payload = &task->payload;
        if (mode == 1) {
            payload->slot_index = reserve_transition_slot(6, lookup_id);
        } else if (mode == 0) {
            payload->slot_index = reserve_transition_slot(5, lookup_id);
            unflag_all_active_nodes();
            node_update_mode = 0;
        }
        payload->resource = context;
        payload->state = mode;
        payload->slot_argument = lookup_id;
        payload->field_0 = handler;
    }
    return task;
}
