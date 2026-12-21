#ifndef DUNGEON_EFFECT_PARTICLE_DELAY_AND_FADE_PARTICLE_H
#define DUNGEON_EFFECT_PARTICLE_DELAY_AND_FADE_PARTICLE_H

#include "common.h"

struct TimedSpellBody;
struct ObjectPosition;
struct SpriteFrameState;

/* The ground-trail creator initializes all three particle variants through this body. */
typedef struct ParticleEffect {
    /* PAD: Bytes 0x04-0x47 keep the body layout. No use after node clearing in source or traces. */
    struct TimedSpellBody *owner;
    u8 pad_04[0x44];
    s16 delay;
    s16 fade_step;
    s16 state;
    s16 lifetime;
} ParticleEffect;

void delay_and_fade_particle(ParticleEffect *particle, struct ObjectPosition *motion,
    struct SpriteFrameState *sprite);

#endif
