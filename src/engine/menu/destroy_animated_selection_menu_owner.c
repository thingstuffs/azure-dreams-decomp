#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/menu.h"
#include "engine/runtime.h"

/* Destroys the selection menu and asks for the removal of its owner. */
void remove_animated_selection_menu_owner(AnimatedSelectionMenuOwnerBody *menu_owner) {
    remove_animated_selection_menu(menu_owner->menu_node);
    NODE_SET_REMOVE(menu_owner);
    object_removal_flags |= OBJECT_REMOVE_PENDING;
}
