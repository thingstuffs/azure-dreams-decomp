#include "common.h"
#include "engine/effect.h"
#include "engine/menu.h"
#include "slus.h"

/* Decays six counters, switches callbacks when the last reaches zero, and updates the object. */
void decay_gauge_counters(MenuSelectionBody *menu, struct ObjectPosition *position, MenuDisplayNode *gauge)
{
    s32 elem_index;
    for (elem_index = SELECTION_FIRST_ENTRY; elem_index < SELECTION_FIRST_ENTRY + 6; elem_index++) {
        MenuDisplayNode *elem = menu->widgets->rows[elem_index];
        s16 *rotation = &elem->vector->position.rotation_y;
        if (*rotation > 0) {
            *rotation = *rotation - 0x100;
        } else {
            *rotation = 0;
        }
    }
    if ((menu->widgets->rows[SELECTION_FIRST_ENTRY + 5]->vector->words.rotation_xy >> 16) == 0) {
        menu->callback = handle_selection_menu_object_input;
    }
    handle_selection_menu_input(menu);
}
