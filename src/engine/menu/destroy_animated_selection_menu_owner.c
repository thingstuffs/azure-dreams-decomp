#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/menu.h"
#include "engine/runtime.h"


/* Destroys the selection menu and asks for the removal of its owner. */
void destroy_animated_selection_menu_owner(AnimatedSelectionMenuOwnerBody *menu_owner)
{
    unsigned short *flags = &NODE_HEADER(menu_owner)->flags;

    destroy_animated_selection_menu(menu_owner->menu_node);
    *flags |= NODE_REMOVE;
    object_removal_flags |= OBJECT_REMOVE_PENDING;
}
