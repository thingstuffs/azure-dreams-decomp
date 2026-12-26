#include "shared/object_node.h"
#include "common.h"
#include "shared/transition_slots.h"

#include "engine/resource.h"
#include "engine/scene.h"
#include "slus/node_update_data.h"

/* Creates a task with a mode-dependent lookup result and the supplied payload values. */
ObjectNodeHeader *create_deferred_resource_transition_task(s16 mode, s16 lookup_id, void *(*handler)(), void *resource)
{
    ScheduleDeferredResourceTransitionBody *payload;
    ObjectNodeHeader *task;

    task = allocate_flagged_object_node(0);
    if (task != 0) {
        task->update_callback = update_deferred_resource_transition_task;
        payload = NODE_BODY(task);
        if (mode == 1) {
            payload->slot_index = reserve_transition_slot(SCREEN_FADE_OUT, lookup_id);
        } else if (mode == 0) {
            payload->slot_index = reserve_transition_slot(SCREEN_FADE_IN, lookup_id);
            unflag_all_active_nodes();
            node_update_mode = 0;
        }
        payload->resource = resource;
        payload->state = mode;
        payload->slot_argument = lookup_id;
        payload->load_or_dispatch = handler;
    }
    return task;
}
