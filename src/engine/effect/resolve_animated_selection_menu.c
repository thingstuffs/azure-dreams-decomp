#include "common.h"
#include "engine/effect.h"
#include "engine/graphics.h"
#include "engine/menu.h"
#include "engine/node.h"
#include "shared/object_node.h"

/* Lazily initializes and returns the result object, applying any pending value and registering a callback when ready. */
ObjectNodeHeader *ensure_selection_menu_and_register_draw(ObjectNodeHeader *object)
{
    MenuSelectionBody *object_state = NODE_BODY(object);

    if (object_state->attachment != 0 || (object_state->attachment = create_animated_selection_menu(object_state->selected_actor_slot)) != 0) {
        if (object_state->pending_callback != 0) {
            object->update_callback = object_state->pending_callback;
            object_state->pending_callback = 0;
        }
        register_node(object, draw_tinted_node_sprites_scratch);
    }
    return object_state->attachment;
}
