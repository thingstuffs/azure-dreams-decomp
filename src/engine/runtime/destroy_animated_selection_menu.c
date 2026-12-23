#include "common.h"
#include "dungeon/menu_cache.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/runtime.h"

/* D_800814A0 is a global flags word shared by several functions.
 * It is declared as a plain int so that the address is computed twice, once to load and once to store, as in
 * the original. */
extern int D_800814A0;

/* Process a non-null entity's nonzero handles and set its flags and the global flags to include 0x8000. */
void destroy_animated_selection_menu(ObjectNodeHeader *entity)
{
    s32 handle_index;
    ObjectNodeHeader **entry;

    if (entity != 0) {
        handle_index = 0;
        entry = NODE_BODY(entity);
        for (; handle_index < 3; handle_index++) {
            if (entry[1] != 0) {
                release_menu_entry_object(entry[1]);
            }
            entry++;
        }
        entity->flags |= NODE_REMOVE;
        D_800814A0 |= OBJECT_REMOVE_PENDING;
    }
}
