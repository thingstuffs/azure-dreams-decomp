#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/actor.h"
#include "dungeon/effect/mesh.h"

enum { SHADED_STRIP_POINTS = 30 };

/* Rotate and spread the spell strip's 30 vertices, changing the height of all but the first six. Mark the strip for
 * removal after phases of 8, 12, 4 and 8 ticks. */
void advance_rotating_spell_vertex_strip(ShadedVertexStripRecord *strip)
{
    s32 entry_index;
    u16 angle;
    u16 increment;
    u16 radius;
    s32 height;
    s32 next_height;

    strip->spell->child_updates++;
    strip->phase_ticks++;
    switch (strip->phase) {
    case VERTEX_STRIP_SPIN_UP:
        strip->angle_step -= 0xC0;
        if (strip->phase_ticks < 8) {
            break;
        }
        strip->phase_ticks = 0;
        strip->phase++;
        break;
    case VERTEX_STRIP_LONG_HOLD:
        if (strip->phase_ticks < 12) {
            break;
        }
        strip->phase_ticks = 0;
        strip->phase++;
        break;
    case VERTEX_STRIP_SHORT_HOLD:
        if (strip->phase_ticks < 4) {
            break;
        }
        strip->phase_ticks = 0;
        strip->phase++;
        break;
    case VERTEX_STRIP_FADE_OUT:
        if (strip->phase_ticks < 8) {
            break;
        }
        strip->phase_ticks = 0;
        strip->phase++;
        break;
    case VERTEX_STRIP_REMOVE:
        NODE_MARK_REMOVE(strip);
        return;
    }

    entry_index = 0;

    do {
        angle = strip->angle[entry_index];
        increment = strip->angle_step;
        radius = strip->radius[entry_index];
        radius++;
        strip->angle[entry_index] = angle + increment;
        radius += entry_index / BAND_ROW_POINTS;
        strip->radius[entry_index] = radius;
        if (entry_index >= BAND_ROW_POINTS) {
            height = strip->height[entry_index];
            if (entry_index < 24) {
                next_height = height + 5;
                next_height -= entry_index;
            } else {
                next_height = height - 19;
            }
            strip->height[entry_index] = next_height;
        }
        entry_index++;
    } while (entry_index < SHADED_STRIP_POINTS);

}
