#include "shared/object_node.h"
#include "common.h"
#include "shared/transition_slots.h"

#include "engine/resource.h"
#include "engine/scene.h"
#include "slus/node_update_data.h"

/* Creates the task of a screen change. Mode 1 fades the screen out before handler runs; mode 0 fades it in and lets the
 * nodes run again. */
ObjectNodeHeader *create_deferred_resource_transition_task(s16 mode, s16 fade_frames, ObjectNodeHeader *(*handler)(),
                                                           void *resource) {
    ScheduleDeferredResourceTransitionBody *payload;
    ObjectNodeHeader *task;

    task = alloc_flagged_object_node(0);
    if (task != NULL) {
        task->update_callback = update_deferred_resource_transition_task;
        payload = NODE_BODY(task);
        if (mode == DEFERRED_FADE_OUT_AND_DISPATCH) {
            payload->slot_index = reserve_transition_slot(SCREEN_FADE_OUT, fade_frames);
        } else if (mode == DEFERRED_FADE_IN) {
            payload->slot_index = reserve_transition_slot(SCREEN_FADE_IN, fade_frames);
            unflag_all_active_nodes();
            node_update_mode = NODE_UPDATE_NORMAL;
        }
        payload->resource = resource;
        payload->state = mode;
        payload->fade_frames = fade_frames;
        payload->load_or_dispatch = handler;
    }
    return task;
}
