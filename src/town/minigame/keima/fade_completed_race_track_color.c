#include "town/minigame/keima.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "town/minigame.h"

/* When the race closes its displays, subtract eight per channel each tick and mark the time panel for removal
 * at 0x080808 or below. */
void fade_completed_race_track_color(KeimaFadeState *effect) {
    s32 phase;
    u16 phase_value;
    KeimaState *owner;

    owner = effect->owner;
    phase = effect->phase;
    phase_value = effect->phase;
    switch (phase) {
    case KEIMA_PANEL_WAIT_CLOSE:
        if (owner->flags & KEIMA_CLOSE_DISPLAYS) {
            effect->phase = phase_value + 1;
        }
        break;
    case KEIMA_PANEL_DIM:
        effect->color += 0xFFF7F7F8;
        if (effect->color <= 0x80808) {
            NODE_MARK_REMOVE(effect);
        }
        break;
    }
}
