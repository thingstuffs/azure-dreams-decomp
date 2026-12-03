#include "common.h"
#include "engine/menu.h"

/* Selects one of two embedded subobjects according to the linked state, when present. */
void update_menu_backdrop_variant(SevenEntryMenuBackdropBody *object)
{
    if (object->selection != 0) {
        if (*object->selection != 0) {
            object->nodes[5].buffer = 0;
            object->nodes[6].buffer = object->lower_commands;
        } else {
            object->nodes[5].buffer = object->upper_commands;
            object->nodes[6].buffer = 0;
        }
    }
}
