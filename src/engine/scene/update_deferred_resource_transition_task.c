#include "common.h"
#include "shared/transition_slots.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"

#include "engine/resource.h"
#include "engine/scene.h"
#include "slus.h"
#include "slus/data.h"
#include "slus/node_update_data.h"
#include "engine/node.h"
/* Resume paused nodes when the resource is ready. For a pending dispatch, wait for the fade to end and retry after
 * a one-frame fade on failure. Remove the task when finished. */
void update_deferred_resource_transition_task(ScheduleDeferredResourceTransitionBody *controller) {
    s16 state = controller->state;
    ObjectNodeHeader *node;

    if (state == DEFERRED_WAIT_FOR_SIGNAL) {
        u8 *loaded = controller->resource;

        if (*loaded != 0) {
            s16 slot_arg = controller->fade_frames;
            if (slot_arg != 0) {
                controller->slot_index = reserve_transition_slot(SCREEN_FADE_IN, slot_arg);
            }
            unflag_all_active_nodes();
            node_update_mode = NODE_UPDATE_NORMAL;
            controller->state = DEFERRED_FADE_IN;
        }
        return;
    }
    if (runtime_transition_slots[controller->slot_index].type != SCREEN_FADE_FREE) {
        return;
    }
    if (state != DEFERRED_FADE_IN) {
        node = controller->load_or_dispatch(controller->resource);
        if (node == NULL) {
            runtime_transition_slots[controller->slot_index].type = SCREEN_FADE_OUT;
            runtime_transition_slots[controller->slot_index].elapsed_frames = 1;
            runtime_transition_slots[controller->slot_index].duration = 1;
            runtime_transition_slots[controller->slot_index].blend_mode = SCREEN_FADE_SUBTRACT;
            return;
        }
        flag_all_active_nodes();
        node_update_mode = NODE_UPDATE_TRANSITION;
        node->flags &= 0xF3FF;
    }
    NODE_SET_REMOVE(controller);
    object_removal_flags |= OBJECT_REMOVE_PENDING;
}
