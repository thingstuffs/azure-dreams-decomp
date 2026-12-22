#include "common.h"
#include "engine/menu.h"

/* Selects one of two embedded subobjects according to the linked state, when present. */
void update_menu_backdrop_variant(SevenEntryMenuBackdropBody *backdrop)
{
    if (backdrop->selection != 0) {
        if (*backdrop->selection != 0) {
            backdrop->nodes[5].draw_commands = 0;
            backdrop->nodes[6].draw_commands = &backdrop->lower_glow.commands;
        } else {
            backdrop->nodes[5].draw_commands = &backdrop->upper_glow.commands;
            backdrop->nodes[6].draw_commands = 0;
        }
    }
}
