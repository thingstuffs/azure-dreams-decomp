#include "common.h"
#include "engine/effect.h"
#include "engine/menu.h"
#include "slus.h"

/* Decays six counters, switches callbacks when the last reaches zero, and updates the object. */
void decay_gauge_counters(MenuSelectionBody *object, struct ObjectPosition *position, MenuDisplayNode *gauge)
{
    s32 elem_index;
    for (elem_index = SELECTION_FIRST_ENTRY; elem_index < SELECTION_FIRST_ENTRY + 6; elem_index++) {
        MenuDisplayNode *elem = object->widgets->rows[elem_index];
        /* BYTES: the drawer copies three words, but the counter uses signed halfword loads and stores at vector +2. */
        s16 *rotation = (s16 *)elem->vector;
        if (rotation[1] > 0) {
            rotation[1] = rotation[1] - 0x100;
        } else {
            rotation[1] = 0;
        }
    }
    /* BYTES: test only rotation Y at +2 after the last store, leaving rotation X out of the comparison. */
    if (((s16 *)object->widgets->rows[SELECTION_FIRST_ENTRY + 5]->vector)[1] == 0) {
        object->callback = handle_selection_menu_object_input;
    }
    handle_selection_menu_input(object);
}
