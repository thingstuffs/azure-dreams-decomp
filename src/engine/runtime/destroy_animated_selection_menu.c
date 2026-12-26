#include "common.h"
#include "dungeon/menu_cache.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/runtime.h"

/* object_removal_flags is a global flags word shared by several functions.
 * It is declared as a plain int so that the address is computed twice, once to load and once to store, as in
 * the original. */

/* Releases the menu's entry objects and asks for its removal, if there is a menu. */
void destroy_animated_selection_menu(ObjectNodeHeader *entity)
{
    s32 index;
    AnimatedSelectionMenuBody *menu;

    if (entity != 0) {
        menu = NODE_BODY(entity);
        for (index = 0; index < 3; index++) {
            if (menu->entries[index] != 0) {
                release_menu_entry_object(menu->entries[index]);
            }
        }
        entity->flags |= NODE_REMOVE;
        object_removal_flags |= OBJECT_REMOVE_PENDING;
    }
}
