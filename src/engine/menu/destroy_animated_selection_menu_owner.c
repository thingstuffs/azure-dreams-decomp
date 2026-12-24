#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/menu.h"
#include "engine/runtime.h"

extern int D_800814A0;

/* Destroys the selection menu and asks for the removal of its owner. */
void destroy_animated_selection_menu_owner(AnimatedSelectionMenuOwnerBody *menu_owner)
{
    unsigned short *flags = &NODE_HEADER(menu_owner)->flags;

    destroy_animated_selection_menu(menu_owner->result);
    *flags |= NODE_REMOVE;
    D_800814A0 |= OBJECT_REMOVE_PENDING;
}
