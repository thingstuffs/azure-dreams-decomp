#include "common.h"
#include "shared/transition_slots.h"
#include "engine/effect.h"
#include "sdk/libc.h"

/* Draws a step of every running fade and frees the slots of those that are over. */
void tick_screen_fade_slots(void)
{
    s32 entry_index;

    for (entry_index = 7; entry_index >= 0; entry_index--) {
        switch (abs(runtime_transition_slots[entry_index].type)) {
        case SCREEN_FADE_IN:
            if (render_screen_fade_decreasing_intensity(&runtime_transition_slots[entry_index]) != 0) {
                runtime_transition_slots[entry_index].type = SCREEN_FADE_FREE;
            }
            break;
        case SCREEN_FADE_OUT:
            if (render_screen_fade_increasing_intensity(&runtime_transition_slots[entry_index]) != 0) {
                runtime_transition_slots[entry_index].type = SCREEN_FADE_FREE;
            }
            break;
        }
    }
}
