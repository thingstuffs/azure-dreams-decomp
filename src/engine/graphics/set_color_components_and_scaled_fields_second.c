#include "common.h"
#include "engine/graphics.h"
#include "engine/menu/selection_menu.h"
#include "engine/effect.h"

/* Advances the ratio ramp, switches callbacks at count three, and decays the counters. */
void advance_gauge_ramp_and_decay(MenuSelectionBody *state, struct ObjectPosition *position, MenuDisplayNode *gauge) {
    state->fade_ticks += 1;
    set_gauge_color_ratio(&state->gauge, state->fade_ticks, 3);

    if (state->fade_ticks >= 3) {
        state->fade_ticks = 0;
        state->callback = decay_gauge_counters;
    }

    decay_gauge_counters(state, position, gauge);
}
