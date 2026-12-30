#include "common.h"
#include "engine/effect.h"
#include "engine/graphics.h"
#include "engine/menu.h"
#include "engine/node.h"
#include "shared/object_node.h"

/* Create the menu if needed. On success restore any saved update callback and register the owner for drawing.
 * Return the menu or null. */
ObjectNodeHeader *ensure_selection_menu_and_register_draw(ObjectNodeHeader *object) {
    MenuSelectionBody *menu = NODE_BODY(object);

    if (menu->attachment != NULL ||
        (menu->attachment = create_animated_selection_menu(menu->selected_actor_slot)) != NULL) {
        if (menu->pending_callback != NULL) {
            object->update_callback = menu->pending_callback;
            menu->pending_callback = NULL;
        }
        register_node(object, draw_tinted_node_sprites_scratch);
    }
    return menu->attachment;
}
