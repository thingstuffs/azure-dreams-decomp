#include "common.h"
#include "town/person/effects.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "town/player.h"

/* Spawns effects near the source with randomized positions and evenly spaced directions. */
void spawn_directional_effects(ObjectPosition *origin, s32 effect_count) {
    ObjectPosition effect;
    s32 angle;
    s32 spawned;
    s32 angle_step;

    if (effect_count != 0) {
        angle_step = 0x1000 / effect_count;
        spawned = 0;
        angle = rand();
        effect.z.w.i = origin->z.w.i;
        effect.velocity_z.w.i = -4;
        if (effect_count > 0) {
            do {
                spawned++;
                effect.x.w.i = (origin->x.w.i +
                            (rand() & 0x1F)) - 0x10;
                effect.y.w.i = (origin->y.w.i +
                            (rand() & 0x1F)) - 0x10;
                effect.velocity_x.v = rcos(angle) << 5;
                effect.velocity_y.v = rsin(angle) << 5;
                spawn_person_offset_effect(&effect, angle);
                angle += angle_step;
            } while (spawned < effect_count);
        }
    }
}

