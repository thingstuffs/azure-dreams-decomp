#include "common.h"
#include "engine/menu.h"

/* Selects one of two embedded subobjects according to the linked state, when present. */
void update_menu_backdrop_variant(SevenEntryMenuBackdropBody *object)
{
    if (object->selection != 0) {
        if (*object->selection != 0) {
            object->nodes[5].draw_commands = 0;
            object->nodes[6].draw_commands = &object->lower_glow.commands;
        } else {
            object->nodes[5].draw_commands = &object->upper_glow.commands;
            object->nodes[6].draw_commands = 0;
        }
    }
}
