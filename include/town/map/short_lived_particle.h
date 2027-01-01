#ifndef TOWN_MAP_SHORT_LIVED_PARTICLE_H
#define TOWN_MAP_SHORT_LIVED_PARTICLE_H

#include "common.h"
#include "shared/sprite_source.h"

struct ShortLivedSpawnerObject;
struct ObjectPosition;

enum ShortLivedParticlePhase {
    SHORT_PARTICLE_ACCELERATE = 0,
    SHORT_PARTICLE_FADE = 1,
};

/* The short-lived object creator installs update_effect_motion_and_fade.
 * Its countdown starts at ten; the cleared phase selects motion before fading. */
typedef struct ShortLivedParticleBody {
    /* PAD: Bytes 0x00-0x47, 0x4A-0x4B keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal, made by a direct call. */
    u8 pad_00[0x48];
    s16 remaining_ticks;
    u8 pad_4A[2];
    s16 phase;
} ShortLivedParticleBody;

extern SpriteSourceEntry short_lived_particle_sprite_sources[];
void spawn_short_lived_objects_around_origin(struct ShortLivedSpawnerObject *self, struct ObjectPosition *origin);

#endif
