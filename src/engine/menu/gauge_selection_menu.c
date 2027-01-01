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
#include "dungeon/menu/state.h"

/* Step of the open menu: handles its input. */
void handle_selection_menu_object_input(MenuSelectionBody *menu, struct ObjectPosition *unused_position,
                                        MenuDisplayNode *unused_gauge) {
    handle_selection_menu_input(menu);
}

/* Node update callback: runs the menu's step with the body, its position and the gauge in the node's sprite slot. */
void invoke_leading_object_callback(MenuSelectionBody *menu, struct ObjectPosition *position, MenuDisplayNode *gauge) {
    menu->callback(menu, position, gauge);
}

/* Link entries using the fixed index table and limit 0x11. */
void *link_selection_menu_entries(struct MenuSelectionWidgets *entries) {
    return build_reverse_indexed_chain(entries, selection_menu_link_indices, SELECTION_ROW_COUNT);
}

/* Creates a gauge with its selection menu; the owner node is returned even if the menu fails. The flags word is set
 * through object_removal_flags on purpose; the plain form does not match.
 */
ObjectNodeHeader *create_selection_menu_object(s32 selection) {
    ObjectNodeHeader *owner;
    ObjectNodeHeader *object;
    MenuSelectionBody *menu;
    ObjectNodeHeader *resource;

    owner = alloc_flagged_object_node(0);
    if (owner == NULL) {
        return NULL;
    }
    object = alloc_flagged_object_node(0);
    if (object != NULL) {
        menu = NODE_BODY(object);
        menu->owner = owner;
        if (alloc_selection_menu_entry_buffers(menu, SELECTION_ROW_COUNT) != 0) {
            /* This node has no sprite part: its sprite slot carries the gauge record, which the update dispatch
             * passes to the body's handlers as their third (sprite) argument. */
            object->sprite = (struct SpriteFrameState *)&menu->gauge;
            menu->gauge.next = link_selection_menu_entries(menu->widgets);
            init_selection_menu_display(menu, selection);
            object->update_callback = invoke_leading_object_callback;
            resource = create_animated_selection_menu(MENU_ACTOR_PLAYER);
            menu->attachment = resource;
            if (resource != NULL) {
                enqueue_script_message_command();
                register_node(object, draw_tinted_node_sprites_scratch);
                return owner;
            }
        }
        release_null_terminated_entries(menu->buffers);
        object->flags |= NODE_REMOVE;
        object_removal_flags |= OBJECT_REMOVE_PENDING;
    }
    return owner;
}

void set_current_and_previous_menu_selection(ObjectNodeHeader *object, s32 selection) {
    MenuSelectionBody *menu = NODE_BODY(object);

    menu->selected_entry = selection;
    menu->previous_selection = selection;
}
