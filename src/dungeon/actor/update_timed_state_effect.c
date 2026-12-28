#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/actor.h"
#include "dungeon/effect/mesh.h"

/* Advances the object's timed state and updates its 30 entries. */
void advance_rotating_spell_vertex_strip(ShadedVertexStripRecord *strip)
{
    s32 entry_index;
    u16 accumulated_value;
    u16 increment;
    u16 counter;
    s32 signed_value;
    s32 adjusted_value;

    strip->spell->child_updates++;
    strip->phase_ticks++;
    switch (strip->phase) {
    case 0:
        strip->angle_step -= 0xC0;
        if (strip->phase_ticks < 8) {
            break;
        }
        strip->phase_ticks = 0;
        strip->phase++;
        break;
    case 1:
        if (strip->phase_ticks < 12) {
            break;
        }
        strip->phase_ticks = 0;
        strip->phase++;
        break;
    case 2:
        if (strip->phase_ticks < 4) {
            break;
        }
        strip->phase_ticks = 0;
        strip->phase++;
        break;
    case 3:
        if (strip->phase_ticks < 8) {
            break;
        }
        strip->phase_ticks = 0;
        strip->phase++;
        break;
    case 4:
        NODE_MARK_REMOVE(strip);
        return;
    }

    entry_index = 0;

    do {
        accumulated_value = strip->angle[entry_index];
        increment = strip->angle_step;
        counter = strip->radius[entry_index];
        counter++;
        strip->angle[entry_index] = accumulated_value + increment;
        counter += entry_index / 6;
        strip->radius[entry_index] = counter;
        if (entry_index >= 6) {
            signed_value = strip->height[entry_index];
            if (entry_index < 24) {
                adjusted_value = signed_value + 5;
                adjusted_value -= entry_index;
            } else {
                adjusted_value = signed_value - 19;
            }
            strip->height[entry_index] = adjusted_value;
        }
        entry_index++;
    } while (entry_index < 30);

}
