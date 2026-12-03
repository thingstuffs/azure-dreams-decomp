#include "common.h"
#include "town/person/effects.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "town/player.h"

/* Spawns effects near the source with randomized positions and evenly spaced directions. */
void spawn_directional_effects(ObjectPosition *source, s32 effect_count)
{
    PersonRadialEffectSource effect;
    s32 angle;
    s32 spawned;
    s32 angle_step;

    if (effect_count != 0) {
        angle_step = 0x1000 / effect_count;
        spawned = 0;
        angle = rand();
        effect.z = source->z.w.i;
        effect.vertical_acceleration = -4;
        if (effect_count > 0) {
            do {
                spawned++;
                effect.x = (source->x.w.i +
                            (rand() & 0x1F)) - 0x10;
                effect.y = (source->y.w.i +
                            (rand() & 0x1F)) - 0x10;
                effect.velocity_x = rcos(angle) << 5;
                effect.velocity_y = rsin(angle) << 5;
                spawn_person_offset_effect(&effect, (s16)angle);
                angle += angle_step;
            } while (spawned < effect_count);
        }
    }
}

