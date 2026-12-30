#include "common.h"
#include "shared/object_node.h"
#include "dungeon/menu/state.h"
#include "dungeon/system.h"
#include "dungeon/item_view/name_entry_menu.h"

/* Schedule the item view's window callback for the next update. The handler clears the parent callback after
 * notifying the window. */
void schedule_item_view_window_callback(ObjectNodeHeader *object) {
    ItemViewBody *view = NODE_BODY(object);

    view->child_index = ITEM_VIEW_WINDOW;
    object->update_callback = &call_indexed_handler_and_clear;
}
