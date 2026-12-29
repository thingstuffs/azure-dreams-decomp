#include "shared/object_node.h"
#include "common.h"
#include "engine/menu.h"
#include "engine/runtime.h"
#include "slus.h"

/* Allocates and initializes an object, installs its callbacks, or returns NULL on failure. */
ObjectNodeHeader *create_animated_selection_menu(s32 initial_id)
{
    ObjectNodeHeader *obj;
    AnimatedSelectionMenuBody *menu;

    obj = allocate_flagged_object_node(0);
    if (obj != 0) {
        menu = NODE_BODY(obj);
        initialize_menu_record_value(menu);
        menu->selected_index = find_resolved_selection_menu_index(menu, initial_id);
        if (create_animated_selection_menu_entries(menu) == 0) {
            destroy_animated_selection_menu(obj);
            obj = 0;
        } else {
            obj->update_callback = update_animated_selection_menu;
            menu->animate = animate_selection_menu_entry_spacing;
        }
    }
    return obj;
}
