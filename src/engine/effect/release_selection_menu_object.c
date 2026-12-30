#include "common.h"
#include "engine/node.h"
#include "engine/runtime.h"

#include "shared/object_node.h"
#include "engine/menu/selection_menu.h"
#include "engine/effect.h"

/* Save and disable any update callback, unlink the draw node and release and clear its attached menu. */
void release_selection_menu_object(ObjectNodeHeader *object) {
    void (*pending_callback)() = object->update_callback;
    MenuSelectionBody *menu = NODE_BODY(object);

    if (pending_callback != NULL) {
        menu->pending_callback = pending_callback;
        object->update_callback = NULL;
    }
    unlink_node(object);
    remove_animated_selection_menu(menu->attachment);
    menu->attachment = NULL;
}
