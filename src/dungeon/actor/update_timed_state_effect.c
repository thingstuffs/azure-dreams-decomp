#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/actor.h"
#include "dungeon/effect/mesh.h"

/* Advances the object's timed state and updates its 30 entries. */
void update_timed_particle_arrays(ShadedVertexStripRecord *strip)
{
    s32 entry_index;
    u16 accumulated_value;
    u16 increment;
    u16 counter;
    s32 signed_value;
    s32 adjusted_value;

    strip->unk_00->line_activity++;
    strip->index++;
    switch (strip->type) {
    case 0:
        strip->add -= 0xC0;
        if (strip->index < 8) {
            break;
        }
        strip->index = 0;
        strip->type++;
        break;
    case 1:
        if (strip->index < 12) {
            break;
        }
        strip->index = 0;
        strip->type++;
        break;
    case 2:
        if (strip->index < 4) {
            break;
        }
        strip->index = 0;
        strip->type++;
        break;
    case 3:
        if (strip->index < 8) {
            break;
        }
        strip->index = 0;
        strip->type++;
        break;
    case 4:
        NODE_MARK_REMOVE(strip);
        return;
    }

    entry_index = 0;

    do {
        accumulated_value = (u16)strip->angle[entry_index];
        increment = (u16)strip->add;
        counter = (u16)strip->radius[entry_index];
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
