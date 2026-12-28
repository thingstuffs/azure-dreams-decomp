#include "common.h"
#include "engine/graphics.h"
#include "engine/menu/selection_menu.h"
#include "engine/effect.h"

/* Advances the ratio ramp, switches callbacks at count three, and decays the counters. */
void advance_selection_menu_opening(MenuSelectionBody *menu, struct ObjectPosition *position, MenuDisplayNode *gauge) {
    menu->fade_ticks += 1;
    set_selection_menu_opening_ratio(&menu->gauge, menu->fade_ticks, 3);

    if (menu->fade_ticks >= 3) {
        menu->fade_ticks = 0;
        menu->callback = settle_selection_menu_row_rotations;
    }

    settle_selection_menu_row_rotations(menu, position, gauge);
}
