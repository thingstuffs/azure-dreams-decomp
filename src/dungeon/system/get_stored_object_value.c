#include "common.h"
#include "dungeon/system.h"
#include "dungeon/menu/state.h"
#include "shared/object_node.h"

/* Returns the item window node of an item view, the first of the view's children. */
ObjectNodeHeader *get_stored_object_value(ObjectNodeHeader *object) {
    ItemViewBody *view = NODE_BODY(object);

    return view->children[ITEM_VIEW_WINDOW];
}
