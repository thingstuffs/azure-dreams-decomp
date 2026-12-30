#include "common.h"
#include "shared/object_node.h"
#include "dungeon/menu/state.h"
#include "dungeon/system.h"

/* Notify the selected child, then clear the parent update callback. */
void call_indexed_handler_and_clear(ItemViewBody *view) {
    s32 handler_index = view->child_index;

    indexed_record_clear_callbacks[handler_index](view->children[handler_index]);
    NODE_HEADER(view)->update_callback = NULL;
}
