#include "dungeon/menu.h"
#include "dungeon/menu/state.h"
#include "shared/object_node.h"

ObjectNodeHeader *get_item_view_selection_child(ObjectNodeHeader *parent) {
    ItemViewBody *view = NODE_BODY(parent);

    return view->children[ITEM_VIEW_SELECTION];
}
