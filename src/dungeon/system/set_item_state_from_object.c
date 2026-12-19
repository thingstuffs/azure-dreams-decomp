#include "common.h"
#include "shared/object_node.h"
#include "dungeon/item.h"
#include "dungeon/menu/state.h"
#include "dungeon/system.h"
#include "dungeon/menu/entries.h"


/* Passes the item view's window node to select_item_window_final_action. */
void set_item_state_from_object(ObjectNodeHeader *object) {
    ItemViewBody *view = NODE_BODY(object);

    select_item_window_final_action(view->children[ITEM_VIEW_WINDOW]);
}
