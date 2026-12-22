#include "common.h"
#include "shared/transition_slots.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"

#include "engine/resource.h"
#include "engine/scene.h"
#include "slus.h"
#include "slus/data.h"
#include "engine/node.h"
/* Advances the controller state and updates node and global status flags. */
void update_deferred_resource_transition_task(ScheduleDeferredResourceTransitionBody *controller)
{
    s16 state = controller->state;
    ObjectNodeHeader *node;
    s32 global_flags;
    if (state == 2) {
        if ((*((u8 *) controller->resource)) != 0) {
            s16 slot_arg = controller->slot_argument;
            if (slot_arg != 0) {
                controller->slot_index = reserve_transition_slot(5, slot_arg);
            }
            unflag_all_active_nodes();
            /* BYTES: node_update_mode is stored through its literal address; storing to the name does not match. */
            *(s8 *)0x80080A86 = 0;
            controller->state = 0;
        }
        return;
    }
    if (runtime_transition_slots[controller->slot_index].type != 0) {
        return;
    }
    if (state != 0) {
        node = controller->load_or_dispatch(controller->resource);
        if (node == 0) {
            runtime_transition_slots[controller->slot_index].type = 6;
            runtime_transition_slots[controller->slot_index].elapsed_frames = 1;
            runtime_transition_slots[controller->slot_index].param = 1;
            runtime_transition_slots[controller->slot_index].blend_mode = 0;
            return;
        }
        flag_all_active_nodes();
        /* BYTES: node_update_mode is stored through its literal address; storing to the name does not match. */
        *(s8 *)0x80080A86 = (state = 1);
        node->flags &= 0xF3FF;
    }
    NODE_HEADER(controller)->flags |= NODE_REMOVE;
    global_flags = object_flag_block_load_alias[0];
    global_flags |= 0x8000;

    /* BYTES: The named flags word changes the store sequence. */
    *(s32 *)0x800814A0 = global_flags;
}
