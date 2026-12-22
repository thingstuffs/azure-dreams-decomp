#include "common.h"
#include "engine/graphics.h"
#include "engine/menu/selection_menu.h"
#include "engine/effect.h"

/* Advances the ratio ramp, switches callbacks at count three, and decays the counters. */
void advance_gauge_ramp_and_decay(MenuSelectionBody *menu, struct ObjectPosition *position, MenuDisplayNode *gauge) {
    menu->fade_ticks += 1;
    set_gauge_color_ratio(&menu->gauge, menu->fade_ticks, 3);

    if (menu->fade_ticks >= 3) {
        menu->fade_ticks = 0;
        menu->callback = decay_gauge_counters;
    }

    decay_gauge_counters(menu, position, gauge);
}
