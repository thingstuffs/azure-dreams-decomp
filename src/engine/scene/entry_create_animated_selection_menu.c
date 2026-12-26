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
#include "shared/object_flags.h"

/*
 * Creates an owner and its companion object, flagging failed setup for cleanup.
 * The flags word is set through D_800814A0_abs on purpose; the plain form does not match.
 */
void *create_gauge_with_selection_menu(s32 selection)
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
            state->gauge.next = link_selection_menu_entries(state->widgets);
            init_gauge_object(state, selection);
            object->update_callback = invoke_leading_object_callback;
            resource = create_animated_selection_menu(2);
            state->attachment = resource;
            if (resource != 0) {
                enqueue_script_message_command();
                register_node(object, draw_tinted_node_sprites_scratch);
                return owner;
            }
        }
        release_null_terminated_entries(state->buffers);
        object->flags |= NODE_REMOVE;
        D_800814A0_abs |= OBJECT_REMOVE_PENDING;
    }
    return owner;
}
