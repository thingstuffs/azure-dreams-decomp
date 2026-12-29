#include "common.h"
#include "shared/dungeon_moving_views.h"
#include "sdk/libgte.h"
#include "sdk/libc.h"
#include "town/person/effects.h"
#include "town/person.h"
#include "shared/direction.h"



/* Use evenly stepped input angles to spawn four to seven effects around randomly shifted points near the source. */
void spawn_person_radial_effects(ObjectPosition *origin) {
    ObjectPosition effect;
    s32 angle;
    s32 effect_count;
    s32 angle_step;
    s32 effects_spawned;
    s16 effect_angle;
    __typeof__(effect_count != 0) has_effects;

    effect_count = (rand() & 7) | 4;
    angle_step = ANGLE_FULL_TURN / effect_count;
    effects_spawned = 0;
    angle = rand();
    effect.z.w.i = origin->z.w.i;
    effect.velocity_z.w.i = -4;
    has_effects = effect_count != 0;
    if (has_effects) {
        do {
            effects_spawned += 1;
            effect.x.w.i = (origin->x.w.i + (rand() & 0x1F)) - 0x10;
            effect.y.w.i = (origin->y.w.i + (rand() & 0x1F)) - 0x10;
            effect.velocity_x.v = rcos(angle) << 5;
            effect.velocity_y.v = rsin(angle) << 5;
            effect_angle = angle;
            spawn_person_offset_effect(&effect, effect_angle);
            angle += angle_step;
        } while (effects_spawned < effect_count);
    }
}

