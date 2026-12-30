#include "common.h"
#include "shared/object_node.h"
#include "dungeon/item.h"
#include "dungeon/menu/state.h"
#include "dungeon/system.h"
#include "dungeon/item_view/name_entry_menu.h"


/* Passes the item view's window node to select_item_window_final_action. */
void select_item_view_final_action(ObjectNodeHeader *object) {
    ItemViewBody *view = NODE_BODY(object);

    select_item_window_final_action(view->children[ITEM_VIEW_WINDOW]);
}
