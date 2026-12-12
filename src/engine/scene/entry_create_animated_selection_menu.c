#include "shared/object_node.h"
#include "common.h"
#include "engine/effect.h"
#include "engine/graphics.h"
#include "engine/item.h"
#include "engine/menu.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "engine/sprite.h"
#include "slus/data.h"
#include "slus.h"

/*
 * Creates an owner and its companion object, flagging failed setup for cleanup.
 *
 * Retail materializes a fresh %hi(D_800814A0) for the store after the |= load destroyed the
 * address register; cdk cc1 otherwise CSEs the address across load+store. The absolute-bound
 * section alias (LEAD-24 idiom, same cohort as w_80050DA8/w_80051F58, same global) forces
 * per-access lui.
 */
void *create_gauge_with_selection_menu(s32 context)
{
    ObjectNodeHeader *owner;
    ObjectNodeHeader *object;
    MenuSelectionBody *state;
    ObjectNodeHeader *resource;

    owner = allocate_flagged_object_node(0);
    if (owner == 0) {
        return 0;
    }
    object = allocate_flagged_object_node(0);
    if (object != 0) {
        state = NODE_BODY(object);
        state->owner = owner;
        if (allocate_selection_menu_entry_buffers(state, 0x11) != 0) {
            /* This node has no sprite part: its sprite slot carries the gauge record, which the update dispatch
             * passes to the body's handlers as their third (sprite) argument. */
            object->sprite = (struct SpriteFrameState *)&state->gauge;
            state->gauge.next = (s32)(unsigned long)link_selection_menu_entries(state->widgets);
            init_gauge_object(state, (void *) context);
            object->update_callback = invoke_leading_object_callback;
            resource = create_animated_selection_menu(2);
            state->attachment = resource;
            if (resource != 0) {
                enqueue_script_message_command();
                register_node(object, (void *) draw_tinted_node_sprites_scratch);
                return owner;
            }
        }
        release_null_terminated_entries(state->buffers);
        object->flags |= 0x8000;
        D_800814A0_abs |= 0x8000;
    }
    return owner;
}
