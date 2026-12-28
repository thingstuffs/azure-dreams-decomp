/* A selection menu that a gauge object carries: input, links and creation. */
#include "common.h"
#include "engine/graphics.h"
#include "slus.h"
#include "engine/menu.h"
#include "dungeon/menu_cache.h"
#include "engine/scene.h"
#include "engine/sprite.h"
#include "engine/item.h"
#include "engine/texture.h"
#include "engine/effect.h"
#include "slus/data.h"

/* Leading handler of a node body; it takes the node update callback's (body, position, sprite):
 * advance_selection_menu_opening passes position and sprite on to the next stage. */
struct VtableObj {
    void (*func)(struct VtableObj *object, void *position, void *sprite);
};

/* Calls handle_selection_menu_input with object. */
void handle_selection_menu_object_input(MenuSelectionBody *menu)
{
    handle_selection_menu_input(menu);
}

/* Node update callback: invoke the body's leading function pointer with the body, position and sprite. */
void invoke_leading_object_callback(struct VtableObj *object, struct ObjectPosition *position, struct SpriteFrameState *sprite)
{
    object->func(object, position, sprite);
}

/* Link entries using the fixed index table and limit 0x11. */
void *link_selection_menu_entries(struct MenuSelectionWidgets *entries)
{
    return build_reverse_indexed_chain(entries, selection_menu_link_indices, 0x11);
}

/*
 * Creates an owner and its companion object, flagging failed setup for cleanup.
 * The flags word is set through D_800814A0_abs on purpose; the plain form does not match.
 */
void *create_selection_menu_object(s32 selection)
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
            init_selection_menu_display(state, selection);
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

/* Makes value both the current and the previous selection of the menu. */
void set_current_and_previous_menu_selection(ObjectNodeHeader *object, s32 value) {
    MenuSelectionBody *menu = NODE_BODY(object);

    menu->selected_entry = value;
    menu->previous_selection = value;
}
