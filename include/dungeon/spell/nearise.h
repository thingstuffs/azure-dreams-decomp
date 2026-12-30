#ifndef DUNGEON_SPELL_NEARISE_H
#define DUNGEON_SPELL_NEARISE_H

#include "common.h"

struct TimedSpellBody;
struct ObjectPosition;
struct SpriteFrameState;

/* The ground-trail creator initializes all three particle variants through this body. */
typedef struct ParticleEffect {
    /* PAD: Bytes 0x04-0x47 keep the body layout. Nothing uses them after the node is cleared. */
    struct TimedSpellBody *owner;
    u8 pad_04[0x44];
    s16 delay;
    s16 fade_step;
    s16 state;
    s16 ticks_until_fade;
} ParticleEffect;

void delay_and_fade_particle(ParticleEffect *particle, struct ObjectPosition *position,
                             struct SpriteFrameState *sprite);

#endif
