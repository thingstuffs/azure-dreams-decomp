#include "engine/window.h"
#include "shared/object_node_flags.h"
#include "shared/object_node.h"
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/menu/state.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/system.h"
#include "dungeon/item.h"
#include "dungeon/menu.h"
#include "dungeon/data.h"

/* Build the item view with three animated panels. If the window, menu or selection child is missing, release the
 * children, mark the view for removal and return null. */
struct ObjectNodeHeader *create_item_view_with_panels(ObjectNodeHeader *owner, s32 return_list_position,
                                                      s32 view_mode, DungeonItemEntry *item, char *item_text) {
    s32 child_index;
    ItemViewBody *view;
    ObjectNodeHeader *object;

    object = alloc_flagged_object_node(0);
    if (object != NULL) {
        view = NODE_BODY(object);
        view->owner = owner;
        view->return_list_position = return_list_position;
        view->item_category = item->kind;
        view->view_mode = view_mode;
        view->item_index = item->subtype;
        set_item_data_from_lookup(view, item, item_text);
        object->update_callback = NULL;
        if (runtime_dispatch_state.mode != SCENE_CATEGORY_TOWN) {
            clear_dungeon_menu_flag();
        }
        view->panels[0] = create_animated_menu_panel(8, 236, 100, 236, 100, 80, 1, item_panel_labels[0]);
        view->panels[1] = create_animated_menu_panel(4, 236, 100, 236, 116, 80, 1, item_panel_labels[1]);
        view->panels[2] = create_animated_menu_panel(0x10, 236, 100, 236, 132, 80, 1, item_panel_labels[2]);
        view->children[ITEM_VIEW_WINDOW] = create_item_window(object, view->item_category, view->item_text);
        view->children[ITEM_VIEW_MENU] = create_menu_child_object(object, view->item_category);
        view->children[ITEM_VIEW_SELECTION] =
            create_selection_child_object(object, view->item_category, view->item_text);
        for (child_index = 0; child_index < ITEM_VIEW_CHILD_COUNT; child_index++) {
            if (view->children[child_index] == NULL) {
                release_item_view_children(view);
                NODE_HEADER(view)->flags |= NODE_REMOVE;
                object = NULL;
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
                break;
            }
        }
    }
    return object;
}
