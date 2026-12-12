#include "dungeon/menu.h"
#include "dungeon/menu/state.h"
#include "shared/object_node.h"

ObjectNodeHeader *get_work_value(ObjectNodeHeader *parent) {
    ItemViewBody *view = NODE_BODY(parent);

    return view->children[ITEM_VIEW_MENU];
}
