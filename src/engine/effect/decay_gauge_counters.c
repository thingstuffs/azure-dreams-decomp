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
        s16 *rotation = &elem->vector->position.rotation_y;
        if (*rotation > 0) {
            *rotation = *rotation - 0x100;
        } else {
            *rotation = 0;
        }
    }
    if ((object->widgets->rows[SELECTION_FIRST_ENTRY + 5]->vector->words.unk0 >> 16) == 0) {
        object->callback = handle_selection_menu_object_input;
    }
    handle_selection_menu_input(object);
}
