#include "common.h"
#include "shared/object_node.h"
#include "dungeon/menu/state.h"
#include "dungeon/system.h"
#include "dungeon/menu/entries.h"

/* Clear the object's state and install its default update callback. */
void reset_object_to_default_data(ObjectNodeHeader *object) {
    ItemViewBody *view = NODE_BODY(object);

    view->child_index = ITEM_VIEW_WINDOW;
    object->update_callback = &call_indexed_handler_and_clear;
}
