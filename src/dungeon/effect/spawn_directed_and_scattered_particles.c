#include "common.h"
#include "dungeon/effect.h"
#include "dungeon/effect/motion.h"
#include "dungeon/system.h"
#include "shared/audio_commands.h"

/* Spawn four directed particles and ten scattered particles at the given position. */
void spawn_directed_and_scattered_particles(s32 x, s32 y, s32 z) {
    s32 particles_left;

    spawn_variant_effect_with_random_motion(x, y, z, 1);
    spawn_variant_effect_with_random_motion(x, y, z, 2);
    spawn_variant_effect_with_random_motion(x, y, z, 3);
    spawn_variant_effect_with_random_motion(x, y, z, 4);
    for (particles_left = 0xA; particles_left > 0; particles_left--) {
        spawn_variant_effect_with_random_motion(x, y, z, 0);
    }
    play_sound_if_enabled(AUDIO_BURST_OR_DEFLECT);
}
