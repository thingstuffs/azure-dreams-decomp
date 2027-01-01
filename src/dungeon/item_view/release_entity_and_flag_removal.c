#include "shared/object_flags.h"
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "dungeon/menu/state.h"
#include "shared/object_node.h"
#include "dungeon/system.h"

/* Release the item view's children. Mark the view for removal in town or if its mode callback succeeds. */
void release_entity_and_flag_removal(ItemViewBody *view) {
    if (view) {
        release_item_view_children(view);
        if (runtime_dispatch_state.mode == SCENE_CATEGORY_TOWN ||
            release_entity_mode_callbacks[view->view_mode](view->owner, view->return_list_position)) {
            NODE_HEADER(view)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
}
